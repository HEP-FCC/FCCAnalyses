'''Frontend-only validation for DIRAC grid submissions.

This module deliberately has no DIRAC or ILCDIRAC imports. It turns the
parsed grid command into the data-only request consumed by the isolated DIRAC
submission process.
'''

import argparse
import logging
import math
import os
from pathlib import Path, PurePosixPath
import re
import subprocess
import tarfile
import tempfile
from types import ModuleType
from typing import Any

from anascript import (
    get_sample_input_source, has_script_input, validate_analysis_class,
    validate_n_threads, validate_sample_list,
)
from input_resolver import (
    InputResolutionError,
    join_input_path,
    normalize_input_path,
    read_input_file_list,
    redact_input_query,
    resolve_directory,
    resolve_inputs,
)

from software_payload import (
    SoftwarePayloadError,
    create_user_build_archive,
    validate_user_build,
)
from submission import (
    ResolvedSample,
    SubmissionRequest,
    SubmissionValidationError,
    UserBuildPayload,
    generate_submission_id,
)


LOGGER = logging.getLogger('FCCAnalyses.grid_submission')
KEY4HEP_ROOT = Path('/cvmfs/sw.hsf.org/key4hep')
_RAW_STRING_START_RE = re.compile(r'(?:u8|u|U|L)?R"([^\s()\\]{0,16})\(')
_QUOTED_INCLUDE_RE = re.compile(r'^#\s*include\s*"([^"\r\n]*)"')

class GridSubmissionError(ValueError):
    '''Raised when frontend grid-submission validation fails.'''


def create_grid_submission_request(
    args: argparse.Namespace,
    analysis_module: ModuleType,
    key4hep_setup: str,
    user_build_payload: UserBuildPayload | None = None,
    analysis_include_archive_path: Path | None = None,
) -> SubmissionRequest:
    '''Create a backend-neutral grid request from validated CLI arguments.'''
    analysis_script = _require_file(args.anascript_path, 'Analysis script')
    selected_setup = _require_key4hep_setup(key4hep_setup)
    if user_build_payload is None:
        worker_setup = str(KEY4HEP_ROOT / 'setup.sh')
        release = _key4hep_release_id(selected_setup)
    else:
        # Keep the exact path stored in the shipped stack_build record.
        worker_setup = key4hep_setup
        release = None
    output_file = _require_single_name(args.output, '--output')
    output_path = _require_catalogue_path(args.output_dir)
    output_se = _require_optional_nonempty_string(args.output_se, '--output-se')
    destination_site = _require_optional_nonempty_string(args.site, '--site')

    try:
        run_arguments = tuple(getattr(args, 'remaining', []))
        n_chunks = getattr(args, 'n_chunks', None)
        analysis_class = _create_analysis_instance(
            analysis_module, analysis_script, args
        )
        try:
            validate_analysis_class(analysis_class)
            ncpus = validate_n_threads(analysis_class, args.ncpus)
        except ValueError as error:
            raise GridSubmissionError(str(error)) from error
        if ncpus != 1:
            LOGGER.warning(
                'Grid submission currently supports one CPU per job '
                '(requested: %d, using: 1).', ncpus,
            )
            ncpus = 1
        _reject_sample_event_limits(analysis_class)
        has_cli_input = any((
            args.input is not None,
            args.input_file_list is not None,
            args.input_lfn_list is not None,
        ))
        if args.sample_name is not None and not has_cli_input:
            raise GridSubmissionError(
                '--sample-name requires --input, --input-file-list, '
                'or --input-lfn-list; script-defined samples retain their names.'
            )
        sample_name = (
            _require_single_name(args.sample_name, '--sample-name')
            if args.sample_name is not None
            else None
        )
        if has_cli_input and has_script_input(analysis_class):
            LOGGER.debug('Command-line input overrides the analysis script input '
                         'configuration, including any sample settings.')
        if args.input_lfn_list is not None:
            input_mode = 'dirac-lfn'
            samples = (_resolve_grid_cli_lfn_sample(args, sample_name),)
        elif has_cli_input:
            input_mode = 'xrootd'
            samples = (_resolve_grid_cli_input_sample(args, sample_name),)
        else:
            input_mode, samples = _resolve_analysis_samples(args, analysis_class)

        analysis_include_archive = _create_analysis_include_archive(
            analysis_script,
            analysis_class,
            analysis_include_archive_path,
        )

        return SubmissionRequest(
            analysis_script=str(analysis_script),
            force=getattr(args, 'force', False),
            input_mode=input_mode,
            samples=samples,
            files_per_job=args.files_per_job,
            n_chunks=n_chunks,
            run_arguments=run_arguments,
            worker_stride=args.stride,
            worker_output_format=args.output_format,
            worker_ncpus=ncpus,
            output_file=output_file,
            output_path=output_path,
            output_se=output_se,
            key4hep_setup=worker_setup,
            key4hep_release=release,
            job_name='FCCAnalyses',
            job_group='FCCAnalyses_Grid',
            submit_mode=args.mode,
            destination_site=destination_site,
            submission_id=generate_submission_id(),
            user_build_payload=user_build_payload,
            analysis_include_archive=(
                str(analysis_include_archive)
                if analysis_include_archive is not None
                else None
            ),
        )
    except SubmissionValidationError as error:
        raise GridSubmissionError(str(error)) from error


