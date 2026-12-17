# Copyright (C) 2026 CERN for the benefit of the ATLAS collaboration

"""Check conditions configuration for geometry-only Run 3 and Run 4 sessions."""

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.DetectorConfigFlags import setupDetectorFlags
from AthenaConfiguration.TestDefaults import defaultGeometryTags, defaultConditionsTags
from Campaigns.Utils import Campaign
from VP1Algs.VP1AlgConfig import configureGeometry

for run4 in (False, True):
    flags = initConfigFlags()
    flags.Input.Files = []
    flags.Input.isMC = True
    flags.Input.MCCampaign = Campaign.Unknown
    flags.Input.RunNumbers = [601229 if run4 else 330000]
    flags.Input.TimeStamps = [1]
    flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4 if run4 else defaultGeometryTags.RUN3
    flags.IOVDb.GlobalTag = defaultConditionsTags.RUN4_MC if run4 else 'OFLCOND-MC23-SDR-RUN3-02'
    setupDetectorFlags(flags, None, use_metadata=False, toggle_geometry=True, keep_beampipe=True)
    flags.lock()
    cfg = ComponentAccumulator()
    configureGeometry(flags, cfg)
    assert cfg.getCondAlgo('AtlasTrackingGeometryCondAlg').TrackingGeometryWriteKey == 'AtlasTrackingGeometry'
    assert not any(s.name == 'AtlasTrackingGeometrySvc' for s in cfg._services)
    cfg.wasMerged()
    print('PASS: Run', 4 if run4 else 3, 'tracking geometry configured as conditions data')
