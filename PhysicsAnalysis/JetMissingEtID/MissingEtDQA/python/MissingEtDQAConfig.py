#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

'''@file MissingEtDAQConfig.py
@contact atlas-cp-jetetmiss-jsv-conveners@cern.ch
@brief Main CA-based python configuration for MissingEtDQA
'''

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

# MET terms and their titles
METterms = {
    "RefEle": "Electron term",
    "RefGamma": "Photon term",
    "RefTau": "Tau term",
    "RefMuons": "Muon term",
    "RefJet": "Jet term",
    "SoftClus": "Cluster-based soft term",
    "PVSoftTrk": "Track-based soft term (PV-matched)",
    "FinalTrk": "Total MET with TST",
    "FinalClus": "Total MET with CST",
}


def PhysValMET_common_cfg(flags, **kwargs):
    acc = ComponentAccumulator()

    kwargs.setdefault("DoTruth", flags.Input.isMC)

    from METUtilities.METMakerConfig import (
        METMuonSelectionToolCfg, METElectronSelectionToolCfg,
        METPhotonSelectionToolCfg,METTauSelectionToolCfg)
    kwargs.setdefault("MuonSelectionTool", acc.popToolsAndMerge(
        METMuonSelectionToolCfg(flags)))
    kwargs.setdefault("ElectronLHSelectionTool", acc.popToolsAndMerge(
        METElectronSelectionToolCfg(flags)))
    kwargs.setdefault("PhotonIsEMSelectionTool", acc.popToolsAndMerge(
        METPhotonSelectionToolCfg(flags)))
    kwargs.setdefault("TauSelectionTool", acc.popToolsAndMerge(
        METTauSelectionToolCfg(flags)))

    return acc, kwargs


def isDAODPhysVal(flags):
    from AthenaConfiguration.AutoConfigFlags import GetFileMD
    metadata = GetFileMD(flags.Input.Files)
    for class_name, name in metadata['metadata_items'].items():
        if name == 'EventStreamInfo':
            if "DAOD_PHYSVAL" in class_name :
                print ("Running on DAOD_PHYSVAL - will not add TTVA decorations.")
                return True
            break
    return False


def hasMETReference(flags):
    return "xAOD::MissingETContainer#MET_Reference_AntiKt4EMTopo" in flags.Input.TypedCollections


def PhysValMETCfg(flags, **kwargs):
    acc, kwargs = PhysValMET_common_cfg(flags, **kwargs)

    kwargs.setdefault("EnableLumi", False)
    kwargs.setdefault("DetailLevel", 10)

    from METUtilities.METMakerConfig import METMakerToolCfg
    # for EMTopo jets no NNJvt is calculated so we need to fall back to Jvt (re-calculated in MissingEtDQA::PhysValMET as "NewJvt")
    METMakerTopo = acc.popToolsAndMerge(METMakerToolCfg(flags,
                                                        jetCollection="AntiKt4EMTopoJets",
                                                        name="METMaker_AntiKt4Topo",
                                                        JetSelection="Loose",
                                                        DoPFlow=False))
    METMakerPFlow = acc.popToolsAndMerge(METMakerToolCfg(flags,
                                                         jetCollection="AntiKt4EMPFlowJets",
                                                         name="METMaker_AntiKt4PFlow",
                                                         JetSelection="Loose",
                                                         DoPFlow=True))

    kwargs.setdefault("METMakerTopo", METMakerTopo )
    kwargs.setdefault("METMakerPFlow", METMakerPFlow )

    kwargs.setdefault("InputIsDAOD", isDAODPhysVal(flags))
    kwargs.setdefault("DoMETRefPlots", hasMETReference(flags))

    tool = CompFactory.MissingEtDQA.PhysValMET(**kwargs)
    acc.setPrivateTools(tool)
    return acc