def _read_lfn_input(path_value: str) -> tuple[str, ...]:
    '''Read DIRAC LFNs, ignoring blank lines and full-line comments.'''
    path = _require_file(path_value, 'LFN input file')
    if path.suffix != '.txt':
        raise GridSubmissionError('--input-lfn-list must name a .txt file.')
    try:
        input_lfns = tuple(
            line.strip()
            for line in path.read_text(encoding='utf-8').splitlines()
            if line.strip() and not line.lstrip().startswith('#')
        )
    except OSError as error:
        raise GridSubmissionError(f'Cannot read LFN input file: {path}') from error
    if not input_lfns:
        raise GridSubmissionError('--input-lfn-list contains no LFNs.')
    for lfn in input_lfns:
        _validate_lfn(lfn)
    _require_unique_inputs(input_lfns, 'input LFN')
    return input_lfns


def _resolve_grid_cli_lfn_sample(
    args: argparse.Namespace,
    sample_name: str | None,
) -> ResolvedSample:
    '''Resolve the command-line LFN list as one independent grid sample.'''
    return ResolvedSample(
        name=sample_name,
        output_stem=sample_name,
        inputs=_read_lfn_input(args.input_lfn_list),
        chunks=1,
        stride=None,
    )


def _resolve_grid_cli_input_sample(
    args: argparse.Namespace,
    sample_name: str | None,
) -> ResolvedSample:
    '''Resolve one independent XRootD sample supplied on the command line.'''
    try:
        if args.input is not None:
            input_paths = [normalize_input_path(path) for path in args.input]
            _require_grid_urls(input_paths)
            input_urls = resolve_inputs(input_paths)
        else:
            input_urls = read_input_file_list(args.input_file_list)
        _require_grid_urls(input_urls)
    except InputResolutionError as error:
        raise GridSubmissionError(str(error)) from error
    return ResolvedSample(
        name=sample_name or 'output',
        output_stem=sample_name,
        inputs=tuple(input_urls),
        chunks=1,
        stride=None,
    )


