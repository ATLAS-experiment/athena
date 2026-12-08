/*
 *   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef GLOBALSIM_TILECELL_H
#define GLOBALSIM_TILECELL_H

#include "GlobalSimulation/BitSpec.h"

#include <cmath>

namespace GlobalSim {

    // Placeholder for the Tile cells from the TilePPr/TDAQi, until the format is defined.
    // The et encoding (50 MeV per count) is an assumption. eta/phi use the LArStripCell binning.
    namespace v0 {
        class TileCell : public BitSpec<TileCell, 32> {
        public:
            static inline const BitField<0, 9, float> et{{.name="et", .auxvar="et", .description="Transverse energy in MeV", .scale=50, .centre=0}};
            static inline const SignedBitField<10, 19, float> eta{{.name="eta", .auxvar="eta", .description="Eta coordinate", .scale=0.0125}};
            static inline const UnclampedBitField<20, 28, float> phi{{.name="phi", .auxvar="phi", .description="Phi coordinate", .scale=M_PI / 256}};

            DECLARE_FIELDS(et, eta, phi);
        };
    }

    typedef v0::TileCell TileCell;

}

#endif
