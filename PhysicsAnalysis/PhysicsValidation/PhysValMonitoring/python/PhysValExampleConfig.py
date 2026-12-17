#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import HIMode

def PhysValExampleCfg(flags, **kwargs):
    acc = ComponentAccumulator()

    from AthenaCommon.Constants import WARNING
    kwargs.setdefault("EnableLumi", False)
    kwargs.setdefault("OutputLevel", WARNING)
    kwargs.setdefault("DetailLevel", 10)
    kwargs.setdefault("TauContainerName", "TauJets")
    kwargs.setdefault("PhotonContainerName", "Photons")
    kwargs.setdefault("ElectronContainerName", "Electrons")

    # Keep this disabled for now
    kwargs.setdefault("DoExMET", False)
    kwargs.setdefault("DoExJet", flags.PhysVal.doJet)
    kwargs.setdefault("DoExTau", flags.PhysVal.doTau)
    kwargs.setdefault("METContainerName", "")

    if flags.Reco.EnableHI and flags.Reco.HIMode != HIMode.UPC:
        kwargs.setdefault("JetContainerName", "DFAntiKt4HIJets")

    acc.setPrivateTools(CompFactory.PhysVal.PhysValExample(**kwargs))
    return acc


def EventInfoMonTool(flags):
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    evtMonTool = GenericMonitoringTool(flags, 'evtMonTool')
    evtMonTool.HistPath = 'EventInfo'

    evtMonTool.defineHistogram( 'EventInfo_beamSpotWeight', path='EXPERT', type='TH1F',
                                title='beamSpotWeight; weight ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=10 )
    evtMonTool.defineHistogram( 'EventInfo_averageInteractionsPerCrossing', path='EXPERT', type='TH1F',
                                weight='EventInfo_beamSpotWeight',
                                title='averageInteractionsPerCrossing; average-#mu ;Events', opt='Sumw2',
                                xbins=350, xmin=0, xmax=350 )
    evtMonTool.defineHistogram( 'EventInfo_actualInteractionsPerCrossing', path='EXPERT', type='TH1F',
                                weight='EventInfo_beamSpotWeight',
                                title='actualInteractionsPerCrossing; actual-#mu ;Events', opt='Sumw2',
                                xbins=350, xmin=0, xmax=350 )
    evtMonTool.defineHistogram( 'EventInfo_beamPosSigmaX', path='EXPERT', type='TH1F',
                                weight='EventInfo_beamSpotWeight',
                                title='beamPosSigmaX; #sigma_{x} [mm] ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=0.1 )
    evtMonTool.defineHistogram( 'EventInfo_beamPosSigmaY', path='EXPERT', type='TH1F',
                                weight='EventInfo_beamSpotWeight',
                                title='beamPosSigmaY; #sigma_{y} [mm] ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=0.1 )
    evtMonTool.defineHistogram( 'EventInfo_beamPosSigmaXY', path='EXPERT', type='TH1F',
                                weight='EventInfo_beamSpotWeight',
                                title='beamPosSigmaXY; #sigma_{xy} [mm] ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=0.1 )
    evtMonTool.defineHistogram( 'EventInfo_beamPosSigmaZ', path='EXPERT', type='TH1F',
                                weight='EventInfo_beamSpotWeight',
                                title='beamPosSigmaZ; #sigma_{z} [mm] ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=100 )

    return evtMonTool

def KinematicsMonTool(flags, particleType):
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    monTool = GenericMonitoringTool(flags, particleType+'MonTool')
    monTool.HistPath = 'Summary/'+particleType

    monTool.defineHistogram(
        'Summary_'+particleType+'_n', path='EXPERT', type='TH1F',
        weight='beamSpotWeight',
        title='Number of '+particleType+'; n ;Events',
        opt='Sumw2', xbins=50, xmin=0, xmax=50 )
    monTool.defineHistogram(
        'Summary_'+particleType+'_et', path='EXPERT', type='TH1F',
        weight='beamSpotWeights',
        title='E_{T} of '+particleType+'; E_{T} (GeV) ; Number of '+particleType,
        opt='Sumw2', xbins=200, xmin=0, xmax=200 )
    monTool.defineHistogram(
        'Summary_'+particleType+'_eta', path='EXPERT', type='TH1F',
        weight='beamSpotWeights',
        title='#eta of '+particleType+'; #eta ; Number of '+particleType,
        opt='Sumw2', xbins=200, xmin=-5, xmax=5 )
    monTool.defineHistogram(
        'Summary_'+particleType+'_phi', path='EXPERT', type='TH1F',
        weight='beamSpotWeights',
        title='#varphi of '+particleType+'; #varphi ; Number of '+particleType,
        opt='Sumw2', xbins=128, xmin=-3.2, xmax=3.2 )
    monTool.defineHistogram(
        'Summary_'+particleType+'_lead_et', path='EXPERT', type='TH1F',
        weight='beamSpotWeight',
        title='E_{T} of lead '+particleType+'; E_{T} (GeV) ;Events',
        opt='Sumw2', xbins=200, xmin=0, xmax=200 )
    monTool.defineHistogram(
        'Summary_'+particleType+'_lead_eta', path='EXPERT', type='TH1F',
        weight='beamSpotWeight',
        title='#eta of lead '+particleType+'; #eta ;Events',
        opt='Sumw2', xbins=200, xmin=-5, xmax=5 )
    monTool.defineHistogram(
        'Summary_'+particleType+'_lead_phi', path='EXPERT', type='TH1F',
        weight='beamSpotWeight',
        title='#varphi of '+particleType+'; #varphi ;Events',
        opt='Sumw2', xbins=128, xmin=-3.2, xmax=3.2 )

    return monTool

def TrackVertexMonTool(flags):
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    trkVtxMonTool = GenericMonitoringTool(flags, 'trkVtxMonTool')
    trkVtxMonTool.HistPath = 'Summary/TrackAndVertex'

    trkVtxMonTool.defineHistogram( 'Summary_TrackAndVertex_ntrk', path='EXPERT', type='TH1F',
                                   weight='beamSpotWeight',
                                   title='Number of tracks; n ;Events', opt='Sumw2',
                                   xbins=3000, xmin=0, xmax=3000 )
    trkVtxMonTool.defineHistogram( 'Summary_TrackAndVertex_nvtx', path='EXPERT', type='TH1F',
                                   weight='beamSpotWeight',
                                   title='Number of vertices; n ;Events', opt='Sumw2',
                                   xbins=150, xmin=0, xmax=150 )

    trkVtxMonTool.defineHistogram( 'Summary_TrackAndVertex_x', path='EXPERT', type='TH1F',
                                   weight='beamSpotWeights',
                                   title='Vertex x; x ;Number of vertices', opt='Sumw2',
                                   xbins=200, xmin=-1, xmax=1 )
    trkVtxMonTool.defineHistogram( 'Summary_TrackAndVertex_y', path='EXPERT', type='TH1F',
                                   weight='beamSpotWeights',
                                   title='Vertex y; y ;Number of vertices', opt='Sumw2',
                                   xbins=300, xmin=-1.5, xmax=1.5 )
    trkVtxMonTool.defineHistogram( 'Summary_TrackAndVertex_z', path='EXPERT', type='TH1F',
                                   weight='beamSpotWeights',
                                   title='Vertex z; z ;Number of vertices', opt='Sumw2',
                                   xbins=200, xmin=-250, xmax=250 )

    return trkVtxMonTool

def METMonTool(flags):
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    metMonTool = GenericMonitoringTool(flags, 'METMonTool')
    metMonTool.HistPath = 'Summary/MET'

    metMonTool.defineHistogram( 'Summary_MET_Ex', path='EXPERT', type='TH1F',
                                weight='beamSpotWeight',
                                title='MET RefFinal Ex; E_{x}^{miss} ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=400 )
    metMonTool.defineHistogram( 'Summary_MET_Ey', path='EXPERT', type='TH1F',
                                weight='beamSpotWeight',
                                title='MET RefFinal Ey; E_{y}^{miss} ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=400 )
    metMonTool.defineHistogram( 'Summary_MET_Et', path='EXPERT', type='TH1F',
                                weight='beamSpotWeight',
                                title='MET RefFinal Et; E_{t}^{miss} ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=400 )
    metMonTool.defineHistogram( 'Summary_MET_SumEt', path='EXPERT', type='TH1F',
                                weight='beamSpotWeight',
                                title='MET RefFinal SumEt; #Sum E_{t} ;Events', opt='Sumw2',
                                xbins=100, xmin=0, xmax=2000 )

    return metMonTool

def PhysValExampleGMCfg(flags, name='PhysValExample', **kwargs):
    acc = ComponentAccumulator()

    kwargs.setdefault("EventInfoMonTool", EventInfoMonTool(flags))
    kwargs.setdefault("EleMonTool", KinematicsMonTool(flags, 'Electron'))
    kwargs.setdefault("PhotonMonTool", KinematicsMonTool(flags, 'Photon'))
    kwargs.setdefault("MuonMonTool", KinematicsMonTool(flags, 'Muon'))
    kwargs.setdefault("TrkVtxMonTool", TrackVertexMonTool(flags))

    kwargs.setdefault("DoExTau", flags.PhysVal.doTau)
    if kwargs["DoExTau"]:
        kwargs.setdefault("TauMonTool", KinematicsMonTool(flags, 'Tau'))

    kwargs.setdefault("DoExJet", flags.PhysVal.doJet)
    if kwargs["DoExJet"]:
        kwargs.setdefault("JetMonTool", KinematicsMonTool(flags, 'Jet'))
        kwargs.setdefault("JetContainerName", "DFAntiKt4HIJets"
                          if flags.Reco.EnableHI and flags.Reco.HIMode is not HIMode.UPC else "AntiKt4EMTopoJets")

    kwargs.setdefault("DoExMET", False)
    if kwargs["DoExMET"]:
        kwargs.setdefault("METMonTool", METMonTool(flags))

    acc.addEventAlgo(CompFactory.PhysValExampleGM(name, **kwargs))
    return acc