def _resolve_analysis_samples(
    args: argparse.Namespace,
    analysis_class: Any,
) -> tuple[str, tuple[ResolvedSample, ...]]:
    '''Resolve one uniform Analysis input mode to concrete worker inputs.'''
    global_lfn_list = getattr(analysis_class, 'input_lfn_list', None)
    if global_lfn_list is not None:
        if not isinstance(global_lfn_list, str):
            raise GridSubmissionError('Analysis.input_lfn_list must be a string.')
        provided_samples = getattr(
            analysis_class,
            'samples',
            getattr(analysis_class, 'process_list', None),
        )
        if (
            provided_samples
            or getattr(analysis_class, 'input_dir', None) is not None
        ):
            raise GridSubmissionError(
                'Analysis.input_lfn_list cannot be combined with XRootD inputs.'
            )
        return 'dirac-lfn', (
            ResolvedSample(
                name=None,
                output_stem=None,
                inputs=_read_lfn_input(global_lfn_list),
                chunks=1,
                stride=None,
            ),
        )

    samples = _validated_analysis_samples(analysis_class)
    input_dir = getattr(analysis_class, 'input_dir', None)

    configured_sources = []
    for sample_name, sample in samples.items():
        try:
            source, value = get_sample_input_source(sample, input_dir, None)
        except InputResolutionError as error:
            raise GridSubmissionError(f'Sample {sample_name!r}: {error}') from error
        configured_sources.append((sample_name, sample, source, value))

    input_modes = {
        'dirac-lfn' if source == 'input-lfn-list' else 'xrootd'
        for _, _, source, _ in configured_sources
    }
    if len(input_modes) != 1:
        raise GridSubmissionError(
            'Grid submission cannot mix XRootD and DIRAC LFN sample inputs.'
        )

    resolved_samples = []
    n_chunks = getattr(args, 'n_chunks', None)
    for sample_name, sample, input_source, input_value in configured_sources:
        if input_source == 'input-lfn-list':
            input_mode = 'dirac-lfn'
            if sample['fraction'] != 1.0:
                raise GridSubmissionError(
                    f'Fraction-based selection is not supported for DIRAC '
                    f'LFN input (sample {sample_name!r}).'
                )
            try:
                inputs = _read_lfn_input(input_value)
            except GridSubmissionError as error:
                raise GridSubmissionError(f'Sample {sample_name!r}: {error}') from error
        else:
            input_mode = 'xrootd'
            try:
                inputs = _resolve_grid_sample_inputs(
                    input_source, input_value, sample_name
                )
            except InputResolutionError as error:
                raise GridSubmissionError(f'Sample {sample_name!r}: {error}') from error
            fraction = sample['fraction']
            if fraction < 1.0:
                inputs = _apply_fraction(inputs, fraction, sample_name)
        LOGGER.info(
            'Resolved %d input file(s) for sample %s.',
            len(inputs),
            sample_name,
        )

        chunks = sample['n-chunks']
        if chunks is not None:
            if args.files_per_job is not None:
                LOGGER.debug('--files-per-job=%s overrides sample n-chunks=%s for %s.',
                             args.files_per_job, chunks, sample_name)
            elif n_chunks is not None:
                LOGGER.debug('--n-chunks=%s overrides sample n-chunks=%s for %s.',
                             n_chunks, chunks, sample_name)
        if args.stride is not None and sample['stride'] is not None:
            LOGGER.debug('--stride=%s overrides sample stride=%s for %s.',
                         args.stride, sample['stride'], sample_name)
        resolved_samples.append(
            ResolvedSample(
                name=sample_name,
                output_stem=sample['output-stem'],
                inputs=tuple(inputs),
                chunks=chunks or 1,
                stride=sample['stride'],
            )
        )
    return input_modes.pop(), tuple(resolved_samples)


def _resolve_grid_sample_inputs(
    input_source: str | None,
    input_value: Any,
    sample_name: str,
) -> list[str]:
    '''Resolve one configured sample input source to grid-readable URLs.'''
    if input_source == 'input-files':
        input_paths = [normalize_input_path(path) for path in input_value]
        _require_grid_urls(input_paths)
        return resolve_inputs(input_paths)
    if input_source == 'input-file-list':
        input_urls = read_input_file_list(input_value)
        _require_grid_urls(input_urls)
        return input_urls
    if input_source in {'sample-input-dir', 'global-input-dir'}:
        if input_source == 'global-input-dir':
            directory = join_input_path(input_value, sample_name)
        else:
            directory = normalize_input_path(input_value)
        _require_grid_urls([directory])
        return resolve_directory(directory)
    raise GridSubmissionError(
        f'Sample {sample_name!r} has no XRootD input source. Set a per-sample '
        'source or Analysis.input_dir, or use --input-lfn-list <list.txt> for '
        'DIRAC-registered input files.'
    )


