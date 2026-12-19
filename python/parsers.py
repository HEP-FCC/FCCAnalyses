'''
Parsers for the fccanalysis sub-commands
'''

import argparse
import sys


def parse_command_arguments(parser: argparse.ArgumentParser) -> argparse.Namespace:
    '''Parse the command once and retain custom analysis arguments after --.'''
    arguments = sys.argv[1:]
    framework_arguments = arguments[:arguments.index('--')] if '--' in arguments else arguments
    if 'submit' in framework_arguments and any(
        argument == '--where' or argument.startswith(('--where=', '-w'))
        for argument in framework_arguments
    ):
        parser.error(
            "'fccanalysis submit --where' (or '-w') is no longer supported.\n"
            'Select the backend as a subcommand:\n'
            '  fccanalysis submit ht-condor analysis.py\n'
            '  fccanalysis submit grid analysis.py [grid options]\n'
            "See 'fccanalysis submit --help' for available backends."
        )
    args = parser.parse_args(framework_arguments)
    if args.command == 'run' and args.test_file is not None and not args.test:
        parser.error('--test-file requires --test')

    try:
        separator_index = arguments.index('--')
    except ValueError:
        if not hasattr(args, 'remaining'):
            args.remaining = []
        return args

    args.remaining = arguments[separator_index + 1:]
    accepts_custom_arguments = args.command in {'run', 'submit'}
    if args.remaining and not accepts_custom_arguments:
        parser.error('arguments after -- are only supported by run and submit')
    return args


