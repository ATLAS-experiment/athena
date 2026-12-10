/*
 Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MuonCablingDataR4/TgcCablingMap.h"
#include "MuonCablingDataR4/TgcCablingData.h"

#include "GaudiKernel/MsgStream.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonIdHelpers/TgcIdHelper.h"

#include <format>

namespace MuonR4 {

TgcCablingMap::TgcCablingMap(const Muon::IMuonIdHelperSvc* idHelperSvc) :
    m_tgcIdHelper{idHelperSvc->tgcIdHelper()} {}

TgcCablingMap::~TgcCablingMap() = default;

std::ostream& operator<<(
    std::ostream& ostr,
    const TgcCablingMap::JsonEntry& obj) {

    ostr << std::format("stationName: {} ", obj.stationNameString)
         << std::format("stationNameIndex: {} ", obj[OfflineField::StationName])
         << std::format("eta: {:2d} ", obj[OfflineField::StationEta])
         << std::format("phi: {:2d} ", obj[OfflineField::StationPhi])
         << std::format("gasGap: {:1d} ", obj[OfflineField::GasGap])
         << std::format("isStrip: {:1d} ", obj[OfflineField::IsStrip])
         << std::format("ASDstartChannel: {:2d} ", obj.ASDstartChannel)
         << std::format("range: [{:2d}, {:2d}] ", obj.channelRangeStart, obj.channelRangeEnd)
         << std::format("reversed: {:1d} ", obj.reversed)
         << std::format("SLID: {:2d} ", obj[ReadoutField::SLID])
         << std::format("cell1: {:4d} ", obj[ReadoutField::CellAddress1])
         << std::format("cell2: {:4d} ", obj[ReadoutField::CellAddress2])
         << std::format("hasCell2: {:1d}", obj.hasSecondCellAddress);
    return ostr;
}
bool TgcCablingMap::convert(const TgcCablingData& translator,
                            Identifier& id,
                            bool checkValid) const {
    bool valid{!checkValid};

    id = checkValid
       ? m_tgcIdHelper.channelID(translator[OfflineField::StationName],
                                 translator[OfflineField::StationEta],
                                 translator[OfflineField::StationPhi],
                                 translator[OfflineField::GasGap],
                                 translator[OfflineField::IsStrip],
                                 translator[OfflineField::Channel],
                                 valid)
       : m_tgcIdHelper.channelID(translator[OfflineField::StationName],
                                 translator[OfflineField::StationEta],
                                 translator[OfflineField::StationPhi],
                                 translator[OfflineField::GasGap],
                                 translator[OfflineField::IsStrip],
                                 translator[OfflineField::Channel]);

    return valid;
}

bool TgcCablingMap::convert(const Identifier& channelId,
                            TgcCablingData& translator) const {
    if (!m_tgcIdHelper.is_tgc(channelId)) {
        return false;
    }

    translator[OfflineField::StationName] =
        m_tgcIdHelper.stationName(channelId);
    translator[OfflineField::StationEta] =
        m_tgcIdHelper.stationEta(channelId);
    translator[OfflineField::StationPhi] =
        m_tgcIdHelper.stationPhi(channelId);
    translator[OfflineField::GasGap] =
        m_tgcIdHelper.gasGap(channelId);
    translator[OfflineField::IsStrip] =
        m_tgcIdHelper.isStrip(channelId);
    translator[OfflineField::Channel] =
        m_tgcIdHelper.channel(channelId);

    return true;
}

bool TgcCablingMap::getReadoutId(TgcCablingData& translatorCache,
                                 MsgStream& log) const {
    const TgcCablingOfflineID& offId{translatorCache};

    const auto range = m_offToReadout.equal_range(offId);

    if (range.first == range.second) {
        log << MSG::DEBUG
            << "TgcCablingMap::" << __func__
            << ": unknown offline identifier " << offId
            << endmsg;
        return false;
    }

    const OfflineToReadoutAssociation& assoc = range.first->second;
    static_cast<TgcCablingReadoutID&>(translatorCache) = assoc.readoutID;

    return true;
}

bool TgcCablingMap::getOfflineId(TgcCablingData& translatorCache,
                                 MsgStream& log) const {
    const TgcCablingReadoutID& readoutId{translatorCache};

    const auto range = m_readoutToOff.equal_range(readoutId);

    if (range.first == range.second) {
        log << MSG::DEBUG
            << "TgcCablingMap::" << __func__
            << ": unknown readout identifier " << readoutId
            << endmsg;
        return false;
    }

    const ReadoutToOfflineAssociation& assoc = range.first->second;
    static_cast<TgcCablingOfflineID&>(translatorCache) = assoc.offlineID;

    return true;
}

bool TgcCablingMap::insertChannels(const JsonEntry& entry, MsgStream& log) {
    if (entry.channelRangeStart < TgcFirstASDChannel ||
        entry.channelRangeEnd > TgcChannelsPerASD ||
        entry.channelRangeStart > entry.channelRangeEnd) {
        log << MSG::ERROR << "Invalid channelRangeInASD in " << entry << endmsg;
        return false;
    }

    if (entry[ReadoutField::CellAddress1] < 0) {
        log << MSG::ERROR << "Invalid cellAddress1 in " << entry << endmsg;
        return false;
    }

    if (entry.hasSecondCellAddress && entry[ReadoutField::CellAddress2] < 0) {
        log << MSG::ERROR << "Invalid cellAddress2 in " << entry << endmsg;
        return false;
    }

    for (int asdChannel = entry.channelRangeStart;
         asdChannel <= entry.channelRangeEnd;
         ++asdChannel) {
        const int offset = asdChannel - entry.channelRangeStart;
        const int offlineChannel = entry.offlineChannelStart + offset;
        const int bitPosition = entry.reversed ? TgcChannelsPerASD - asdChannel
                                               : asdChannel - TgcFirstASDChannel;

        if (bitPosition < 0 || bitPosition >= TgcChannelsPerASD) {
            log << MSG::ERROR << "bitPosition out of " << TgcChannelsPerASD << "-bit range: "
                << bitPosition << " in " << entry << endmsg;
            return false;
        }

        const auto hitBitmap =
            static_cast<int16_t>(static_cast<uint16_t>(1u << bitPosition));

        TgcCablingData cablingData{
            static_cast<const TgcCablingData&>(entry)};

        cablingData[OfflineField::Channel] = static_cast<int8_t>(offlineChannel);
        cablingData[ReadoutField::HitBitmap1] = hitBitmap;
        cablingData[ReadoutField::CellAddress2] = entry.hasSecondCellAddress
                                     ? entry[ReadoutField::CellAddress2]
                                     : static_cast<int16_t>(-1);
        cablingData[ReadoutField::HitBitmap2] = entry.hasSecondCellAddress
                                   ? hitBitmap
                                   : static_cast<int16_t>(0);

        Identifier channelId{};

        if (!convert(cablingData, channelId, true)) {
            log << MSG::ERROR << "Invalid TGC identifier from " << entry
                << ", offlineChannel: " << offlineChannel << endmsg;
            return false;
        }
        if (!convert(channelId, cablingData)) {
            log << MSG::ERROR << "Failed to convert TGC identifier from "
                << entry << ", offlineChannel: " << offlineChannel << endmsg;
            return false;
        }

        const auto& offCh =
            static_cast<const TgcCablingOfflineID&>(cablingData);
        const auto& readoutCh =
            static_cast<const TgcCablingReadoutID&>(cablingData);

        OfflineToReadoutAssociation offToRead{};
        offToRead.readoutID = readoutCh;
        offToRead.ASDstartChannel = entry.ASDstartChannel;
        offToRead.channelRangeStart = entry.channelRangeStart;
        offToRead.channelRangeEnd = entry.channelRangeEnd;
        offToRead.reversed = entry.reversed;

        m_offToReadout.emplace(offCh, offToRead);

        ReadoutToOfflineAssociation readToOff{};
        readToOff.offlineID = offCh;
        readToOff.ASDstartChannel = entry.ASDstartChannel;
        readToOff.channelRangeStart = entry.channelRangeStart;
        readToOff.channelRangeEnd = entry.channelRangeEnd;
        readToOff.reversed = entry.reversed;

        m_readoutToOff.emplace(readoutCh, readToOff);
    }

    return true;
}

bool TgcCablingMap::finalize(MsgStream& log) {
    if (m_offToReadout.empty()) {
        log << MSG::ERROR
            << "TgcCablingMap::finalize() -- No offline-to-readout data has been loaded"
            << endmsg;
        return false;
    }

    if (m_readoutToOff.empty()) {
        log << MSG::ERROR
            << "TgcCablingMap::finalize() -- No readout-to-offline data has been loaded"
            << endmsg;
        return false;
    }

    log << MSG::INFO
        << "TgcCablingMap loaded "
        << m_offToReadout.size()
        << " offline-to-readout entries and "
        << m_readoutToOff.size()
        << " readout-to-offline entries"
        << endmsg;

    return true;
}

}  // namespace MuonR4