def _require_grid_urls(input_urls: list[str]) -> None:
    for input_url in input_urls:
        if not input_url.startswith('root://'):
            raise GridSubmissionError(
                'In XRootD input mode, grid input files and directories must use '
                'mounted EOS paths or root:// URLs; local input paths cannot be '
                'staged in this mode. For DIRAC-registered input files, use '
                '--input-lfn-list <list.txt> containing their LFNs.'
            )


def _consume_raw_string_end(text: str, start: int, delimiter: str) -> int:
    '''Return the index right after a raw string closing delimiter, or len(text).'''
    closing = f'){delimiter}"'
    end = text.find(closing, start)
    return end + len(closing) if end != -1 else len(text)


def _scan_cpp_quoted_includes(text: str) -> list[str]:
    '''Extract quoted #include targets outside C/C++ comments and literals.'''
    collapsed = text.replace('\\\r\n', '').replace('\\\n', '')
    includes: list[str] = []
    index = 0
    length = len(collapsed)
    at_line_start = True

    while index < length:
        char = collapsed[index]
        if char == '\n':
            at_line_start = True
            index += 1
            continue
        if char in (' ', '\t', '\r'):
            index += 1
            continue
        if collapsed.startswith('//', index):
            newline = collapsed.find('\n', index + 2)
            index = newline if newline != -1 else length
            continue
        if collapsed.startswith('/*', index):
            end = collapsed.find('*/', index + 2)
            segment = collapsed[index + 2:] if end == -1 else collapsed[index + 2:end]
            if '\n' in segment:
                at_line_start = True
            index = end + 2 if end != -1 else length
            continue

        if char == '#' and at_line_start:
            directive_chars = ['#']
            index += 1
            while index < length and collapsed[index] != '\n':
                if collapsed.startswith('//', index):
                    newline = collapsed.find('\n', index + 2)
                    index = newline if newline != -1 else length
                    break
                if collapsed.startswith('/*', index):
                    end = collapsed.find('*/', index + 2)
                    if end == -1:
                        index = length
                        break
                    directive_chars.append(' ')
                    index = end + 2
                    continue
                directive_chars.append(collapsed[index])
                index += 1
            match = _QUOTED_INCLUDE_RE.match(''.join(directive_chars))
            if match is not None:
                includes.append(match.group(1))
            at_line_start = False
            continue

        raw_match = _RAW_STRING_START_RE.match(collapsed, index)
        if raw_match is not None and (
            index == 0
            or not (collapsed[index - 1].isalnum() or collapsed[index - 1] == '_')
        ):
            index = _consume_raw_string_end(
                collapsed, raw_match.end(), raw_match.group(1)
            )
            at_line_start = False
            continue

        if char in ('"', "'"):
            quote = char
            index += 1
            while index < length:
                current = collapsed[index]
                if current == '\\':
                    index += 2
                    continue
                index += 1
                if current == quote or current == '\n':
                    break
            at_line_start = False
            continue

        at_line_start = False
        index += 1

    return includes


def _normalize_relative_posix(
    base_dir: PurePosixPath,
    target: str,
) -> PurePosixPath | None:
    '''Normalize target relative to base_dir under analysis root, or None on escape.'''
    parts = [part for part in base_dir.parts if part != '.']
    for part in PurePosixPath(target).parts:
        if part == '..':
            if not parts:
                return None
            parts.pop()
            continue
        parts.append(part)
    return PurePosixPath(*parts) if parts else None


