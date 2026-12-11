# Copyright (C) 2002-2023 CERN for the benefit of the ATLAS collaboration

# configuration flags for the LLP derivations

from AthenaConfiguration.AthConfigFlags import AthConfigFlags


def createLLPDFConfigFlags():
    llpdcf = AthConfigFlags()
    llpdcf.addFlag("Derivation.LLP.saveFullTruth", False)
    llpdcf.addFlag("Derivation.LLP.doTrackSystematics", False)
    llpdcf.addFlag("Derivation.LLP.doMuSAValidation", False)
    # Quirk track finding. The mass is a fit parameter; QuirkMassGeV is the
    # value it starts from.
    llpdcf.addFlag("Derivation.LLP.doQuirkTracks", False)
    llpdcf.addFlag("Derivation.LLP.QuirkMassGeV", 150.0)
    # Constant axial field over the tracking volume.
    llpdcf.addFlag("Derivation.LLP.QuirkSolenoidTesla", 2.0)
    return llpdcf

