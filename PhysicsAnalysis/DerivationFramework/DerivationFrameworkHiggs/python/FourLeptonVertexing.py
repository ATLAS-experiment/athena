# Copyright (C) 2002-2022 CERN for the benefit of the ATLAS collaboration


from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def FourLeptonVertexerCfg(flags, name="FourLeptonVertexAlg", **kwargs):
    result = ComponentAccumulator()
    # Setup muon selection tool
    from MuonSelectorTools.MuonSelectorToolsConfig import MuonLoosenedNonCalibratedSelectionToolCfg
    kwargs.setdefault("MuonSelectionTool", result.popToolsAndMerge(MuonLoosenedNonCalibratedSelectionToolCfg(flags,
                                                                                                             MaxEta=2.7,
                                                                                                             MuQuality=2,  # Select the loose working point
                                                                                                             )))

    if "ElectronSelectionTool" not in kwargs:
        # Use one OR expression. Separate selectionFlags entries would require both IDs.
        electronIDs = ("DFCommonElectronsLHVeryLoose", "DFCommonElectronsDNNVeryLooseNoCF97")
        kwargs["ElectronSelectionTool"] = CompFactory.CP.AsgFlagSelectionTool(
            "ElectronSelTool", selectionFlags=[" || ".join(electronIDs)])

        # The flag tool reads auxiliary data directly. Declare the EGammaCommon
        # dependencies on this algorithm so the scheduler waits for both flags.
        electrons = kwargs.get("ElectronContainer", "Electrons")
        kwargs["ExtraInputs"] = list(kwargs.get("ExtraInputs", [])) + [
            ("xAOD::EgammaContainer", f"{electrons}.{flag}") for flag in electronIDs
        ]

    from TrkConfig.TrkVKalVrtFitterConfig import TrkVKalVrtFitterCfg
    kwargs.setdefault("VertexFitter", result.popToolsAndMerge(TrkVKalVrtFitterCfg(flags,
                                                                                  FirstMeasuredPoint=False)))
    kwargs.setdefault("MinMuonPt", 4000)
    kwargs.setdefault("MinElecPt", 6000)
    result.addEventAlgo(CompFactory.DerivationFramework.FourLeptonVertexingAlgorithm(name, **kwargs))
    return result


if __name__ == "__main__":
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    from AthenaConfiguration.Enums import ProductionStep

    flags = initConfigFlags()
    flags.Common.ProductionStep = ProductionStep.Derivation
    flags.fillFromArgs()
    flags.lock()
    flags.dump()

    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    cfg = MainServicesCfg(flags)
    msgService = cfg.getService('MessageSvc')
    msgService.Format = "S:%s E:%e % F%128W%S%7W%R%T  %0W%M"

    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    cfg.merge(PoolReadCfg(flags))
    # Mirror the derivation order for standalone AOD input. PHYS already
    # schedules these steps and provides both electron ID decorations.
    if "StreamAOD" in flags.Input.ProcessingTags:
        from RecJobTransforms.AODFixConfig import AODFixCfg
        from DerivationFrameworkEGamma.EGammaCommonConfig import EGammaCommonCfg
        cfg.merge(AODFixCfg(flags))
        cfg.merge(EGammaCommonCfg(flags))
    cfg.merge(FourLeptonVertexerCfg(flags))

    sc = cfg.run(flags.Exec.MaxEvents)
    if not sc.isSuccess():
        exit(1)