def _validate_include_target_file(
    analysis_directory: Path,
    candidate_path: Path,
    display_name: str,
) -> Path:
    '''Resolve one local helper file and ensure it stays within analysis_directory.'''
    try:
        source_path = candidate_path.resolve(strict=True)
        source_path.relative_to(analysis_directory)
    except (FileNotFoundError, OSError, ValueError) as error:
        raise GridSubmissionError(
            f'Analysis include file is missing or outside the analysis directory: '
            f'{display_name}'
        ) from error
    if not source_path.is_file():
        raise GridSubmissionError(f'Analysis include is not a file: {display_name}')
    return source_path


def _resolve_nested_local_include(
    analysis_directory: Path,
    including_rel: str,
    target: str,
) -> tuple[str, Path] | None:
    '''Validate a quoted #include target and return (arcname, path) if local.'''
    if not target or '\x00' in target:
        raise GridSubmissionError(
            f'Analysis helper {including_rel} contains an invalid '
            f'#include path: {target!r}'
        )
    if PurePosixPath(target).is_absolute() or Path(target).is_absolute():
        raise GridSubmissionError(
            f'Analysis helper {including_rel} includes an absolute path, '
            f'which is not supported for grid submission: {target}'
        )

    including_dir_rel = PurePosixPath(including_rel).parent
    normalized_rel = _normalize_relative_posix(including_dir_rel, target)
    if normalized_rel is None:
        raise GridSubmissionError(
            f'Analysis helper {including_rel} includes a path outside '
            f'the analysis directory: {target}'
        )

    target_posix = PurePosixPath(target)
    enclosing_candidate = analysis_directory / including_dir_rel / target_posix
    if enclosing_candidate.is_symlink() or enclosing_candidate.exists():
        resolved = _validate_include_target_file(
            analysis_directory, enclosing_candidate, f'{including_rel}: {target}'
        )
        return normalized_rel.as_posix(), resolved

    is_explicit_relative = (
        target == '.'
        or target.startswith(('./', '../'))
        or '..' in target_posix.parts
    )
    if is_explicit_relative:
        raise GridSubmissionError(
            f'Analysis helper {including_rel} includes a missing local file: {target}'
        )

    root_candidate = analysis_directory / target_posix
    if root_candidate.is_symlink() or root_candidate.exists():
        resolved = _validate_include_target_file(
            analysis_directory, root_candidate, f'{including_rel}: {target}'
        )
        return target_posix.as_posix(), resolved

    return None


def _create_analysis_include_archive(
    analysis_script: Path,
    analysis_class: Any,
    archive_path: Path | None,
) -> Path | None:
    '''Archive Analysis.include_paths and transitive local helper includes.'''
    include_paths = getattr(analysis_class, 'include_paths', None)
    if not include_paths:
        return None
    if not isinstance(include_paths, (list, tuple)):
        raise GridSubmissionError('Analysis.include_paths must be a list of paths.')

    analysis_directory = analysis_script.parent.resolve()
    resolved_includes: list[tuple[str, Path]] = []
    explicit_paths: set[str] = set()
    staged_paths: set[str] = set()
    pending: list[tuple[str, Path]] = []

    for value in include_paths:
        if not isinstance(value, str) or not value:
            raise GridSubmissionError(
                'Analysis.include_paths entries must be non-empty strings.'
            )
        relative_path = Path(value)
        if relative_path.is_absolute() or '..' in relative_path.parts:
            raise GridSubmissionError(
                f'Analysis include path must stay below the analysis directory: {value}'
            )
        normalized_path = relative_path.as_posix()
        if normalized_path in explicit_paths:
            raise GridSubmissionError(
                f'Analysis.include_paths contains a duplicate path: {value}'
            )
        explicit_paths.add(normalized_path)
        source_path = _validate_include_target_file(
            analysis_directory,
            analysis_directory / relative_path,
            value,
        )
        staged_paths.add(normalized_path)
        entry = (normalized_path, source_path)
        resolved_includes.append(entry)
        pending.append(entry)

    index = 0
    while index < len(pending):
        current_rel, current_path = pending[index]
        index += 1
        try:
            header_text = current_path.read_bytes().decode('utf-8', errors='replace')
        except OSError as error:
            raise GridSubmissionError(
                f'Cannot read analysis include file {current_rel}: {error}'
            ) from error
        for target in _scan_cpp_quoted_includes(header_text):
            nested = _resolve_nested_local_include(
                analysis_directory, current_rel, target
            )
            if nested is None:
                continue
            nested_rel = nested[0]
            if nested_rel not in staged_paths:
                staged_paths.add(nested_rel)
                resolved_includes.append(nested)
                pending.append(nested)

    try:
        with tarfile.open(archive_path, 'w:gz') as archive:
            for relative_path, source_path in resolved_includes:
                archive.add(source_path, arcname=relative_path, recursive=False)
    except (OSError, tarfile.TarError) as error:
        raise GridSubmissionError(
            f'Cannot create analysis include archive {archive_path}: {error}'
        ) from error

    return archive_path.resolve()


