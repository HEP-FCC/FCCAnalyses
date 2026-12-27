"""Regression tests for CMS Combine datacards."""

from pathlib import Path
import sys
import tempfile
import unittest

try:
    import ROOT
except ModuleNotFoundError as error:
    if error.name != 'ROOT':
        raise
    raise unittest.SkipTest('Datacard tests require PyROOT') from error

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'python'))

import do_combine


class DatacardTest(unittest.TestCase):
    def test_long_columns(self):
        self.check_columns('higgs_signal')

    def test_integer_process_name(self):
        self.check_columns(2)

    def check_columns(self, signal):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            for sample in ('signal', 'background'):
                output = ROOT.TFile(str(directory / f'{sample}.root'), 'RECREATE')
                for name in ('h1', 'h2'):
                    hist = ROOT.TH1D(name, '', 1, 0., 1.)
                    hist.Fill(0.5)
                    hist.Write()
                output.Close()

            config = directory / 'long_columns.py'
            config.write_text(f"""
inputDir = outputDir = {tmp!r}
sig_procs = {{{signal!r}: ['signal']}}
bkg_procs = {{'background': ['background']}}
categories = ['recoil_mass_mumu', 'ee']
hist_names = ['h1', 'h2']
systs = {{'lumi': {{'type': 'lnN', 'value': 1.012345678912345, 'procs': [{signal!r}]}}}}
intLumi = 1.
mc_stats = False
""", encoding='utf-8')
            self.addCleanup(sys.modules.pop, config.stem, None)
            self.addCleanup(sys.path.remove, tmp)
            do_combine.run(str(config))
            card = (directory / 'datacard.txt').read_text(encoding='utf-8')

        rows = [line.split() for line in card.splitlines()
                if line.startswith(('bin ', 'process ', 'lumi '))]
        self.assertEqual(rows, [
            ['bin', 'recoil_mass_mumu', 'ee'],
            ['bin', 'recoil_mass_mumu', 'recoil_mass_mumu', 'ee', 'ee'],
            ['process', str(signal), 'background', str(signal), 'background'],
            ['process', '0', '1', '0', '1'],
            ['lumi', 'lnN', '1.012345678912345', '-', '1.012345678912345', '-'],
        ])


if __name__ == '__main__':
    unittest.main()
