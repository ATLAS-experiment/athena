/*
 *   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef GLOBALSIM_TOWER_H
#define GLOBALSIM_TOWER_H

#include "BitSpec.h"

namespace GlobalSim {

    namespace v1 {
        class Tower : public BitSpec<Tower, 64> {


        public:
            // syntax is:
            // BitField<Lo,Hi, AuxType [, ValueType=AuxType]> name{"name","auxvar", "description" [, encoder, decoder]}
            // auxvar can optionally include bitpacking-specifiers, in form of either auxvar[i] or auxvar[a:b]
            // this will map the bitfield into subbits of the auxvar. AuxType will need to be an integral type,
            // e.g. you cannot use bitpacking-specifiers on AuxType=float fields

            static inline const BitField<0, 12, float> ptt{{.name="ptt", .auxvar="et", .description="Transverse energy", .scale=0.1/*GeV*/, .centre=0}};
            static inline const SignedBitField<13, 22, float> eta{{.name="eta", .description="Eta coordinate",.scale=0.1}};
            static inline const UnclampedBitField<23, 31, float> phi{{.name="phi", .description="Phi coordinate",.scale=M_PI/32}};

            static inline const BitField<32, 32, uint8_t, bool> flag_et_overflow{"flag_et_overflow", "flags[0]","flag description placeholder"};
            static inline const BitField<33, 33, uint8_t, bool> flag_error{"flag_error", "flags[1]","flag description placeholder"};
            static inline const BitField<34, 34, uint8_t, bool> flag_next_tob_same_et{"flag_next_tob_same_et","flags[2]","flag description placeholder"};
            static inline const BitField<35, 35, uint8_t, bool> flag_truncate{"flag_truncate", "flags[3]","flag description placeholder"};

        DECLARE_FIELDS(ptt, eta, phi, flag_et_overflow, flag_error, flag_next_tob_same_et, flag_truncate);

        };
    }

    // The tower encoding the current firmware algorithms (JET1, Jet_Tag, MET) use: 0.25 GeV E_T LSB,
    // and an UNSIGNED eta index I = INT((eta + 4.9) / 0.1), eta = 0.1 * (I - 48.5), so 98 towers of
    // |eta| < 4.9 sit in indices 0..97. Phi as v1: pi/32 bins counted from phi = 0.
    // eta/phi only use 7/6 of their 10/9 field bits; the top 3 bits are zero padding.
    // Same values as v4. GepTower v3 on TeamGate declares no encodings; kept for existing users.
    namespace v3 {
        class Tower : public BitSpec<Tower, 64> {

        public:
            static inline const BitField<0, 12, float> ptt{{.name="ptt", .auxvar="et", .description="Transverse energy", .scale=0.25/*GeV*/, .centre=0}};
            static inline const BitField<13, 22, float> eta{{.name="eta", .description="Eta coordinate", .scale=0.1, .offset=-4.9}};
            static inline const UnclampedBitField<23, 31, float> phi{{.name="phi", .description="Phi coordinate", .scale=M_PI/32}};

            static inline const BitField<32, 32, uint8_t, bool> flag_et_overflow{"flag_et_overflow", "flags[0]","flag description placeholder"};
            static inline const BitField<33, 33, uint8_t, bool> flag_error{"flag_error", "flags[1]","flag description placeholder"};
            static inline const BitField<34, 34, uint8_t, bool> flag_next_tob_same_et{"flag_next_tob_same_et","flags[2]","flag description placeholder"};
            static inline const BitField<35, 35, uint8_t, bool> flag_truncate{"flag_truncate", "flags[3]","flag description placeholder"};

        DECLARE_FIELDS(ptt, eta, phi, flag_et_overflow, flag_error, flag_next_tob_same_et, flag_truncate);

        };
    }

    // GepTower v4 on TeamGate: the v3 layout and numbers, with the encodings declared on the website.
    // Used by JET1, Jet_Tag and MET.
    namespace v4 {
        class Tower : public BitSpec<Tower, 64> {

        public:
            static inline const BitField<0, 12, float> ptt{{.name="ptt", .auxvar="et", .description="Transverse energy", .scale=0.25/*GeV*/, .centre=0}};
            static inline const BitField<13, 22, float> eta{{.name="eta", .description="Eta coordinate", .scale=0.1, .offset=-4.9}};
            static inline const UnclampedBitField<23, 31, float> phi{{.name="phi", .description="Phi coordinate", .scale=M_PI/32}};

            static inline const BitField<32, 32, uint8_t, bool> flag_et_overflow{"flag_et_overflow", "flags[0]","Flag[0]: ET overflow"};
            static inline const BitField<33, 33, uint8_t, bool> flag_error{"flag_error", "flags[1]","Flag[1]: generic error bit"};
            static inline const BitField<34, 34, uint8_t, bool> flag_next_tob_same_et{"flag_next_tob_same_et","flags[2]","Flag[2]: next TOB has same ET"};
            static inline const BitField<35, 35, uint8_t, bool> flag_truncate{"flag_truncate", "flags[3]","Flag[3]: truncate"};

        DECLARE_FIELDS(ptt, eta, phi, flag_et_overflow, flag_error, flag_next_tob_same_et, flag_truncate);

        };
    }

    typedef v1::Tower Tower;
    // Colon-free names for v3 and v4: plugin_miniSim splits "<type>:<SGkey>:<filepath>" on every ':', so 
    // found when running l1global-minisim without the typedef it cannot parse v3::Tower
    typedef v3::Tower TowerV3;
    typedef v4::Tower TowerV4;

}

#endif