def _create_analysis_instance(
    analysis_module: ModuleType,
    analysis_script: Path,
    args: argparse.Namespace,
) -> Any:
    '''Construct an Analysis instance from an already loaded module.'''
    if not hasattr(analysis_module, 'Analysis'):
        raise GridSubmissionError(
            'Grid submission requires an Analysis class to be defined '
            'in the analysis script.'
        )

    constructor_arguments = vars(args).copy()
    constructor_arguments['unknown'] = list(getattr(args, 'remaining', []))
    try:
        return analysis_module.Analysis(constructor_arguments)
    except Exception as error:
        raise GridSubmissionError(
            f'Could not construct Analysis from {analysis_script}: {error}'
        ) from error


def _validated_analysis_samples(analysis_class: Any) -> dict[str, dict[str, Any]]:
    '''Select and validate samples.'''
    if hasattr(analysis_class, 'samples'):
        provided_samples = analysis_class.samples
    elif hasattr(analysis_class, 'process_list'):
        provided_samples = analysis_class.process_list
    else:
        raise GridSubmissionError(
            'Analysis must define samples (or the deprecated process_list).'
        )
    if not isinstance(provided_samples, dict):
        raise GridSubmissionError('Analysis samples must be a dictionary.')
    try:
        samples = validate_sample_list(provided_samples)
    except SystemExit as error:
        raise GridSubmissionError('Analysis samples are invalid.') from error
    if not samples:
        raise GridSubmissionError('Analysis samples must not be empty.')
    return samples


def _reject_sample_event_limits(analysis_class: Any) -> None:
    '''Reject event limits with ambiguous multi-job semantics.'''
    for field in ('n_events', 'n_events_max'):
        if getattr(analysis_class, field, None) is not None:
            raise GridSubmissionError(
                f'Analysis.{field} is not supported for grid submission '
                'because samples may be split across multiple jobs.'
            )
    provided_samples = getattr(
        analysis_class,
        'samples',
        getattr(analysis_class, 'process_list', None),
    )
    if not isinstance(provided_samples, dict):
        return
    for sample_name, sample in provided_samples.items():
        if isinstance(sample, dict):
            for field in ('n-events', 'n-events-max'):
                if sample.get(field) is not None:
                    raise GridSubmissionError(
                        f'Sample-level {field} is not supported for grid '
                        f'submission (sample {sample_name!r}) because one sample '
                        'may be split across multiple jobs.'
                    )


