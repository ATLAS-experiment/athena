# Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def MuonTrackingGeometryTestCfg(flags, name = "TrackingGeometryTest", **kwargs):
  
    result = ComponentAccumulator()

    from xAODTruthCnv.xAODTruthCnvConfig import GEN_AOD2xAODCfg
    result.merge(GEN_AOD2xAODCfg(flags))

    from MuonTruthAlgsR4.MuonTruthAlgsConfig import MuonTruthAlgsCfg
    result.merge(MuonTruthAlgsCfg(flags, useSDO = False))

    result.getEventAlgo("MuonTruthSegmentMaker").useOnlyMuonHits = False
    result.getEventAlgo("TruthMuonMakerAlg").pdgIds=[13,998,999]

    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))
    # result.getService("")

    from MuonTrackFindingAlgs.TrackFindingConfig import MSExtrapolatorCfg
    kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
    the_alg = CompFactory.MuonValR4.TrackingGeometryTest(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)

    return result

if __name__ == "__main__":

    from MuonGeoModelTestR4.testGeoModel import setupGeoR4TestCfg, SetupArgParser, MuonPhaseIITestDefaults
    from MuonConfig.MuonConfigUtils import executeTest, setupHistSvcCfg
    parser = SetupArgParser()
    parser.set_defaults(outRootFile="MuonNavigationTestR4_Gen3Geometry.root")
    parser.set_defaults(inputFile=MuonPhaseIITestDefaults.HITS_PG_R4)  
    parser.set_defaults(nEvents=10)
    parser.set_defaults(defaultGeoFile="RUN4")
    parser.add_argument("--objout", action="store_true", help="Obj output of the tracking geometry")
    parser.add_argument("--useFrustrum", action="store_true", help="Toggle on whether to use the frustrum navigation")
    parser.add_argument("--noGridNavigation", action="store_true", help="Switch off the multilayer grid navigation")
    parser.add_argument("--startFromFirstHit", action="store_true", help="Let the propagation start from the first recorded muon hit instead of the perigee")
    parser.add_argument("--noMaterial", action="store_true", help="Switch off the material surfaces")
    args = parser.parse_args()

    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    flags = initConfigFlags()


    flags.PerfMon.doFullMonMT = True
    flags.Acts.TrackingGeometry.ObjDebugOutput = args.objout
    flags.Acts.TrackingGeometry.FrustumNav= args.useFrustrum
    flags.Acts.TrackingGeometry.MuonActiveMaterial = not args.noMaterial
    flags.Acts.TrackingGeometry.MuonPassiveMaterial = not args.noMaterial    
    flags, cfg = setupGeoR4TestCfg(args,flags)
    cfg.merge(setupHistSvcCfg(flags, outFile=args.outRootFile, outStream="MuonNavigationTestGen3R4"))
    from MagFieldServices.MagFieldServicesConfig import AtlasFieldCacheCondAlgCfg
    cfg.merge(AtlasFieldCacheCondAlgCfg(flags))

    cfg.merge(MuonTrackingGeometryTestCfg(flags, StartFromFirstHit=args.startFromFirstHit))

    cfg.getService("ActsTrackingGeometrySvc").BlueprintNodeBuilders["MuonBlueprintNodeBuilder"].UseGridNavigation = not args.noGridNavigation
    print(f"Run tracking geomtry test with Frustrum: {'yay' if args.useFrustrum else 'nay'} and grid navigation {'nay' if args.noGridNavigation else 'yay'}")
    executeTest(cfg)