def PhysValMETMonTool(flags, jetColl, doTruth=False, stream="PhysVal"):
    """GenericMonitoringTool with all histograms of one PhysValMETGM instance.
    The part after the ; is the histogram name, kept as in the legacy PhysValMET."""
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    monTool = GenericMonitoringTool(flags, "MonTool", HistPath=f"/{stream}/MET")

    met = f"MET_Rebuilt_{jetColl}"

    # MET terms, filled in PhysValMETGM::fillTerms
    for term, label in METterms.items():
        path = f"{met}/Terms/{term}"
        title = f"{met} {label}"
        monTool.defineHistogram(f"{term}_met;{met}_{term}", type="TH1D", path=path,
                                weight="weight", opt="Sumw2,kAlwaysCreate",
                                title=f"{title}; E_{{T}}^{{miss}} [GeV]; Entries / 5 GeV", xbins=100, xmin=0., xmax=500.)
        monTool.defineHistogram(f"{term}_x;{met}_{term}_x", type="TH1D", path=path,
                                weight="weight", opt="Sumw2,kAlwaysCreate",
                                title=f"{title} x; E_{{x}}^{{miss}} [GeV]; Entries / 5 GeV", xbins=100, xmin=-250., xmax=250.)
        monTool.defineHistogram(f"{term}_y;{met}_{term}_y", type="TH1D", path=path,
                                weight="weight", opt="Sumw2,kAlwaysCreate",
                                title=f"{title} y; E_{{y}}^{{miss}} [GeV]; Entries / 5 GeV", xbins=100, xmin=-250., xmax=250.)
        monTool.defineHistogram(f"{term}_phi;{met}_{term}_phi", type="TH1D", path=path,
                                weight="weight", opt="Sumw2,kAlwaysCreate",
                                title=f"{title} phi; #Phi; Entries / 0.1", xbins=63, xmin=-3.15, xmax=3.15)
        monTool.defineHistogram(f"{term}_sum;{met}_{term}_sum", type="TH1D", path=path,
                                weight="weight", opt="Sumw2,kAlwaysCreate",
                                title=f"{title} sum; E_{{T}}^{{sum}} [GeV]; Entries / 25 GeV", xbins=100, xmin=0., xmax=2500.)

    for term, tag in (("FinalTrk", "TST"), ("FinalClus", "CST")):
        # Significance, filled in PhysValMETGM::fillSignificance
        path = f"{met}/Significance"
        title = f"MET / sqrt(sumet) for {met} {tag}"
        monTool.defineHistogram(f"{term}_significance;{met}_Significance_{term}", type="TH1D", path=path,
                                weight="weight", opt="Sumw2,kAlwaysCreate",
                                title=f"{title}; MET/#sqrt{{SET}} [#sqrt{{GeV}}]; Entries / 0.25 #sqrt{{GeV}}", xbins=100, xmin=0., xmax=25.)

        # Residuals with respect to the true MET, filled in PhysValMETGM::fillResiduals
        if doTruth:
            path = f"{met}/Residuals"
            title = f"Residual of {tag} MET in {met}"
            delta = f"#Delta(E_{{T,{tag}}}^{{miss}}, E_{{T,truth}}^{{miss}})"
            monTool.defineHistogram(f"{term}_residual_x;{met}_Resolution_{term}_x", type="TH1D", path=path,
                                    weight="weight", opt="Sumw2,kAlwaysCreate",
                                    title=f"x-{title}; {delta}_{{x}} [GeV]; Entries / 5 GeV", xbins=100, xmin=-250., xmax=250.)
            monTool.defineHistogram(f"{term}_residual_y;{met}_Resolution_{term}_y", type="TH1D", path=path,
                                    weight="weight", opt="Sumw2,kAlwaysCreate",
                                    title=f"y-{title}; {delta}_{{y}} [GeV]; Entries / 5 GeV", xbins=100, xmin=-250., xmax=250.)

    return monTool


def PhysValMETGMCfg(flags, name="PhysValMETGM", usePFlow=True, **kwargs):
    """One algorithm instance per jet collection"""
    # As in the legacy tool: nothing to do for new AODs without MET containers
    if not (hasMETReference(flags) or isDAODPhysVal(flags)):
        return ComponentAccumulator()

    acc, kwargs = PhysValMET_common_cfg(flags, **kwargs)

    jetColl = "AntiKt4EMPFlow" if usePFlow else "AntiKt4EMTopo"
    kwargs.setdefault("JetContainer", jetColl + "Jets")
    kwargs.setdefault("CoreMET", "MET_Core_"+jetColl)
    kwargs.setdefault("METAssociationMaps", "METAssoc_"+jetColl)

    from METUtilities.METMakerConfig import METMakerToolCfg
    kwargs.setdefault("METMaker", acc.popToolsAndMerge(METMakerToolCfg(flags,
                                                                       jetCollection=jetColl + "Jets",
                                                                       name="METMaker_"+jetColl,
                                                                       JetSelection="Loose",
                                                                       DoPFlow=usePFlow)))

    kwargs.setdefault("MonTool", PhysValMETMonTool(flags, jetColl, doTruth=kwargs["DoTruth"]))

    acc.addEventAlgo(CompFactory.MissingEtDQA.PhysValMETGM(name+"_"+jetColl, **kwargs))
    return acc