def _apply_fraction(
    input_urls: list[str],
    fraction: float,
    sample_name: str,
) -> list[str]:
    '''Select whole files according to the existing per-sample fraction rule.'''
    event_counts = [_event_count(url) for url in input_urls]
    target = math.floor(sum(event_counts) * fraction)
    if target <= 0:
        raise GridSubmissionError(
            f'Fraction {fraction} leaves no events for sample {sample_name!r}.'
        )
    selected = []
    selected_events = 0
    for url, count in zip(input_urls, event_counts):
        if selected_events >= target:
            break
        selected.append(url)
        selected_events += count
    LOGGER.info(
        'Applied fraction %s to sample %s: %d/%d files selected for '
        '%d requested events.',
        fraction,
        sample_name,
        len(selected),
        len(input_urls),
        target,
    )
    return selected


def _event_count(url: str) -> int:
    '''Read the ``events`` entry count through ROOT for fraction planning.'''
    try:
        import ROOT  # type: ignore
    except ImportError as error:
        raise GridSubmissionError(
            'ROOT is unavailable for fraction-based XRootD planning.'
        ) from error
    try:
        input_file = ROOT.TFile.Open(url, 'READ')
    except OSError:
        input_file = None
    if not input_file or input_file.IsZombie():
        raise GridSubmissionError(f'Cannot open XRootD input file: {redact_input_query(url)}')
    try:
        events = input_file.Get('events')
        if events is None:
            raise GridSubmissionError(f'Input file has no events tree: {redact_input_query(url)}')
        return int(events.GetEntries())
    finally:
        input_file.Close()


def submit_grid_submission(
    args: argparse.Namespace,
    analysis_module: ModuleType,
) -> None:
    '''Start the isolated DIRAC helper for one parsed grid submission.'''
    install_root = _fccanalyses_root()
    runner = _require_file(
        str(install_root / 'scripts' / 'dirac' / 'run_dirac_submission.sh'),
        'DIRAC submission launcher',
    )
    helper = _require_file(
        str(install_root / 'python' / 'dirac_submit_helper.py'),
        'DIRAC submission helper',
    )

    with tempfile.TemporaryDirectory(prefix='fccanalyses-dirac-') as directory:
        user_build_payload = None
        if args.ship_local_build:
            try:
                build = validate_user_build()
                archive = create_user_build_archive(
                    build,
                    Path(directory) / 'fccanalyses-payload.tar.gz',
                )
            except SoftwarePayloadError as error:
                raise GridSubmissionError(str(error)) from error
            key4hep_setup = str(build.key4hep_setup)
            user_build_payload = UserBuildPayload(
                archive_path=str(archive.path),
                size_bytes=archive.size_bytes,
            )
        else:
            key4hep_setup = os.environ.get('KEY4HEP_STACK')
            if not key4hep_setup:
                raise GridSubmissionError(
                    'KEY4HEP_STACK is unset. Source the intended Key4hep stack '
                    'before submitting to the grid.'
                )

        request = create_grid_submission_request(
            args,
            analysis_module,
            key4hep_setup=key4hep_setup,
            user_build_payload=user_build_payload,
            analysis_include_archive_path=(
                Path(directory) / 'analysis-includes.tar.gz'
            ),
        )
        request_path = Path(directory) / 'submission-request.json'
        request.write_json(request_path)

        LOGGER.info('Worker Key4hep setup: %s', request.key4hep_setup)
        if request.key4hep_release is not None:
            LOGGER.info('Worker Key4hep release: %s', request.key4hep_release)
        if user_build_payload is None:
            LOGGER.info('Worker runtime: FCCAnalyses from the Key4hep stack')
        else:
            LOGGER.info('Worker runtime: shipped local FCCAnalyses build (%.1f MiB)',
                        user_build_payload.size_bytes / 1024**2)
        LOGGER.info('Starting isolated DIRAC submission client.')

        try:
            subprocess.run(
                [str(runner), str(helper)],
                check=True,
                env=_dirac_environment(request_path),
            )
        except subprocess.CalledProcessError as error:
            raise SystemExit(error.returncode) from error


