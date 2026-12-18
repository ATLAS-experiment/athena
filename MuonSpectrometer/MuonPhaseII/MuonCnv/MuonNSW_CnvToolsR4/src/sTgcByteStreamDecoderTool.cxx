/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "sTgcByteStreamDecoderTool.h"

#include "RdoContainerHelpers.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>

#include "ByteStreamData/RawEvent.h"
#include "MuonNSWCommonDecode/NSWCommonDecoder.h"
#include "MuonNSWCommonDecode/NSWElink.h"
#include "MuonNSWCommonDecode/NSWResourceId.h"
#include "MuonNSWCommonDecode/VMMChannel.h"
#include "MuonReadoutGeometryR4/MuonDetectorManager.h"
#include "MuonReadoutGeometryR4/sTgcReadoutElement.h"
#include "StoreGate/ReadCondHandle.h"
#include "StoreGate/WriteHandle.h"
#include "eformat/Issue.h"
#include "eformat/SourceIdentifier.h"
#include "xAODMuonRawData/MuonRawDataHelpers.h"
#include "xAODMuonRawData/MuonRobHeaderAuxContainer.h"
#include "xAODMuonRawData/sTgcRDOAuxContainer.h"

namespace {
    /// The number of sectors per side, each with one ROB
    constexpr std::uint16_t nSectors{16};

    /// An elink of a ROB: one gas gap of a detector element (a multilayer of a quadruplet)
    struct ElinkEntry {
        IdentifierHash detElHash{};
        Identifier moduleId{};
        int multiLayer{0};
        int gasGap{0};
        const Muon::nsw::NSWElink* elink{nullptr};
        std::size_t iRob{0};
    };
}  // namespace

