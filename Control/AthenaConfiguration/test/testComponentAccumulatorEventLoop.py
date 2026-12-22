#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Tests of the ComponentAccumulator in analysis releases without Gaudi, where
# the components are EventLoop configurations

import unittest

from AthenaCommon.CFElements import findSubSequence
from AthenaConfiguration.AccumulatorCache import AccumulatorCache
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator, ConfigurationError
from AthenaConfiguration.ComponentFactory import CompFactory


def SystematicsSvcCfg(**kwargs):
    acc = ComponentAccumulator()
    acc.addService(CompFactory.CP.SystematicsSvc('SystematicsSvc', **kwargs), primary=True)
    return acc


@AccumulatorCache
def SelectionToolCfg(flag):
    acc = ComponentAccumulator()
    acc.setPrivateTools(CompFactory.CP.AsgFlagSelectionTool('SelectionTool', selectionFlags=[flag]))
    return acc


def SelectionAlgCfg(name, **kwargs):
    acc = ComponentAccumulator()
    kwargs.setdefault('selectionTool', acc.popToolsAndMerge(SelectionToolCfg('flag')))
    kwargs.setdefault('systematicsService', acc.getPrimaryAndMerge(SystematicsSvcCfg(sigmaRecommended=1)))
    acc.addEventAlgo(CompFactory.CP.AsgSelectionAlg(name, **kwargs))
    return acc


class TestComponentAccumulator(unittest.TestCase):

    def setUp(self):
        self.top = ComponentAccumulator()

    def tearDown(self):
        self.top.wasMerged()

    def test_merge(self):
        """Components from several configuration functions get deduplicated"""
        self.top.merge(SelectionAlgCfg('Alg1', particles='Jets'))
        self.top.merge(SelectionAlgCfg('Alg2', particles='Muons'))
        self.top.merge(SelectionAlgCfg('Alg1', particles='Jets'))
        self.top.merge(SystematicsSvcCfg(systematicsRegex='^$'))

        self.assertEqual([alg.name for alg in self.top.getEventAlgos()], ['Alg1', 'Alg2'])
        self.assertEqual(len(self.top.getServices()), 1)
        self.assertEqual(self.top.getService('SystematicsSvc')._properties,
                         {'sigmaRecommended': 1, 'systematicsRegex': '^$'})
        alg = self.top.getEventAlgo('Alg1')
        self.assertEqual(alg.selectionTool.selectionFlags, ['flag'])
        self.assertEqual(alg.systematicsService.name, 'SystematicsSvc')
        self.assertIsNot(alg.selectionTool, self.top.getEventAlgo('Alg2').selectionTool)
        self.top.printConfig(withDetails=True, summariseProps=True)

    def test_conflict(self):
        """Different settings of the same component can't be merged"""
        self.top.merge(SelectionAlgCfg('Alg1', particles='Jets'))
        other = SelectionAlgCfg('Alg1', particles='Muons')
        with self.assertRaises(ValueError):
            self.top.merge(other)
        other.wasMerged()

    def test_sequences(self):
        """Sequences are EventLoop ones"""
        acc = ComponentAccumulator()
        acc.addSequence(CompFactory.AthSequencer('MySequence'))
        acc.merge(SelectionAlgCfg('Alg1'), sequenceName='MySequence')
        self.top.merge(acc)

        sequence = self.top.getSequence('MySequence')
        self.assertIs(findSubSequence(self.top.getSequence(), 'MySequence'), sequence)
        self.assertEqual([alg.name for alg in self.top.getEventAlgos('MySequence')], ['Alg1'])
        self.top.dropEventAlgo('Alg1', sequence='MySequence')
        self.assertEqual(self.top.getEventAlgos('MySequence'), [])

    def test_publicTool(self):
        """Public tools are created by the job, the components refer to them"""
        from AnaAlgorithm.PythonConfig import flatCppConfig
        acc = ComponentAccumulator()
        tool = acc.addPublicTool(CompFactory.CP.AsgFlagSelectionTool('PublicTool', selectionFlags=['flag']))
        acc.addEventAlgo(CompFactory.CP.AsgSelectionAlg('Alg', selectionTool=tool))
        self.top.merge(acc)

        alg = self.top.getEventAlgo('Alg')
        self.assertIs(alg.selectionTool, self.top.getPublicTool('PublicTool'))
        self.assertEqual(alg.selectionTool.componentType(), 'AsgTool')
        self.assertEqual(flatCppConfig(alg), {'selectionTool': 'CP::AsgFlagSelectionTool/PublicTool'})
        # a private tool can't become public afterwards
        private = CompFactory.CP.AsgFlagSelectionTool('PrivateTool')
        CompFactory.CP.AsgSelectionAlg('Alg2', selectionTool=private)
        with self.assertRaises(ConfigurationError):
            ComponentAccumulator().addPublicTool(private)

    def test_athenaOnly(self):
        """What EventLoop doesn't have fails clearly"""
        with self.assertRaises(ConfigurationError):
            self.top.addCondAlgo(CompFactory.CP.AsgSelectionAlg('CondAlg'))
        with self.assertRaises(ConfigurationError):
            self.top.getIO()
        with self.assertRaises(ConfigurationError):
            self.top.run()
        with self.assertRaises(ConfigurationError):
            self.top.createApp()


if __name__ == '__main__':
    unittest.main()