def _positive_integer(value):
    '''Parse a positive integer command-line value.'''
    try:
        parsed = int(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError(
            f'expected an integer, got {value!r}'
        ) from error
    if parsed <= 0:
        raise argparse.ArgumentTypeError('value must be greater than zero')
    return parsed


def _nonzero_integer(value):
    '''Parse a nonzero integer command-line value.'''
    parsed = int(value)
    if parsed == 0:
        raise argparse.ArgumentTypeError('thread count must not be zero')
    return parsed


def setup_build_parser(parser):
    '''
    Arguments for the build sub-command
    '''
    build_args = parser.add_argument_group('Build arguments')
    build_args.add_argument('-c', '--clean-build',
                            action='store_true',
                            default=False,
                            help='do a clean build')
    build_args.add_argument(
        '-j', '--build-threads',
        type=int,
        default=1,
        help='number of threads when building (equivalent to `make -j`)'
    )
    build_args.add_argument('--acts-on',
                            action='store_true',
                            default=False,
                            help='enable ACTS based analyzers')
    build_args.add_argument(
        '--no-source',
        action='store_true',
        default=False,
        help='do not build EDM4hep RDataSource'
    )


def setup_test_parser(parser):
    '''
    Arguments for the test sub-command
    '''
    test_args = parser.add_argument_group('Test arguments')
    test_args.add_argument(
        '-R', '--tests-regex',
        type=str,
        help='Run tests matching regular expression (e.g. run only unit tests '
             'with "^UT")'
    )
    test_args.add_argument(
        '-E', '--exclude-regex',
        type=str,
        help='Exclude tests matching regular expression'
    )
    test_args.add_argument(
        '-j', '--parallel',
        type=int,
        default=-1,
        help='number of tests running in parallel (equivalent to `ctest -j`)'
    )


# _____________________________________________________________________________
def setup_pin_parser(parser):
    '''
    Arguments for the pin sub-command
    '''
    pin_args = parser.add_argument_group('Pin arguments')
    pin_args.add_argument('-c', '--clear',
                          action='store_true',
                          default=False,
                          help='clear analysis pin')
    pin_args.add_argument('-f', '--force',
                          action='store_true',
                          default=False,
                          help='force recreate analysis pin')
    pin_args.add_argument('-s', '--show',
                          action='store_true',
                          default=False,
                          help='show pinned stack')


# _____________________________________________________________________________
def setup_submit_parser(parser):
    '''
    Define command line arguments for the submit sub-command.
    '''
    submit_parsers = parser.add_subparsers(
        title='submission backends',
        dest='where',
        required=True
    )

    # Sub-parser for HTCondor
    htcondor_parser = submit_parsers.add_parser(
        'ht-condor',
        help='submit through HTCondor',
        description='Submit an FCCAnalyses run through HTCondor.',
        epilog=(
            'Arguments after -- are passed as custom arguments to Analysis '
            'on every planned worker job.'
        ),
    )
    htcondor_parser.add_argument(
        'anascript_path',
        type=str,
        help='path to the analysis script'
    )

    # Sub-parser for DIRAC-managed grid
    grid_parser = submit_parsers.add_parser(
        'grid',
        help='submit through the DIRAC-managed grid',
        description='Submit an FCCAnalyses run to the DIRAC-managed grid.',
        epilog=(
            'Arguments after -- are passed as custom arguments to Analysis '
            'on every planned worker job.'
        ),
    )
    setup_grid_submit_parser(grid_parser)

    # Sub-parser for Slurm (not yet implemented)
    submit_parsers.add_parser(
        'slurm',
        help='submit through Slurm (not yet implemented)',
        description='Submission through Slurm is not yet implemented.'
    )
# _____________________________________________________________________________
def setup_grid_submit_parser(parser):
    '''Define arguments accepted by the DIRAC grid backend.'''
    parser.add_argument('anascript_path', help='path to analysis script')
    parser.add_argument(
        '--force', action='store_true',
        help='automatically confirm grid submission and deletion of conflicting '
             'output files; use with caution'
    )
    input_mode = parser.add_mutually_exclusive_group()
    input_mode.add_argument(
        '--input',
        default=None,
        nargs='+',
        metavar='INPUT_PATH',
        help='remote file or directory path(s)'
    )
    input_mode.add_argument(
        '--input-file-list',
        default=None,
        metavar='LIST_FILE',
        help='text file containing physical remote input paths'
    )
    input_mode.add_argument(
        '--input-lfn-list',
        default=None,
        metavar='LFN_LIST',
        help='text file containing one DIRAC LFN per line'
    )
    parser.add_argument(
        '-o', '--output',
        type=str,
        metavar='OUTPUT_FILE',
        default='output.root',
        help='base output ROOT filename (suffixed per job)'
    )
    parser.add_argument(
        '--output-dir',
        metavar='OUTPUT_DIR',
        default=None,
        help='output directory relative to your DIRAC catalogue root (default: root)'
    )
    parser.add_argument(
        '--output-se',
        default=None,
        metavar='STORAGE_ELEMENT',
        help='override the DIRAC-selected storage element for output files'
    )
    grouping = parser.add_mutually_exclusive_group()
    grouping.add_argument(
        '--files-per-job',
        type=_positive_integer,
        default=None,
        metavar='COUNT',
        help='number of input files processed by each grid job; overrides '
            'sample n-chunks when supplied'
    )
    grouping.add_argument(
        '--n-chunks',
        dest='n_chunks',
        type=_positive_integer,
        default=None,
        metavar='COUNT',
        help='requested number of jobs/output chunks; overrides '
            'sample n-chunks when supplied'
    )
    parser.add_argument(
        '--sample-name',
        default=None,
        metavar='NAME',
        help='optional label for a direct CLI input sample and its output file'
    )
    parser.add_argument(
        '--site',
        default=None,
        metavar='SITE',
        help='restrict jobs to this DIRAC computing site'
    )
    parser.add_argument(
        '--mode',
        choices=('wms', 'local'),
        default='wms',
        help='submit to the WMS or execute through local DIRAC mode (default: wms)'
    )
    parser.add_argument(
        '--ship-local-build',
        action='store_true',
        help='ship the active locally built FCCAnalyses installation'
    )
    parser.add_argument(
        '--output-format',
        choices=('ttree', 'rntuple'),
        default=None,
        help='choose the output ROOT file format used by each worker'
    )
    parser.add_argument(
        '-j', '--ncpus', '--n-threads',
        type=_nonzero_integer,
        default=None,
        help='threads per job (currently limited to 1; default: '
             'Analysis.n_threads, otherwise 1)'
    )
    parser.add_argument(
        '--stride',
        type=_positive_integer,
        default=None,
        help='stride used by each worker; overrides a sample stride'
    )
# _____________________________________________________________________________
def setup_run_parser(parser):
    '''
    Define command line arguments for the run sub-command.
    '''
    parser.add_argument(
        'anascript_path',
        help='path to analysis script'
    )
    parser.add_argument(
        '--output-dir',
        type=str,
        default=None,
        help='global output directory'
    )
    parser.add_argument(
        '--output-format',
        choices=('ttree', 'rntuple'),
        default=None,
        help='choose the output ROOT file format (default: follow the events '
             'TTree or RNTuple format in the first input file)'
    )
    parser.add_argument(
        '-j', '--ncpus', '--n-threads',
        type=int,
        default=None,
        help='set number of threads to run in'
    )
    parser.add_argument(
        '-a', '--analysis-name',
        type=str,
        default=None,
        help='analysis name, mostly used for the output path'
    )

    eos_access_group = parser.add_mutually_exclusive_group()
    eos_access_group.add_argument(
        '--use-eos-mount',
        action='store_false',
        default=None,
        help='Do not convert /eos/... paths to XRootD URLs for discovery or '
             'processing (modern Analysis scripts only)',
        dest='use_xrootd'
    )
    eos_access_group.add_argument(
        '--no-filepath-rewrites',
        action='store_true',
        help=argparse.SUPPRESS,
        dest='deprecated_no_filepath_rewrites'
    )
    eos_access_group.add_argument(
        '--apply-filepath-rewrites',
        action='store_true',
        help=argparse.SUPPRESS,
        dest='deprecated_apply_filepath_rewrites'
    )

    # Independent sample
    independent_sample_group = parser.add_argument_group('Independent sample')
    input_source_group = independent_sample_group.add_mutually_exclusive_group()
    input_source_group.add_argument(
        '-i', '--input',
        default=None,
        nargs='+',
        metavar='INPUT_PATH',
        help='location(s) of the input ROOT file(s)'
    )
    input_source_group.add_argument(
        '--input-file-list',
        type=str,
        default=None,
        metavar='LIST_FILE',
        help='location of the text file containing list of input ROOT files'
    )
    parser.add_argument(
        '-o', '--output',
        type=str,
        default=None,
        metavar='OUTPUT_FILE',
        help='directly sets location of the output ROOT file'
    )
    independent_sample_group.add_argument(
        '-s', '--sample-name',
        type=str,
        default=None,
        help='sample name, mostly used for the output path'
    )
    parser.add_argument(
        '--n-chunks',
        dest='n_chunks',
        type=_positive_integer,
        default=None,
        help='number of output chunks per sample; overrides sample n-chunks'
    )
    parser.add_argument(
        '--n-events', '--nevents',
        dest='nevents',
        type=int,
        default=None,
        help='specify max number of events to process'
    )
    parser.add_argument(
        '--stride',
        type=_positive_integer,
        default=None,
        help='stride through events; overrides sample stride'
    )

    # Testing
    test_group = parser.add_argument_group('Tests and benchmarking')
    test_group.add_argument(
        '--test',
        action='store_true',
        default=None,
        help='run over the test input file'
    )
    test_group.add_argument(
        '--test-file',
        type=str,
        default=None,
        help='test file for modern Analysis scripts (requires --test)'
    )

    test_group.add_argument(
        '--bench',
        action='store_true',
        default=False,
        help='save benchmark results to a JSON file'
    )

    # Graph
    graph_group = parser.add_argument_group('Graph production')
    graph_group.add_argument(
        '-g', '--graph',
        action='store_true',
        default=None,
        help='generate computational graph of the analysis'
    )
    graph_group.add_argument(
        '--graph-path',
        type=str,
        default=None,
        help='analysis graph save path, should end with \'.dot\' or \'.png\''
    )

    # Data source
    parser.add_argument(
        '--use-data-source', action='store_true', default=False,
        help='use EDM4hep RDataSource to construct dataframe')

    # Progress bar
    progressbar_group = parser.add_mutually_exclusive_group()
    progressbar_group.add_argument(
        '-p', '--progress-bar',
        action='store_true',
        default=None,
        help='Show a progress bar during the execution',
        dest='progress_bar'
    )
    progressbar_group.add_argument(
        '--no-progress-bar',
        action='store_false',
        default=None,
        help='Do not show a progress bar during the execution',
        dest='progress_bar'
    )


# _____________________________________________________________________________
def setup_run_parser_final(parser):
    '''
    Define command line arguments for the final sub-command.
    '''
    parser.add_argument('anascript_path',
                        help='path to analysis_final script')
    parser.add_argument('-g', '--graph', action='store_true', default=False,
                        help='generate computational graph of the analysis')
    parser.add_argument('--graph-path', type=str, default='',
                        help='analysis graph save path, should end with '
                        '\'.dot\' or \'.png\'')
    parser.add_argument(
        '-w', '--do-weighted',
        action='store_true', default=None,
        help='whether to use sum of weights to scale the results'
    )


# _____________________________________________________________________________
def setup_run_parser_plots(parser):
    '''
    Define command line arguments for the plots sub-command.
    '''
    parser.add_argument('script_path', help='path to the plots script')
    parser.add_argument('--input-dir', type=str, default=None,
                        help='input directory location')
    parser.add_argument('--output-dir', type=str, default=None,
                        help='output directory location')
    parser.add_argument('--legend-text-size', type=float, default=None,
                        help='text size for the legend elements')
    parser.add_argument('--legend-x-min', type=float, default=None,
                        help='minimal x position of the legend')
    parser.add_argument('--legend-x-max', type=float, default=None,
                        help='maximal x position of the legend')
    parser.add_argument('--legend-y-min', type=float, default=None,
                        help='minimal y position of the legend')
    parser.add_argument('--legend-y-max', type=float, default=None,
                        help='maximal y position of the legend')


# _____________________________________________________________________________
def setup_run_parser_combine(parser):
    '''
    Define command line arguments for the combine sub-command.
    '''
    parser.add_argument('script_path', help="path to the combine script")

# _____________________________________________________________________________
def setup_run_parser_fit(parser):
    '''
    Define command line arguments for the fit sub-command.
    '''
    parser.add_argument('script_path', help="path to the object-oriented fit script")
    parser.add_argument('-o', '--output', type=str, default="generated_datacard.txt",
                        help="path to save the output text datacard")
    parser.add_argument('-b', '--backend', type=str, choices=['combine', 'pyhf'], default='combine',
                        help="fitting backend infrastructure to target")
    parser.add_argument('-e', '--execute', action='store_true',
                        help="automatically execute the fit calculation backend after generating the model")

# _____________________________________________________________________________
def setup_subparsers(topparser):
    '''
    Sets all sub-parsers for all sub-commands
    '''

    # Instantiate sub-parsers
    parser_build = topparser.add_parser(
        'build',
        help='build and install local analysis')
    parser_test = topparser.add_parser(
        'test',
        help='test whole or a part of the analysis framework')
    parser_pin = topparser.add_parser(
        'pin',
        help='pin fccanalyses to the current version of Key4hep stack')
    parser_submit = topparser.add_parser(
        'submit',
        help="submit the analysis to be run on a remote machine(s)")
    parser_run = topparser.add_parser(
        'run',
        help="run a RDataFrame based FCC analysis")
    parser_run_final = topparser.add_parser(
        'final',
        help="run a RDataFrame based FCC analysis final configuration")
    parser_run_plots = topparser.add_parser(
        'plots',
        help="run a RDataFrame based FCC analysis plot configuration")
    parser_run_combine = topparser.add_parser(
        'combine',
        help="prepare combine cards to run basic template fits")
    parser_run_fit = topparser.add_parser(
        'fit',
        help="generate combine datacards using object-oriented Python config."
             "Use '-- [args]' to forward custom flags directly to the backend engine.")
    parser_extract = topparser.add_parser(
        'extract',
        help='Extract fit parameters and uncertainties directly from Combine ROOT files'
    )
    parser_extract.add_argument(
        'input_path',
        type=str,
        help='Path to a higgsCombine ROOT file, or a directory containing one.'
    )

    # Register sub-parsers
    setup_build_parser(parser_build)
    setup_test_parser(parser_test)
    setup_pin_parser(parser_pin)
    setup_submit_parser(parser_submit)
    setup_run_parser(parser_run)
    setup_run_parser_final(parser_run_final)
    setup_run_parser_plots(parser_run_plots)
    setup_run_parser_combine(parser_run_combine)
    setup_run_parser_fit(parser_run_fit)
