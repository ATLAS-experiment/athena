/*
 Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUONCABLINGDATA_TGCCABLINGMAP_H
#define MUONCABLINGDATA_TGCCABLINGMAP_H

/** @file TgcCablingMap.h
 *  @brief Conditions map providing bidirectional Run-4 TGC channel translation.
 */

#include <cstdint>
#include <map>
#include <iosfwd>
#include <string>

#include "MuonCablingDataR4/TgcCablingData.h"
#include "Identifier/Identifier.h"

class MsgStream;
class TgcIdHelper;

namespace Muon{
class IMuonIdHelperSvc;
}

namespace MuonR4{
/** @brief Run-4 TGC conditions map between offline channels and readout IDs.
 *
 * JSON entries are expanded into individual channels and indexed in both
 * directions. Multimaps retain multiple associations for an identifier; the
 * lookup methods return the first matching association. Identifier validity is
 * checked against the TGC dictionary supplied by the ID-helper service.
 */
class TgcCablingMap {
public:
    /// One JSON entry describing a range of channels within an ASD.
    struct JsonEntry : public TgcCablingData {
        std::string stationNameString{};  ///< Station name used in the JSON.
        int16_t ASDstartChannel{0};       ///< ASD start channel from the JSON.
        int16_t channelRangeStart{0};     ///< First ASD channel, inclusive and one-based.
        int16_t channelRangeEnd{0};       ///< Last ASD channel, inclusive.
        int16_t offlineChannelStart{0};   ///< Offline channel corresponding to channelRangeStart.
        bool reversed{false};            ///< Whether ASD channels run in reverse bitmap order.
        bool hasSecondCellAddress{false}; ///< Whether the entry supplies a second cell address.
    };

    /// Readout identifier and source-range metadata for an offline channel.
    struct OfflineToReadoutAssociation {
        TgcCablingReadoutID readoutID{};

        int16_t ASDstartChannel{0};
        int16_t channelRangeStart{0};
        int16_t channelRangeEnd{0};
        bool reversed{false};
    };

    /// Offline identifier and source-range metadata for a readout channel.
    struct ReadoutToOfflineAssociation {
        TgcCablingOfflineID offlineID{};

        int16_t ASDstartChannel{0};
        int16_t channelRangeStart{0};
        int16_t channelRangeEnd{0};
        bool reversed{false};
    };

    using OfflToReadoutMap =
        std::multimap<TgcCablingOfflineID, OfflineToReadoutAssociation>;

    using ReadoutToOfflMap =
        std::multimap<TgcCablingReadoutID, ReadoutToOfflineAssociation>;

    /// The ID-helper service must remain available throughout the map's lifetime.
    explicit TgcCablingMap(const Muon::IMuonIdHelperSvc* idHelperSvc);
    ~TgcCablingMap();

    /// Fill the offline fields from the readout fields; return false if no match exists.
    bool getOfflineId(TgcCablingData& cablingData, MsgStream& log) const;
    /// Fill the readout fields from the offline fields; return false if no match exists.
    bool getReadoutId(TgcCablingData& cablingData, MsgStream& log) const;

    /// Build an Identifier from the offline fields, optionally checking dictionary validity.
    bool convert(const TgcCablingData& cablingData,
             Identifier& id,
             bool checkValid = true) const;

    /// Unpack a TGC Identifier into the offline fields, preserving the readout fields.
    bool convert(const Identifier& id,
                 TgcCablingData& cablingData) const;

    /// Expand a JSON range into channel associations; return false for invalid entries.
    bool insertChannels(const JsonEntry& entry, MsgStream& log);

    /// Check that both directions contain entries and log their sizes.
    bool finalize(MsgStream& log);

private:
    const TgcIdHelper& m_tgcIdHelper;

    OfflToReadoutMap m_offToReadout{};
    ReadoutToOfflMap m_readoutToOff{};
};

std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingMap::JsonEntry& obj);

}  // namespace MuonR4
#include "AthenaKernel/CLASS_DEF.h"
#include "AthenaKernel/CondCont.h"
CLASS_DEF(MuonR4::TgcCablingMap, 200454606, 1);
CONDCONT_DEF(MuonR4::TgcCablingMap, 176178564);
#endif