def _fccanalyses_root() -> Path:
    '''Return the install prefix selected by the FCCAnalyses setup.'''
    local_dir = os.environ.get('FCCANA_LOCAL_DIR')
    if local_dir:
        return Path(local_dir).expanduser().resolve() / 'install'
    return Path(__file__).resolve().parents[1]


def _dirac_environment(request_path: Path) -> dict[str, str]:
    '''Return the minimum environment required by the clean DIRAC child.'''
    inherited_names = (
        'HOME',
        'USER',
        'LOGNAME',
        'TMPDIR',
        'LANG',
        'LC_ALL',
        'TERM',
        'X509_USER_CERT',
        'X509_USER_KEY',
        'X509_USER_PROXY',
        'DIRACSYSCONFIG',
        'DIRAC_SETUP',
        'DIRAC_GROUP',
        'FCC_GRID_SETUP',
    )
    environment = {
        name: os.environ[name]
        for name in inherited_names
        if os.environ.get(name)
    }
    environment['PATH'] = '/usr/bin:/bin'
    environment['FCCANALYSES_SUBMISSION_REQUEST'] = str(request_path)
    return environment


def _require_file(path_value: str, description: str) -> Path:
    path = Path(path_value).expanduser().resolve()
    if not path.is_file():
        raise GridSubmissionError(f'{description} not found: {path}')
    return path


def _validate_lfn(lfn: str) -> None:
    path = PurePosixPath(lfn)
    if not lfn.startswith('/'):
        raise GridSubmissionError(f'input LFN must be absolute: {lfn}')
    if path.name in {'', '.', '..'}:
        raise GridSubmissionError(f'input LFN must name a file: {lfn}')
    if '..' in path.parts:
        raise GridSubmissionError(f"input LFN must not contain '..': {lfn}")


def _require_unique_inputs(
    inputs: tuple[str, ...] | list[str], description: str
) -> None:
    seen = set()
    for value in inputs:
        if value in seen:
            raise GridSubmissionError(f'duplicate {description}: {value}')
        seen.add(value)


def _require_single_name(value: object, option: str) -> str:
    if (
        not isinstance(value, str)
        or not value
        or value in {'.', '..'}
        or PurePosixPath(value).name != value
    ):
        raise GridSubmissionError(f'{option} must be a single name, not a path.')
    return value


def _require_catalogue_path(value: object) -> str | None:
    if value is None:
        return None
    if not isinstance(value, str) or not value.strip():
        raise GridSubmissionError('--output-dir must be a non-empty relative path.')
    path = PurePosixPath(value)
    if path.is_absolute() or '..' in path.parts:
        raise GridSubmissionError(
            '--output-dir must be a relative catalogue path without "..".'
        )
    return value


def _require_optional_nonempty_string(value: object, option: str) -> str | None:
    if value is None:
        return None
    if not isinstance(value, str) or not value.strip():
        raise GridSubmissionError(f'{option} must be a non-empty string.')
    return value


def _require_key4hep_setup(path_value: str) -> Path:
    setup = _require_file(path_value, 'Key4hep setup script')
    if not setup.is_relative_to(KEY4HEP_ROOT / 'releases'):
        raise GridSubmissionError(
            'For now, only stable Key4hep releases are supported for Grid submission.\n'
            f'Current setup: {setup}\n'
        )
    return setup


def _key4hep_release_id(setup: Path) -> str:
    '''Read the release identifier immediately after the CVMFS releases directory.'''
    parts = setup.relative_to(KEY4HEP_ROOT / 'releases').parts
    if len(parts) < 3:
        raise GridSubmissionError(
            f'Cannot identify the Key4hep release from {setup}. '
            'Source a stable Key4hep release before submitting.'
        )
    if not parts[1].endswith('-opt'):
        raise GridSubmissionError(
            'Standard Grid submission requires an optimised Key4hep release. '
            'Source Key4hep without -d before submitting.'
        )
    return parts[0]
