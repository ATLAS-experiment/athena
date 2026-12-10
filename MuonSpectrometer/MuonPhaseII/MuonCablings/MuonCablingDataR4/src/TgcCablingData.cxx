/*
 Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MuonCablingDataR4/TgcCablingData.h"

#include <format>
#include <ostream>

namespace MuonR4 {

std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingOfflineID& obj) {
    ostr << std::format("stationName: {:2d} ", obj[OfflineField::StationName])
         << std::format("stationEta: {:2d} ", obj[OfflineField::StationEta])
         << std::format("stationPhi: {:2d} ", obj[OfflineField::StationPhi])
         << std::format("gasGap: {:1d} ", obj[OfflineField::GasGap])
         << std::format("isStrip: {:1d} ", obj[OfflineField::IsStrip])
         << std::format("channel: {:2d} ", obj[OfflineField::Channel]);

    return ostr;
}

std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingReadoutID& obj) {
    ostr << std::format("SLID: {:3d} ", obj[ReadoutField::SLID])
         << std::format("cellAddress1: {:3d} ", obj[ReadoutField::CellAddress1])
         << std::format("cellAddress2: {:3d} ", obj[ReadoutField::CellAddress2])
         << std::format("hitBitmap1: {:6d} ", obj[ReadoutField::HitBitmap1])
         << std::format("hitBitmap2: {:6d} ", obj[ReadoutField::HitBitmap2]);

    return ostr;
}

std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingData& obj) {
    ostr << static_cast<const TgcCablingOfflineID&>(obj);
    ostr << " --- ";
    ostr << static_cast<const TgcCablingReadoutID&>(obj);

    return ostr;
}

}  // namespace MuonR4
