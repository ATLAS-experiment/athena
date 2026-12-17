#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def HIMonTool(flags):
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    HIMonTool = GenericMonitoringTool(flags, 'HIMonTool')
    HIMonTool.HistPath = 'HeavyIon'

    HIMonTool.defineHistogram( 'FCalEt', path='EXPERT', type='TH1F',
                                title='FCalEt; FCal #Sigma E_{T} [MeV] ;Events', opt='Sumw2',
                                xbins=500, xmin=0, xmax=5000000 )
    HIMonTool.defineHistogram( 'FCalEtA', path='EXPERT', type='TH1F',
                                title='FCalEtA; FCal_{A} #Sigma E_{T} [MeV] ;Events', opt='Sumw2',
                                xbins=500, xmin=0, xmax=5000000 )
    HIMonTool.defineHistogram( 'FCalEtC', path='EXPERT', type='TH1F',
                                title='FCalEtC; FCal #Sigma E_{T} [MeV] ;Events', opt='Sumw2',
                                xbins=500, xmin=0, xmax=5000000 )

    return HIMonTool

def PhysValHIGMCfg(flags, name='PhysValHI', **kwargs):
    acc = ComponentAccumulator()

    kwargs.setdefault("HIMonTool", HIMonTool(flags))

    acc.addEventAlgo(CompFactory.PhysValHIGM(name, **kwargs))
    return acc
