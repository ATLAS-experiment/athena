# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#####
# CI Reference Files Map
#####

# The top-level directory for the files is /eos/atlas/atlascerngroupdisk/data-art/grid-input/WorkflowReferences/
# Then the subfolders follow the format branch/test/version, i.e. for s3760 in master the reference files are under
# /eos/atlas/atlascerngroupdisk/data-art/grid-input/WorkflowReferences/main/s3760/v1 for v1 version

# Format is "test" : "version"
references_map = {
    # Simulation
    "s3761": "v37",
    "s4005": "v22",
    "s4006": "v32",
    "s4007": "v31",
    "s4008": "v2",
    "s4454": "v17",
    "a913": "v26",
    # Digi
    "d1920": "v24",
    # Overlay
    "d1726": "v19",
    "d1759": "v27",
    "d1912": "v9",
    "d2029": "v13",
    "d2030": "v29",
    # Reco
    "q442": "v135",
    "q449": "v195",
    "q452": "v102",
    "q454": "v120",
    "q447": "v70",
    # Derivations
    "data_PHYS_Run2": "v110",
    "data_PHYSLITE_Run2": "v70",
    "data_PHYS_Run3": "v128",
    "data_PHYSLITE_Run3": "v90",
    "mc_PHYS_Run2": "v151",
    "mc_PHYSLITE_Run2": "v78",
    "mc_PHYS_Run3": "v163",
    "mc_PHYSLITE_Run3": "v95",
    "af3_PHYS_Run2": "v103",
    "af3_PHYSLITE_Run2": "v58",
    "af3_PHYS_Run3": "v145",
    "af3_PHYSLITE_Run3": "v100",
}
