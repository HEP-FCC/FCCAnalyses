"""Check luminosity scaling on histmaker ROOT files."""

from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest

try:
    import ROOT
except ModuleNotFoundError as error:
    if error.name != 'ROOT':
        raise
    raise unittest.SkipTest('Plot scaling tests require PyROOT') from error

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'python'))

from do_plots import determine_lumi_scaling, mapHistosFromHistmaker


class HistmakerScalingTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.params = SimpleNamespace(
            inputDir=directory.name, intLumi=10.,
            procs={'signal': {'s': ['signal']},
                   'backgrounds': {'b': ['background']}})

    def write_hist(self, name, scaled, lumi, events=100):
        path = Path(self.params.inputDir) / f'{name}.root'
        with ROOT.TFile(str(path), 'RECREATE'):
            hist = ROOT.TH1D('mass', '', 1, 0., 1.)
            hist.Fill(0.5, 2.)
            hist.Write()
            if scaled is not None:
                ROOT.TParameter(bool)('scaled', scaled).Write()
            if lumi is not None:
                ROOT.TParameter(float)('intLumi', lumi).Write()
            if scaled is False:
                ROOT.TParameter(float)('crossSection', 5.).Write()
                ROOT.TParameter(float)('kfactor', 2.).Write()
                ROOT.TParameter(float)('matchingEfficiency', 0.5).Write()
                ROOT.TParameter(int)('eventsProcessed', events).Write()

    def yields(self, do_scale):
        config = {'ana-type': 'histmaker', 'do-scale': do_scale,
                  'int-lumi': self.params.intLumi}
        signal, background = mapHistosFromHistmaker(
            config, 'mass', self.params, {'scaleSig': 3.})
        return signal['s'][0].Integral(), background['b'][0].Integral()

    def test_rescale_each_file_from_its_own_luminosity(self):
        self.write_hist('signal', True, 10.)
        self.write_hist('background', True, 5.)
        self.assertEqual(self.yields(True), (6., 4.))
        self.assertEqual(self.yields(False), (6., 2.))

    def test_unscaled_files(self):
        self.write_hist('signal', False, 10.)
        self.write_hist('background', False, 10., events=25)
        self.assertEqual(self.yields(False), (6., 2.))
        signal, background = self.yields(True)
        self.assertAlmostEqual(signal, 3.)
        self.assertAlmostEqual(background, 4.)

    def test_float_luminosity_round_trip(self):
        self.params.intLumi = 0.1
        self.write_hist('signal', True, 0.1)
        self.write_hist('background', True, 0.1)
        self.assertEqual(self.yields(True), (6., 2.))

    def test_cannot_normalize_empty_sample(self):
        self.write_hist('signal', False, 10., events=0)
        self.write_hist('background', True, 10.)
        with self.assertRaises(SystemExit) as error:
            self.yields(True)
        self.assertEqual(error.exception.code, 3)

    def test_legacy_files_without_scaling_flag(self):
        self.write_hist('signal', None, 10.)
        self.write_hist('background', None, 5.)
        self.assertEqual(self.yields(False), (60., 20.))
        self.params.intLumi = 1.
        self.assertEqual(self.yields(False), (6., 2.))

    def test_staged_files_still_require_scaling_flag(self):
        self.write_hist('signal', None, 10.)
        with ROOT.TFile(f'{self.params.inputDir}/signal.root') as infile:
            with self.assertRaises(SystemExit) as error:
                determine_lumi_scaling({'ana-type': 'staged'}, infile)
            self.assertEqual(error.exception.code, 3)

    def test_cannot_rescale_from_zero_or_missing_luminosity(self):
        self.write_hist('background', True, 10.)
        for lumi in (0., None):
            with self.subTest(lumi=lumi):
                self.write_hist('signal', True, lumi)
                with self.assertRaises(SystemExit) as error:
                    self.yields(True)
                self.assertEqual(error.exception.code, 3)