namespace MuonR4 {
    StatusCode sTgcByteStreamDecoderTool::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_robDataProvider.retrieve());
        ATH_CHECK(m_rdoKey.initialize());
        ATH_CHECK(m_robHeaderKey.initialize());
        ATH_CHECK(m_cablingKey.initialize(!m_cablingKey.empty()));
        ATH_CHECK(m_dcsKey.initialize(!m_dcsKey.empty()));
        if (!m_dcsKey.empty()) ATH_CHECK(detStore()->retrieve(m_detMgr));

        // The combined/single ROB of each sector, as in Muon::STGC_RawDataProviderTool; the
        // ROBs of the split readout configuration are not requested
        for (const auto detId : {eformat::MUON_STGC_ENDCAP_A_SIDE, eformat::MUON_STGC_ENDCAP_C_SIDE}) {
            for (std::uint16_t sector = 0; sector < nSectors; ++sector) {
                m_allRobIds.push_back(eformat::helper::SourceIdentifier(detId, sector).simple_code());
            }
        }
        return StatusCode::SUCCESS;
    }

    std::optional<bool> sTgcByteStreamDecoderTool::isOuterQ1(const Identifier& channelId) const {
        if (std::abs(m_idHelperSvc->stgcIdHelper().stationEta(channelId)) != 1) return false;
        const MuonGMR4::sTgcReadoutElement* readoutEle = m_detMgr->getsTgcReadoutElement(channelId);
        if (!readoutEle) return std::nullopt;
        const IdentifierHash measHash = readoutEle->measurementHash(channelId);
        return !readoutEle->isEtaZero(measHash, readoutEle->localChannelPosition(measHash));
    }

    StatusCode sTgcByteStreamDecoderTool::convert(const EventContext& ctx) const {
        return decode(ctx, m_allRobIds, {});
    }

    StatusCode sTgcByteStreamDecoderTool::convert(const std::vector<std::uint32_t>& robIds,
                                                const EventContext& ctx) const {
        return decode(ctx, robIds, {});
    }

    StatusCode sTgcByteStreamDecoderTool::convert(const std::vector<IdentifierHash>& moduleHashes,
                                                const EventContext& ctx) const {
        // an empty list of hashes means that nothing is seeded, and not that all the modules are decoded: the
        // containers are written empty, as for an empty list of ROB ids
        if (moduleHashes.empty()) return decode(ctx, {}, {});
        return decode(ctx, m_allRobIds, moduleHashes);
    }

    StatusCode sTgcByteStreamDecoderTool::decode(const EventContext& ctx, const std::vector<std::uint32_t>& robIds,
                                               const std::vector<IdentifierHash>& moduleHashes) const {
        const Nsw_CablingMap* cablingMap{nullptr};
        if (!m_cablingKey.empty()) {
            SG::ReadCondHandle<Nsw_CablingMap> readCondHandle{m_cablingKey, ctx};
            if (!readCondHandle.isValid()) {
                ATH_MSG_ERROR("Cannot find the sTGC cabling map!");
                return StatusCode::FAILURE;
            }
            cablingMap = readCondHandle.cptr();
        }
        const NswDcsDbData* dcsData{nullptr};
        if (!m_dcsKey.empty()) {
            SG::ReadCondHandle<NswDcsDbData> readCondHandle{m_dcsKey, ctx};
            if (!readCondHandle.isValid()) {
                ATH_MSG_ERROR("Cannot find the NSW DcsCondDataObj " << m_dcsKey.fullKey());
                return StatusCode::FAILURE;
            }
            dcsData = readCondHandle.cptr();
        }

        IROBDataProviderSvc::VROBFRAG robFragments{};
        if (!m_skipDecoding && !robIds.empty()) m_robDataProvider->getROBData(ctx, robIds, robFragments);

        // The ROB headers, one per ROB of the event
        auto robHeaders = std::make_unique<xAOD::MuonRobHeaderContainer>();
        auto robHeaderAux = std::make_unique<xAOD::MuonRobHeaderAuxContainer>();
        robHeaders->setStore(robHeaderAux.get());

        // Decode all the ROBs and fill their headers
        std::vector<std::unique_ptr<Muon::nsw::NSWCommonDecoder>> decoders{};
        std::vector<xAOD::MuonRobHeader*> decoderHeaders{};
        for (const OFFLINE_FRAGMENTS_NAMESPACE::ROBFragment* fragment : robFragments) {
            xAOD::MuonRobHeader* header = robHeaders->push_back(std::make_unique<xAOD::MuonRobHeader>());
            header->setSourceId(fragment->source_id());
            header->setTechnology(Muon::MuonStationIndex::TechnologyIndex::STGC);
            try {
                fragment->check();
            } catch (const eformat::Issue& ex) {
                ATH_MSG_WARNING(ex.what());
                header->setFlag(xAOD::MuonRobHeader::Flag::BadRobStatus);
                continue;
            }
            header->setL1Id(fragment->rod_lvl1_id());
            header->setBcId(fragment->rod_bc_id());
            const std::uint32_t* status{nullptr};
            if (fragment->nstatus() > 0) {
                fragment->status(status);
                header->setRobStatus(*status);
            }
            if (fragment->rod_nstatus() > 0) {
                fragment->rod_status(status);
                header->setRodStatus(*status);
            }
            header->setFlag(xAOD::MuonRobHeader::Flag::BadRobStatus, header->robStatus() != 0);
            header->setFlag(xAOD::MuonRobHeader::Flag::BadRodStatus, header->rodStatus() != 0);

            auto& decoder = decoders.emplace_back(std::make_unique<Muon::nsw::NSWCommonDecoder>(*fragment));
            decoderHeaders.push_back(header);
            header->setFlag(xAOD::MuonRobHeader::Flag::DecodingError, decoder->has_error());
        }

        // The elinks of all the ROBs, sorted by detector element: the RDOs are then written in the order of the
        // identifierHash and the sorting of the RDOs is not needed
        const sTgcIdHelper& idHelper = m_idHelperSvc->stgcIdHelper();
        std::vector<ElinkEntry> elinks{};
        std::size_t nChannels{0};
        for (std::size_t iRob = 0; iRob < decoders.size(); ++iRob) {
            for (const Muon::nsw::NSWElink* elink : decoders[iRob]->get_elinks()) {
                if (elink->isNull()) continue;
                const char* stationName = elink->elinkId()->is_large_station() ? "STL" : "STS";
                const int stationEta = static_cast<int>(elink->elinkId()->station_eta());
                const int stationPhi = static_cast<int>(elink->elinkId()->station_phi());
                const Identifier moduleId = idHelper.elementID(stationName, stationEta, stationPhi);
                if (!moduleHashes.empty()) {
                    IdentifierHash moduleHash{};
                    idHelper.get_module_hash(moduleId, moduleHash);
                    if (std::find(moduleHashes.begin(), moduleHashes.end(), moduleHash) == moduleHashes.end()) continue;
                }
                ElinkEntry& entry = elinks.emplace_back();
                entry.moduleId = moduleId;
                entry.multiLayer = static_cast<int>(elink->elinkId()->multi_layer());
                entry.gasGap = static_cast<int>(elink->elinkId()->gas_gap());
                // Not validating the identifiers (too slow)
                entry.detElHash = m_idHelperSvc->detElementHash(idHelper.channelID(
                    entry.moduleId, entry.multiLayer, entry.gasGap, sTgcIdHelper::sTgcChannelTypes::Strip, 1));
                entry.elink = elink;
                entry.iRob = iRob;
                nChannels += elink->get_channels().size();
            }
        }
        std::ranges::stable_sort(elinks, {}, &ElinkEntry::detElHash);

        auto [rdos, rdoAux] = makeRdoContainer<xAOD::sTgcRDO, xAOD::sTgcRDOAuxContainer>(ctx, nChannels);
        std::size_t nRdos{0};
        for (const ElinkEntry& entry : elinks) {
            const std::size_t firstRdo = nRdos;
            for (Muon::nsw::VMMChannel* channel : entry.elink->get_channels()) {
                unsigned int channelNumber = channel->channel_number();
                if (channelNumber == 0) continue;  // disconnected vmm channels
                const unsigned int channelType = channel->channel_type();
                Identifier channelId = idHelper.channelID(entry.moduleId, entry.multiLayer, entry.gasGap,
                                                           channelType, channelNumber);
                if (cablingMap) {
                    std::optional<Identifier> correctedChannelId =
                        cablingMap->correctChannel(channelId, msgStream());
                    if (!correctedChannelId) {
                        ATH_MSG_DEBUG("Channel was shifted outside its connector "
                                      "and is therefore not decoded into an RDO");
                        continue;
                    }
                    channelId = *correctedChannelId;
                    channelNumber = idHelper.channel(channelId);
                }
                if (dcsData) {
                    const std::optional<bool> outerQ1 = isOuterQ1(channelId);
                    if (!outerQ1 || !dcsData->isGood(ctx, channelId, *outerQ1)) continue;
                }

                xAOD::sTgcRDO* rdo = (*rdos)[nRdos++];
                rdo->setIdentifierHash(entry.detElHash);
                rdo->setGasGap(entry.gasGap);
                rdo->setChannelType(static_cast<xAOD::sTgcRDO::ChannelType>(channelType));
                rdo->setChannel(channelNumber);
                rdo->setTdo(channel->tdo());
                rdo->setPdo(channel->pdo());
                rdo->setRelBcId(channel->rel_bcid());
            }
            xAOD::MuonRobHeader* header = decoderHeaders[entry.iRob];
            header->setNRDOs(static_cast<std::uint32_t>(header->nRDOs() + nRdos - firstRdo));
            if (!header->isValid()) {
                for (std::size_t i = firstRdo; i < nRdos; ++i) {
                    (*rdos)[i]->setFlag(xAOD::sTgcRDO::Flag::BadRob, true);
                }
            }
        }
        // channels skipped by the cabling map or the DCS data leave unused elements at the end
        rdos->resize(nRdos);
        if (!xAOD::isSortedBySourceId(*robHeaders)) {
            xAOD::sortBySourceId(*robHeaders);
        }

        SG::WriteHandle<xAOD::sTgcRDOContainer> rdoHandle{m_rdoKey, ctx};
        ATH_CHECK(rdoHandle.record(std::move(rdos), std::move(rdoAux)));
        SG::WriteHandle<xAOD::MuonRobHeaderContainer> robHeaderHandle{m_robHeaderKey, ctx};
        ATH_CHECK(robHeaderHandle.record(std::move(robHeaders), std::move(robHeaderAux)));
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
