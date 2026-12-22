"""Test HTCondor worker command construction without a Condor service."""
import importlib.util
from pathlib import Path
import shlex
import sys
import unittest
from unittest.mock import Mock, patch


PYTHON_DIR = Path(__file__).resolve().parents[2] / 'python'
sys.path.insert(0, str(PYTHON_DIR))


class BatchWorkerTest(unittest.TestCase):
    def test_global_verbosity_precedes_run_not_analysis_arguments(self):
        # Loading the real sample resolver needs ROOT; worker script generation
        # receives already-resolved files and must not load them itself.
        spec = importlib.util.spec_from_file_location('batch_worker', PYTHON_DIR / 'batch.py')
        batch = importlib.util.module_from_spec(spec)
        with patch.dict(sys.modules, {'sample': Mock()}):
            spec.loader.exec_module(batch)
        for key, flags in ((None, []), ('verbose', ['-v']),
                           ('more_verbose', ['-vv']), ('most_verbose', ['-vvv'])):
            with self.subTest(flag=key):
                options = {'remaining': ['-v']}
                if key:
                    options[key] = True
                config = {
                    'sample-list': {'x': {'output-stem': 'x'}},
                    'key4hep-stack': 'setup.sh', 'fccana-dir': None,
                    'full-analysis-path': 'analysis.py', 'n-threads': 1,
                    'cli-arguments': options,
                }
                script = batch.create_subjob_script(config, 'x', [['input.root']], 0)
                argv = shlex.split(script.splitlines()[-1])
                self.assertEqual(argv[:argv.index('analysis.py')], ['fccanalysis', *flags, 'run'])
                self.assertEqual(argv[-2:], ['--', '-v'])
