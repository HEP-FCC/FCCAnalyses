"""Exercise raw local histograms without a process dictionary."""

from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

import ROOT
import run_analysis
import run_final_analysis


def build_graph(df, process):
    return [df.Histo1D(('x', '', 2, 0., 2.), 'x', 'weight')], df.Sum('weight')


class LocalProcessDictTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / 'sample').mkdir()
        self.output = self.root / 'out'
        self.chunk('one')
        self.args = SimpleNamespace(graph=False, test=False, nevents=None,
                                    do_weighted=None, ncpus=1,
                                    progress_bar=False, use_data_source=False)
        self.script = SimpleNamespace(
            nCPUS=1, inputDir=temp.name, outputDir=str(self.output),
            doScale=False, processList={'sample': {}}, build_graph=build_graph,
            cutList={'all': 'true'},
            histoList={'x': {'cols': ['x'], 'bins': [(2, 0., 2.)]}})

    def chunk(self, name, count=None):
        path = str(self.root / 'sample' / (name + '.root'))
        df = ROOT.RDataFrame(2).Define('x', 'rdfentry_ + 0.5')
        df.Define('weight', 'rdfentry_ == 0 ? 2. : -0.5').Snapshot('events', path)
        if count is not None:
            with ROOT.TFile(path, 'UPDATE'):
                ROOT.TParameter(int)('eventsProcessed', count).Write()

    def final(self):
        config = run_final_analysis.merge_config(self.args, self.script)
        run_final_analysis.run(self.script, config, self.args)
        return self.output / 'sample_all_histo.root'

    def histmaker(self):
        run_analysis.run_histmaker(self.args, self.script, __file__)
        return self.output / 'sample.root'

    def rejected(self, *runners):
        for run in runners:
            with self.subTest(stage=run.__name__):
                with self.assertRaises(SystemExit) as error:
                    run()
                self.assertEqual(error.exception.code, 3)
                self.assertFalse(list(self.output.glob('*.root')))

    def test_raw_histograms_without_counts(self):
        with ROOT.TFile(str(self.histmaker())) as f:
            self.assertEqual(f['x'].GetBinContent(1), 2.)
            self.assertEqual(f['x'].GetBinContent(2), -.5)
            self.assertFalse(f.GetKey('crossSection'))
            self.assertFalse(f.GetKey('eventsProcessed'))
        with ROOT.TFile(str(self.final())) as f:
            self.assertEqual(f['x'].Integral(), 2.)
            self.assertFalse(f['scaled'].GetVal())
            self.assertFalse(f.GetKey('eventsProcessed'))
            self.assertFalse(f.GetKey('sumOfWeights'))

    def test_incomplete_counts(self):
        self.chunk('one', 6)
        for count in (None, 0, -1, 1):
            self.chunk('two', count)
            for run in (self.histmaker, self.final):
                with self.subTest(count=count, stage=run.__name__):
                    with ROOT.TFile(str(run())) as f:
                        self.assertFalse(f.GetKey('eventsProcessed'))

    def test_incomplete_snapshot(self):
        self.chunk('two', 8)
        self.script.doTree = True
        self.rejected(self.final)

    def test_complete_counts(self):
        self.chunk('one', 6)
        self.chunk('two', 8)
        self.script.doTree = True
        for path in (self.histmaker(), self.final(), self.output / 'sample_all.root'):
            with ROOT.TFile(str(path)) as f:
                self.assertEqual(f['eventsProcessed'].GetVal(), 14)

    def test_largest_count(self):
        self.chunk('one', 2**31 - 3)
        self.chunk('two', 2)
        self.script.doTree = True
        for path in (self.histmaker(), self.final(), self.output / 'sample_all.root'):
            with ROOT.TFile(str(path)) as f:
                self.assertEqual(f['eventsProcessed'].GetVal(), 2**31 - 1)

    def test_count_overflow(self):
        self.chunk('one', 2**31 - 3)
        self.chunk('two', 3)
        self.script.doTree = True
        self.rejected(self.final)
        self.script.doTree = False
        for run, expected in ((self.histmaker, 3.), (self.final, 4.)):
            with ROOT.TFile(str(run())) as f:
                self.assertFalse(f.GetKey('eventsProcessed'))
                self.assertEqual(f['x'].Integral(), expected)

    def test_default_scaling_requires_dictionary(self):
        del self.script.doScale
        self.script.procDictAdd = {'sample': {'crossSection': 1.}}
        self.script.processList = self.script.procDictAdd
        self.rejected(self.histmaker, self.final)

    def test_weighted_final_requires_dictionary(self):
        self.script.doWeighted = True
        self.rejected(self.final)

    def test_each_process_needs_its_own_testfile(self):
        self.args.test = True
        self.rejected(self.histmaker)
        path = self.root / 'sample' / 'one.root'
        self.script.processList['sample']['testfile'] = str(path)
        self.script.processList['other'] = {}
        self.rejected(self.histmaker)
        del self.script.processList['other']
        with ROOT.TFile(str(self.histmaker())) as f:
            self.assertEqual(f['x'].Integral(), 1.5)

    def test_explicit_dictionary_is_still_loaded(self):
        self.script.procDict = str(self.root / 'missing.json')
        self.rejected(self.histmaker, self.final)

    def test_production_requires_dictionary(self):
        del self.script.inputDir
        self.script.prodTag = 'campaign'
        self.rejected(self.histmaker)
        self.script.processList['sample']['inputDir'] = str(self.root)
        with ROOT.TFile(str(self.histmaker())) as f:
            self.assertEqual(f['x'].Integral(), 1.5)


if __name__ == '__main__':
    ROOT.gInterpreter.Declare('#include "FCCAnalyses/EventFilter.h"')
    unittest.main()
