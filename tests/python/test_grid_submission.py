'''Tests for the Key4hep-side grid submission frontend.'''

import argparse
import importlib.util
import sys
import tarfile
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch


REPOSITORY_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPOSITORY_ROOT / 'python'))

from grid_submission import (
    GridSubmissionError,
    _create_analysis_include_archive,
    _key4hep_release_id,
    _read_lfn_input,
    _reject_sample_event_limits,
    _require_key4hep_setup,
    _scan_cpp_quoted_includes,
    _create_analysis_instance,
    _resolve_grid_cli_input_sample,
    _resolve_grid_sample_inputs,
    create_grid_submission_request,
    submit_grid_submission,
)
from parsers import setup_submit_parser
from submission import SubmissionRequest, UserBuildPayload, plan_jobs


class GridSubmissionFrontendTest(unittest.TestCase):
    '''Exercise parsing, request creation, and the isolated child hand-off.'''

    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        directory = Path(temporary.name).resolve()
        self.key4hep_root = directory / 'key4hep'
        self.key4hep_setup = (
            self.key4hep_root / 'releases' / 'test-release'
            / 'x86_64-almalinux9-gcc14.2.0-opt' / 'key4hep-stack' / 'setup.sh'
        )
        self.key4hep_setup.parent.mkdir(parents=True)
        self.key4hep_setup.touch()
        repository = patch('grid_submission.KEY4HEP_ROOT', self.key4hep_root)
        repository.start()
        self.addCleanup(repository.stop)

    @staticmethod
    def make_submit_parser() -> argparse.ArgumentParser:
        parser = argparse.ArgumentParser()
        setup_submit_parser(parser)
        return parser

    def parse_grid_arguments(
        self,
        analysis_script: str,
        arguments: list[str],
    ) -> argparse.Namespace:
        return self.make_submit_parser().parse_args(
            ['grid', analysis_script, *arguments]
        )

    @staticmethod
    def load_analysis_module(path):
        specification = importlib.util.spec_from_file_location('test_analysis', path)
        module = importlib.util.module_from_spec(specification)
        specification.loader.exec_module(module)
        return module

    @staticmethod
    def write_lfn_input(directory: Path) -> Path:
        path = directory / 'input-lfns.txt'
        path.write_text(
            '\n/fcc/user/a/alice/input-1.root\n'
            ' /fcc/user/a/alice/input-2.root \n',
            encoding='utf-8',
        )
        return path

    @staticmethod
    def write_modern_analysis(path: Path, body: str = '        pass\n') -> None:
        path.write_text(
            'class Analysis:\n'
            '    analyzers = None\n'
            '    output = []\n'
            '    def __init__(self, arguments):\n'
            f'{body}',
            encoding='utf-8',
        )

    @staticmethod
    def grid_arguments(lfn_input: Path) -> list[str]:
        return [
            '--input-lfn-list',
            str(lfn_input),
            '--output',
            'analysis.root',
            '--files-per-job',
            '2',
            '--output-dir',
            'analysis/results',
            '--output-se',
            'CERN-DST-EOS',
            '--site',
            'LCG.CERN.ch',
        ]

    def test_lfn_list_ignores_comments_and_preserves_order(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            listing = Path(directory) / 'inputs.txt'
            listing.write_text(
                '# first comment\n  /fcc/user/a/alice/b.root  \n'
                '  # indented comment\n\n/fcc/user/a/alice/a.root\n',
                encoding='utf-8',
            )
            self.assertEqual(_read_lfn_input(str(listing)), (
                '/fcc/user/a/alice/b.root', '/fcc/user/a/alice/a.root',
            ))
            listing.write_text('# comment\n  # another\n', encoding='utf-8')
            with self.assertRaisesRegex(GridSubmissionError, 'contains no LFNs'):
                _read_lfn_input(str(listing))
            listing.write_text(
                '/fcc/user/a/alice/a.root\n# comment\n/fcc/user/a/alice/a.root\n',
                encoding='utf-8',
            )
            with self.assertRaises(GridSubmissionError):
                _read_lfn_input(str(listing))

    def test_rejects_debug_release_for_standard_submission(self) -> None:
        setup = Path(str(self.key4hep_setup).replace('-opt/', '-dbg/'))
        with self.assertRaisesRegex(GridSubmissionError, 'Source Key4hep without -d'):
            _key4hep_release_id(setup)

    def test_rejects_nightly_and_custom_setup(self) -> None:
        for repository in (
            '/cvmfs/sw-nightlies.hsf.org/key4hep',
            '/cvmfs/sft-nightlies.cern.ch/key4hep',
            '/cvmfs/sw.hsf.org/custom-key4hep',
        ):
            setup = Path(repository) / self.key4hep_setup.relative_to(self.key4hep_root)
            with self.subTest(repository=repository), \
                 patch('grid_submission._require_file', return_value=setup), \
                 self.assertRaisesRegex(GridSubmissionError, 'only stable Key4hep releases'):
                _require_key4hep_setup(str(setup))

    def test_parses_lfn_contract_and_creates_request(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            include_file = root / 'helpers' / 'functions.h'
            include_file.parent.mkdir()
            include_file.write_text('int answer() { return 42; }\n', encoding='utf-8')
            self.write_modern_analysis(
                analysis_script,
                '        self.include_paths = ["helpers/functions.h"]\n',
            )
            args = self.parse_grid_arguments(
                str(analysis_script),
                [
                    '--input-lfn-list', str(self.write_lfn_input(root)),
                    '--output-se', 'CERN-DST-EOS',
                    '--site', 'LCG.CERN.ch',
                    '--stride', '5',
                    '--ncpus', '2',
                    '--output-format', 'rntuple',
                    '--force',
                ],
            )

            args.remaining = ['--output', 'custom.root', '--nevents', '100']
            with self.assertLogs('FCCAnalyses.grid_submission', level='WARNING') as logs:
                request = create_grid_submission_request(
                    args,
                    self.load_analysis_module(analysis_script),
                    key4hep_setup=str(key4hep_setup),
                    analysis_include_archive_path=root / 'includes.tar.gz',
                )
            self.assertEqual(logs.records[0].getMessage(),
                             'Grid submission currently supports one CPU per job '
                             '(requested: 2, using: 1).')
            self.assertEqual(request.key4hep_setup, str(self.key4hep_root / 'setup.sh'))
            self.assertEqual(request.key4hep_release, 'test-release')

            with tarfile.open(request.analysis_include_archive) as archive:
                self.assertEqual(archive.getnames(), ['helpers/functions.h'])

            module = self.load_analysis_module(analysis_script)
            for cli, script, warning in (
                (None, 3, 3), (-2, 3, -2), (1, 3, None), (None, 0, 'error'),
            ):
                with self.subTest(cli=cli, script=script):
                    if script is not None:
                        module.Analysis.n_threads = script
                    options = ['--input-lfn-list', str(self.write_lfn_input(root))]
                    if cli is not None:
                        options.extend(['-j', str(cli)])
                    cpu_args = self.parse_grid_arguments(str(analysis_script), options)
                    if warning == 'error':
                        with self.assertRaisesRegex(GridSubmissionError, 'nonzero integer'):
                            create_grid_submission_request(cpu_args, module, str(key4hep_setup))
                    else:
                        log_check = (self.assertLogs if warning is not None else self.assertNoLogs)
                        with log_check('FCCAnalyses.grid_submission', level='WARNING') as logs:
                            cpu_request = create_grid_submission_request(
                                cpu_args, module, str(key4hep_setup),
                                analysis_include_archive_path=root / 'cpu-includes.tar.gz',
                            )
                        self.assertEqual(cpu_request.worker_ncpus, 1)
                        if warning is not None:
                            self.assertEqual(logs.records[0].getMessage(),
                                             'Grid submission currently supports one CPU per job '
                                             f'(requested: {warning}, using: 1).')

        self.assertEqual(request.analysis_script, str(analysis_script.resolve()))
        self.assertEqual(request.input_mode, 'dirac-lfn')
        self.assertEqual(
            request.samples[0].inputs,
            ('/fcc/user/a/alice/input-1.root', '/fcc/user/a/alice/input-2.root'),
        )
        self.assertIsNone(request.files_per_job)
        self.assertEqual(len(plan_jobs(request)), 1)
        self.assertIsNone(request.n_chunks)
        self.assertEqual(request.output_file, 'output.root')
        self.assertIsNone(request.output_path)
        self.assertEqual(request.output_se, 'CERN-DST-EOS')
        self.assertEqual(request.destination_site, 'LCG.CERN.ch')
        self.assertEqual(request.submit_mode, 'wms')
        self.assertTrue(request.force)
        self.assertIsNone(request.user_build_payload)
        self.assertIsNotNone(request.analysis_include_archive)
        self.assertEqual(request.run_arguments, tuple(args.remaining))
        self.assertEqual(request.worker_stride, 5)
        self.assertEqual(request.worker_ncpus, 1)
        self.assertEqual(request.worker_output_format, 'rntuple')
        self.assertRegex(request.submission_id, r'^\d{8}T\d{6}Z$')

    def test_parses_lfn_chunk_override(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            self.write_modern_analysis(analysis_script)
            args = self.parse_grid_arguments(
                str(analysis_script),
                [
                    '--input-lfn-list', str(self.write_lfn_input(root)),
                    '--output', 'analysis.root',
                    '--output-dir', 'analysis/results',
                    '--n-chunks', '2',
                ],
            )

            request = create_grid_submission_request(
                args,
                self.load_analysis_module(analysis_script),
                key4hep_setup=str(key4hep_setup),
            )

        self.assertIsNone(request.files_per_job)
        self.assertEqual(request.n_chunks, 2)

    def test_resolves_analysis_lfn_inputs_and_rejects_mixed_sources(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            key4hep_setup = self.key4hep_setup
            lfn_list = self.write_lfn_input(root)
            global_script = root / 'global-lfns.py'
            sample_script = root / 'sample-lfns.py'
            mixed_script = root / 'mixed.py'
            self.write_modern_analysis(
                global_script,
                f'        self.input_lfn_list = {str(lfn_list)!r}\n',
            )
            self.write_modern_analysis(
                sample_script,
                '        self.samples = {\n'
                f'            "signal": {{"input-lfn-list": {str(lfn_list)!r}}}\n'
                '        }\n',
            )
            self.write_modern_analysis(
                mixed_script,
                '        self.samples = {\n'
                f'            "signal": {{"input-lfn-list": {str(lfn_list)!r}}},\n'
                '            "background": {"input-files": [\n'
                '                "root://storage.example.org//data/a.root"\n'
                '            ]},\n'
                '        }\n',
            )

            global_request = create_grid_submission_request(
                self.parse_grid_arguments(str(global_script), []),
                self.load_analysis_module(global_script),
                key4hep_setup=str(key4hep_setup),
            )
            sample_request = create_grid_submission_request(
                self.parse_grid_arguments(str(sample_script), []),
                self.load_analysis_module(sample_script),
                key4hep_setup=str(key4hep_setup),
            )
            with self.assertRaisesRegex(GridSubmissionError, 'cannot mix'):
                create_grid_submission_request(
                    self.parse_grid_arguments(str(mixed_script), []),
                    self.load_analysis_module(mixed_script),
                    key4hep_setup=str(key4hep_setup),
                )

        self.assertEqual(global_request.input_mode, 'dirac-lfn')
        self.assertIsNone(global_request.samples[0].name)
        self.assertEqual(sample_request.samples[0].name, 'signal')
        self.assertEqual(plan_jobs(sample_request)[0].sample_name, 'signal')

    def test_rejects_fraction_for_script_lfn_sample(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            lfn_list = self.write_lfn_input(root)
            self.write_modern_analysis(
                analysis_script,
                '        self.samples = {"signal": {'
                f'"input-lfn-list": {str(lfn_list)!r}, "fraction": 0.5'
                '}}\n',
            )
            args = self.parse_grid_arguments(str(analysis_script), [])
            with self.assertRaisesRegex(
                GridSubmissionError, 'Fraction-based selection.*signal'
            ):
                create_grid_submission_request(
                    args, self.load_analysis_module(analysis_script),
                    key4hep_setup=str(self.key4hep_setup),
                )

    def test_rejects_sample_name_for_script_inputs(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            lfn_list = self.write_lfn_input(root)
            analysis_script = root / 'analysis.py'
            for body in (
                f'        self.input_lfn_list = {str(lfn_list)!r}\n',
                '        self.samples = {"signal": '
                f'{{"input-lfn-list": {str(lfn_list)!r}}}}}\n',
            ):
                with self.subTest(body=body):
                    self.write_modern_analysis(analysis_script, body)
                    args = self.parse_grid_arguments(
                        str(analysis_script), ['--sample-name', 'custom']
                    )
                    with self.assertRaisesRegex(GridSubmissionError, '--sample-name requires'):
                        create_grid_submission_request(
                            args, self.load_analysis_module(analysis_script),
                            key4hep_setup=str(self.key4hep_setup),
                        )

    def test_cli_input_overrides_script_samples_without_warning(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            lfn_list = self.write_lfn_input(root)
            input_list = root / 'physical-inputs.txt'
            input_list.write_text('root://storage.example.org//data/a.root\n',
                                  encoding='utf-8')
            self.write_modern_analysis(
                analysis_script,
                '        self.samples = {"signal": {"fraction": 0.5}}\n',
            )
            for options in (
                ['--input-lfn-list', str(lfn_list)],
                ['--input', 'root://storage.example.org//data/a.root'],
                ['--input-file-list', str(input_list)],
            ):
                with self.subTest(options=options):
                    args = self.parse_grid_arguments(str(analysis_script), options)
                    with self.assertNoLogs('FCCAnalyses.grid_submission', level='WARNING'):
                        request = create_grid_submission_request(
                            args, self.load_analysis_module(analysis_script),
                            key4hep_setup=str(self.key4hep_setup),
                        )
                    self.assertNotEqual(request.samples[0].name, 'signal')

    def test_resolves_analysis_samples_for_xrootd_mode(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            include_file = root / 'include' / 'functions.h'
            include_file.parent.mkdir()
            include_file.write_text('int answer() { return 42; }\n', encoding='utf-8')
            analysis_script.write_text(
                'class Analysis:\n'
                '    analyzers = None\n'
                '    output = []\n'
                '    def __init__(self, arguments):\n'
                '        self.input_dir = "/eos/experiment/fcc/test"\n'
                '        self.include_paths = ["include/functions.h"]\n'
                '        self.samples = {\n'
                '            "signal": {"n-chunks": 2, "stride": 3},\n'
                '            "background": {},\n'
                '        }\n',
                encoding='utf-8',
            )
            args = self.parse_grid_arguments(
                str(analysis_script),
                [
                    '--output', 'analysis.root',
                    '--output-dir', 'analysis/results',
                    '--n-chunks', '2',
                ],
            )

            def discover(directory_name: str) -> list[str]:
                if directory_name.endswith('/signal'):
                    return [
                        'root://eospublic.cern.ch//eos/experiment/fcc/test/signal/a.root',
                        'root://eospublic.cern.ch//eos/experiment/fcc/test/signal/b.root',
                    ]
                return [
                    'root://eospublic.cern.ch//eos/experiment/fcc/test/background/a.root',
                ]

            with patch('grid_submission.resolve_directory', side_effect=discover), \
                    self.assertLogs('FCCAnalyses.grid_submission', level='DEBUG') as logs:
                request = create_grid_submission_request(
                    args,
                    self.load_analysis_module(analysis_script),
                    key4hep_setup=str(key4hep_setup),
                    analysis_include_archive_path=root / 'includes.tar.gz',
                )
            self.assertEqual(
                [record.getMessage() for record in logs.records
                 if 'overrides sample n-chunks' in record.getMessage()],
                ['--n-chunks=2 overrides sample n-chunks=2 for signal.'],
            )
            with tarfile.open(request.analysis_include_archive) as archive:
                self.assertEqual(archive.getnames(), ['include/functions.h'])
                archived_file = archive.extractfile('include/functions.h')
                self.assertIsNotNone(archived_file)
                self.assertEqual(
                    archived_file.read(),
                    b'int answer() { return 42; }\n',
                )

        self.assertEqual(request.input_mode, 'xrootd')
        self.assertEqual(request.n_chunks, 2)
        self.assertEqual([sample.name for sample in request.samples], ['signal', 'background'])
        self.assertEqual(request.samples[0].chunks, 2)
        self.assertEqual(request.samples[0].stride, 3)
        self.assertTrue(request.analysis_include_archive.endswith('includes.tar.gz'))

    def test_resolves_sample_input_files_for_grid(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            self.write_modern_analysis(
                analysis_script,
                '        self.samples = {\n'
                '            "signal": {"input-files": [\n'
                '                "root://storage.example.org//data/a.root"\n'
                '            ]}\n'
                '        }\n',
            )
            args = self.parse_grid_arguments(str(analysis_script), [])

            with patch(
                'grid_submission.resolve_inputs',
                return_value=['root://storage.example.org//data/a.root'],
            ) as resolve:
                request = create_grid_submission_request(
                    args,
                    self.load_analysis_module(analysis_script),
                    key4hep_setup=str(key4hep_setup),
                )

        resolve.assert_called_once_with(['root://storage.example.org//data/a.root'])
        self.assertEqual(
            request.samples[0].inputs,
            ('root://storage.example.org//data/a.root',),
        )

    def test_rejects_malformed_sample_input_files_before_fallback(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            self.write_modern_analysis(
                analysis_script,
                '        self.input_dir = "root://storage.example.org//data"\n'
                '        self.samples = {"signal": {"input-files": "bad.root"}}\n',
            )
            args = self.parse_grid_arguments(str(analysis_script), [])
            with self.assertLogs('FCCAnalyses.run', level='ERROR') as logs, \
                    patch('grid_submission.resolve_directory') as discover:
                with self.assertRaisesRegex(GridSubmissionError, 'samples are invalid'):
                    create_grid_submission_request(
                        args, self.load_analysis_module(analysis_script),
                        key4hep_setup=str(self.key4hep_setup),
                    )
            self.assertIn('input-files must be a non-empty list', logs.output[0])
            discover.assert_not_called()

    def test_rejects_duplicate_grid_sample_inputs(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            analysis_script = Path(directory) / 'analysis.py'
            path = 'root://storage.example.org//data/a.root'
            self.write_modern_analysis(
                analysis_script,
                '        self.samples = {"signal": '
                f'{{"input-files": [{path!r}, {path!r}]}}}}\n',
            )
            args = self.parse_grid_arguments(str(analysis_script), [])
            with self.assertRaisesRegex(GridSubmissionError, 'Duplicate input path'):
                create_grid_submission_request(
                    args, self.load_analysis_module(analysis_script),
                    key4hep_setup=str(self.key4hep_setup),
                )

    def test_grid_jobs_preserve_explicit_sample_file_order(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            analysis_script = Path(directory) / 'analysis.py'
            paths = [f'root://storage.example.org//{name}.root'
                     for name in ('b', 'a', 'c')]
            self.write_modern_analysis(
                analysis_script,
                f'        self.samples = {{"signal": {{"input-files": {paths!r}}}}}\n',
            )
            args = self.parse_grid_arguments(str(analysis_script), ['--n-chunks', '2'])
            request = create_grid_submission_request(
                args, self.load_analysis_module(analysis_script),
                key4hep_setup=str(self.key4hep_setup),
            )
        jobs = plan_jobs(request)
        self.assertEqual([path for job in jobs for path in job.source_inputs], paths)

    def test_rejects_malformed_lfn_source_before_fallback(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            analysis_script = Path(directory) / 'analysis.py'
            self.write_modern_analysis(
                analysis_script,
                '        self.input_dir = "root://storage.example.org//data"\n'
                '        self.samples = {"signal": {"input-lfn-list": []}}\n',
            )
            args = self.parse_grid_arguments(str(analysis_script), [])
            with self.assertLogs('FCCAnalyses.run', level='ERROR') as logs, \
                    patch('grid_submission.resolve_directory') as discover:
                with self.assertRaisesRegex(GridSubmissionError, 'samples are invalid'):
                    create_grid_submission_request(
                        args, self.load_analysis_module(analysis_script),
                        key4hep_setup=str(self.key4hep_setup),
                    )
            self.assertIn('input-lfn-list', logs.output[0])
            discover.assert_not_called()

    def test_resolves_direct_grid_cli_input(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            self.write_modern_analysis(analysis_script)
            args = self.parse_grid_arguments(
                str(analysis_script),
                ['--input', 'root://storage.example.org//data/a.root'],
            )

            with patch(
                'grid_submission.resolve_inputs',
                return_value=['root://storage.example.org//data/a.root'],
            ) as resolve:
                request = create_grid_submission_request(
                    args,
                    self.load_analysis_module(analysis_script),
                    key4hep_setup=str(key4hep_setup),
                )
            named_args = self.parse_grid_arguments(
                str(analysis_script),
                [
                    '--input', 'root://storage.example.org//data/a.root',
                    '--sample-name', 'signal',
                ],
            )
            with patch(
                'grid_submission.resolve_inputs',
                return_value=['root://storage.example.org//data/a.root'],
            ):
                named_request = create_grid_submission_request(
                    named_args,
                    self.load_analysis_module(analysis_script),
                    key4hep_setup=str(key4hep_setup),
                )

        resolve.assert_called_once_with(['root://storage.example.org//data/a.root'])
        self.assertEqual(request.samples[0].name, 'output')
        self.assertIsNone(request.samples[0].output_stem)
        self.assertEqual(plan_jobs(request)[0].output_file, 'output_0000.root')
        self.assertEqual(plan_jobs(request)[0].sample_name, 'output')
        self.assertEqual(named_request.samples[0].name, 'signal')
        self.assertEqual(named_request.samples[0].output_stem, 'signal')
        self.assertEqual(
            plan_jobs(named_request)[0].output_file, 'output_signal_0000.root'
        )

    def test_resolves_direct_grid_cli_input_file_list(self) -> None:
        input_url = 'root://storage.example.org//data/a.root?xrd.wantprot=unix'
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            input_list = root / 'inputs.txt'
            self.write_modern_analysis(analysis_script)
            input_list.write_text(input_url + '\n', encoding='utf-8')
            args = self.parse_grid_arguments(
                str(analysis_script), ['--input-file-list', str(input_list)]
            )

            request = create_grid_submission_request(
                args,
                self.load_analysis_module(analysis_script),
                key4hep_setup=str(key4hep_setup),
            )

        self.assertEqual(request.samples[0].inputs, (input_url,))
        self.assertEqual(plan_jobs(request)[0].worker_file_list_entries, (input_url,))

    def test_rejects_local_grid_input_files(self) -> None:
        with patch('grid_submission.resolve_inputs') as resolve:
            with self.assertRaisesRegex(
                GridSubmissionError,
                'In XRootD input mode, grid input files and directories',
            ) as error:
                _resolve_grid_sample_inputs(
                    'input-files', ['/local/input.root'], 'signal'
                )

        self.assertIn('--input-lfn-list', str(error.exception))
        resolve.assert_not_called()

    def test_rejects_http_grid_inputs(self) -> None:
        with self.assertRaisesRegex(GridSubmissionError, 'grid input files and directories'):
            _resolve_grid_sample_inputs(
                'input-files', ['https://example.org/input.root'], 'signal'
            )

    def test_grid_discovers_eos_through_xrootd(self) -> None:
        directory = '/eos/project/f/fccanalyses/data'
        with patch('input_resolver.os.listdir') as listdir, \
                patch('input_resolver.subprocess.run') as xrdfs:
            xrdfs.return_value.stdout = (
                '-rw-r--r-- 1 user group 1 '
                '/eos/project/f/fccanalyses/data/a.root\n'
            )
            inputs = _resolve_grid_sample_inputs('sample-input-dir', directory,
                                                 'signal')
        self.assertEqual(inputs, [
            'root://eosproject.cern.ch//eos/project/f/fccanalyses/data/a.root',
        ])
        xrdfs.assert_called_once()
        listdir.assert_not_called()

    def test_grid_converts_mounted_eos_files_from_cli_and_list(self) -> None:
        path = '/eos/home-b/bwach/events.root'
        expected = 'root://eosuser.cern.ch//eos/user/b/bwach/events.root'
        with tempfile.TemporaryDirectory() as directory:
            listing = Path(directory) / 'inputs.txt'
            listing.write_text(path + '\n', encoding='utf-8')
            for args in (SimpleNamespace(input=[path], input_file_list=None),
                         SimpleNamespace(input=None, input_file_list=str(listing))):
                with self.subTest(args=args):
                    sample = _resolve_grid_cli_input_sample(args, None)
                    self.assertEqual(sample.inputs, (expected,))

    def test_stages_optional_analysis_includes_in_lfn_mode(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            include_file = root / 'helpers' / 'functions.h'
            include_file.parent.mkdir()
            include_file.write_text('int answer() { return 42; }\n', encoding='utf-8')
            self.write_modern_analysis(
                analysis_script,
                '        self.include_paths = ["helpers/functions.h"]\n'
                '        self.samples = {"signal": {}}\n',
            )
            args = self.parse_grid_arguments(
                str(analysis_script),
                self.grid_arguments(self.write_lfn_input(root)),
            )

            request = create_grid_submission_request(
                args,
                self.load_analysis_module(analysis_script),
                key4hep_setup=str(key4hep_setup),
                analysis_include_archive_path=root / 'includes.tar.gz',
            )

            with tarfile.open(request.analysis_include_archive) as archive:
                self.assertEqual(archive.getnames(), ['helpers/functions.h'])
            self.assertIsNotNone(request.analysis_include_archive)

    def test_rejects_invalid_analysis_before_submission(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            self.write_modern_analysis(analysis_script)
            args = self.parse_grid_arguments(
                str(analysis_script),
                self.grid_arguments(self.write_lfn_input(root)),
            )

            for attribute, message in (
                ('Analysis', 'requires an Analysis class'),
                ('analyzers', 'Analysis chain not provided'),
                ('output', 'Analysis output variables not provided'),
                ('run_batch', 'run_batch analysis attribute is no longer supported'),
            ):
                with self.subTest(attribute=attribute):
                    module = self.load_analysis_module(analysis_script)
                    if attribute == 'Analysis':
                        del module.Analysis
                    elif attribute == 'run_batch':
                        module.Analysis.run_batch = True
                    else:
                        delattr(module.Analysis, attribute)
                    with patch.dict('os.environ', {'KEY4HEP_STACK': str(key4hep_setup)}):
                        with patch('grid_submission.subprocess.run') as start_child:
                            with self.assertRaisesRegex(GridSubmissionError, message):
                                submit_grid_submission(args, module)
                            start_child.assert_not_called()

    def test_rejects_sample_event_limits(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            self.write_modern_analysis(
                analysis_script,
                '        self.samples = {"signal": {"n-events-max": 10}}\n',
            )
            args = self.parse_grid_arguments(
                str(analysis_script), self.grid_arguments(self.write_lfn_input(root))
            )

            with self.assertRaisesRegex(GridSubmissionError, 'n-events-max'):
                create_grid_submission_request(
                    args,
                    self.load_analysis_module(analysis_script),
                    key4hep_setup=str(key4hep_setup),
                )

    def test_rejects_all_event_limit_spellings(self) -> None:
        for analysis in (
            SimpleNamespace(n_events=1),
            SimpleNamespace(n_events_max=1),
            SimpleNamespace(samples={'signal': {'n-events': 1}}),
            SimpleNamespace(samples={'signal': {'n-events-max': 1}}),
        ):
            with self.subTest(analysis=analysis), self.assertRaises(GridSubmissionError):
                _reject_sample_event_limits(analysis)

    def test_rejects_include_paths_outside_analysis_directory(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_directory = root / 'analysis'
            analysis_directory.mkdir()
            analysis_script = analysis_directory / 'analysis.py'
            analysis_script.touch()
            (root / 'outside.h').touch()

            with self.assertRaisesRegex(GridSubmissionError, 'must stay below'):
                _create_analysis_include_archive(
                    analysis_script,
                    SimpleNamespace(include_paths=['../outside.h']),
                    root / 'includes.tar.gz',
                )

    def test_packages_transitive_local_includes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            analysis_directory = root / 'analysis'
            helpers_directory = analysis_directory / 'helpers'
            sub_directory = helpers_directory / 'sub'
            shared_directory = analysis_directory / 'shared'
            for path in (sub_directory, shared_directory):
                path.mkdir(parents=True)

            analysis_script = analysis_directory / 'analysis.py'
            analysis_script.touch()
            (helpers_directory / 'main.h').write_text(
                '#include <vector>\n'
                '#include "ROOT/RVec.hxx"\n'
                '#include "ReconstructedParticle2MC.h"\n'
                '#include "nested.h"\n'
                '#include "shared/from_root.h"\n',
                encoding='utf-8',
            )
            (helpers_directory / 'nested.h').write_text(
                '#include "sub/leaf.h"\n'
                '#include "../shared/common.h"\n',
                encoding='utf-8',
            )
            (sub_directory / 'leaf.h').write_text(
                '#include "../nested.h"\n'
                'inline int leaf() { return 1; }\n',
                encoding='utf-8',
            )
            (shared_directory / 'common.h').write_bytes(
                b'/* Latin-1 author: M\xfcller */\n#include "from_root.h"\n'
            )
            (shared_directory / 'from_root.h').write_text(
                'inline int shared_val() { return 2; }\n',
                encoding='utf-8',
            )

            archive_path = _create_analysis_include_archive(
                analysis_script,
                SimpleNamespace(include_paths=['helpers/main.h', 'shared/from_root.h']),
                root / 'includes.tar.gz',
            )
            with tarfile.open(archive_path) as archive:
                self.assertEqual(
                    archive.getnames(),
                    [
                        'helpers/main.h',
                        'shared/from_root.h',
                        'helpers/nested.h',
                        'helpers/sub/leaf.h',
                        'shared/common.h',
                    ],
                )

    def test_scan_cpp_quoted_includes_ignores_comments_and_strings(self) -> None:
        source = (
            '// #include "../commented.h"\n'
            'int x = 1; /* multi\n'
            '   line */ # /* inline */ include \\\n'
            '   "kept_a.h" // trailing\n'
            '/* unterminated block\n'
        )
        self.assertEqual(_scan_cpp_quoted_includes(source), ['kept_a.h'])

        literals_source = (
            '#include <cmath>\n'
            'const char* s = "\\n#include \\"fake1.h\\"\\n";\n'
            "char c = '\\'';\n"
            'const char* r = R"TAG(\n'
            '#include "fake2.h"\n'
            ')TAG";\n'
            'const char* u = R"(\n'
            '#include "fake3.h"\n'
            ')";\n'
            '#  include  "kept_b.h"\n'
        )
        self.assertEqual(_scan_cpp_quoted_includes(literals_source), ['kept_b.h'])

        unterminated = (
            'const char* broken_raw = R"(\n#include "ignored_raw.h"\n'
        )
        self.assertEqual(_scan_cpp_quoted_includes(unterminated), [])
        unterminated_str = 'const char* broken = "unterminated'
        self.assertEqual(_scan_cpp_quoted_includes(unterminated_str), [])
        unterminated_directive_comment = '#include "kept_c.h" /* unclosed'
        self.assertEqual(
            _scan_cpp_quoted_includes(unterminated_directive_comment), ['kept_c.h']
        )

    def test_rejects_invalid_or_escaping_nested_includes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            analysis_directory = root / 'analysis'
            helpers_directory = analysis_directory / 'helpers'
            helpers_directory.mkdir(parents=True)
            analysis_script = analysis_directory / 'analysis.py'
            analysis_script.touch()
            outside = root / 'outside.h'
            outside.write_text('int bad();\n', encoding='utf-8')
            header = helpers_directory / 'main.h'

            invalid_cases = [
                ('#include "../../outside.h"\n', 'outside the analysis directory'),
                (
                    '#include "../../missing_outside.h"\n',
                    'outside the analysis directory',
                ),
                ('#include "/tmp/absolute.h"\n', 'absolute path'),
                ('#include ""\n', 'invalid #include path'),
                ('#include "./missing.h"\n', 'missing local file'),
                ('#include "../missing_inside.h"\n', 'missing local file'),
            ]
            for content, pattern in invalid_cases:
                with self.subTest(content=content.strip()):
                    header.write_text(content, encoding='utf-8')
                    with self.assertRaisesRegex(GridSubmissionError, pattern):
                        _create_analysis_include_archive(
                            analysis_script,
                            SimpleNamespace(include_paths=['helpers/main.h']),
                            root / 'includes.tar.gz',
                        )

            (helpers_directory / 'subdir').mkdir()
            header.write_text('#include "subdir"\n', encoding='utf-8')
            with self.assertRaisesRegex(GridSubmissionError, 'not a file'):
                _create_analysis_include_archive(
                    analysis_script,
                    SimpleNamespace(include_paths=['helpers/main.h']),
                    root / 'includes.tar.gz',
                )

            escaping_link = helpers_directory / 'escape.h'
            escaping_link.symlink_to(outside)
            header.write_text('#include "escape.h"\n', encoding='utf-8')
            with self.assertRaisesRegex(GridSubmissionError, 'missing or outside'):
                _create_analysis_include_archive(
                    analysis_script,
                    SimpleNamespace(include_paths=['helpers/main.h']),
                    root / 'includes.tar.gz',
                )

            broken_link = helpers_directory / 'broken.h'
            broken_link.symlink_to(helpers_directory / 'does_not_exist.h')
            header.write_text('#include "broken.h"\n', encoding='utf-8')
            with self.assertRaisesRegex(GridSubmissionError, 'missing or outside'):
                _create_analysis_include_archive(
                    analysis_script,
                    SimpleNamespace(include_paths=['helpers/main.h']),
                    root / 'includes.tar.gz',
                )

            header.write_text('int ok();\n', encoding='utf-8')
            with self.assertRaisesRegex(GridSubmissionError, 'duplicate path'):
                _create_analysis_include_archive(
                    analysis_script,
                    SimpleNamespace(include_paths=['helpers/main.h', 'helpers/main.h']),
                    root / 'includes.tar.gz',
                )

            with (
                patch.object(
                    Path, 'read_bytes', side_effect=OSError('permission denied')
                ),
                self.assertRaisesRegex(
                    GridSubmissionError, 'Cannot read analysis include'
                ),
            ):
                _create_analysis_include_archive(
                    analysis_script,
                    SimpleNamespace(include_paths=['helpers/main.h']),
                    root / 'includes.tar.gz',
                )

    def test_starts_clean_child_with_shipped_build_request(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            analysis_script = root / 'analysis.py'
            key4hep_setup = self.key4hep_setup
            self.write_modern_analysis(analysis_script)
            install_root = root.resolve() / 'install'
            runner = install_root / 'scripts' / 'dirac' / 'run_dirac_submission.sh'
            helper = install_root / 'python' / 'dirac_submit_helper.py'
            for path in (runner, helper):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.touch()
            args = self.parse_grid_arguments(
                str(analysis_script),
                [*self.grid_arguments(self.write_lfn_input(root)), '--ship-local-build'],
            )
            temporary_paths: list[Path] = []

            def create_archive(build, archive_path):
                self.assertEqual(build.key4hep_setup, key4hep_setup)
                archive_path.write_bytes(b'payload')
                return SimpleNamespace(path=archive_path, size_bytes=7)

            def check_child(command, check, env):
                self.assertTrue(check)
                self.assertEqual(
                    command,
                    [
                        str(runner),
                        str(helper),
                    ],
                )
                self.assertEqual(env['PATH'], '/usr/bin:/bin')
                self.assertNotIn('KEY4HEP_STACK', env)
                request_path = Path(env['FCCANALYSES_SUBMISSION_REQUEST'])
                request = SubmissionRequest.read_json(request_path)
                self.assertEqual(request.key4hep_setup, str(key4hep_setup))
                self.assertIsNone(request.key4hep_release)
                self.assertIsNotNone(request.user_build_payload)
                payload_path = Path(request.user_build_payload.archive_path)
                self.assertTrue(payload_path.is_file())
                temporary_paths.extend([request_path, payload_path])

            with patch.dict(
                'os.environ',
                {
                    'KEY4HEP_STACK': str(key4hep_setup),
                    'FCCANA_LOCAL_DIR': str(root),
                },
                clear=True,
            ):
                with patch(
                    'grid_submission.validate_user_build',
                    return_value=SimpleNamespace(key4hep_setup=key4hep_setup),
                ):
                    with patch(
                        'grid_submission.create_user_build_archive',
                        side_effect=create_archive,
                    ):
                        with patch(
                            'grid_submission.subprocess.run',
                            side_effect=check_child,
                        ):
                            with redirect_stdout(StringIO()):
                                submit_grid_submission(
                                    args, self.load_analysis_module(analysis_script)
                                )

        self.assertTrue(temporary_paths)
        self.assertTrue(all(not path.exists() for path in temporary_paths))


if __name__ == '__main__':
    unittest.main()
