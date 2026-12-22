# Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration

# Common derivation config flags

from AthenaConfiguration.AthConfigFlags import AthConfigFlags

def createDerivationConfigFlags():
    dfflags = AthConfigFlags()
    dfflags.addFlag("Derivation.skimmingExpression", "", help="Expression for command-line skimming, SKIM format only")
    dfflags.addFlag("Derivation.dynamicConsumers", [], help="List of containers for command-line skimming, SKIM format only")
    def _truthLightDSIDs(prevFlags):
        from DerivationFrameworkMCTruth.TruthLightDSIDList import DSIDList
        return list(DSIDList)
    dfflags.addFlag("Derivation.truthLightDSIDs", _truthLightDSIDs, help="DSIDs for which the TruthLight collection of hard-process outgoing light partons is filled")
    return dfflags
