/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_STGCBYTESTREAMDECODERTOOL_H
#define MUONNSW_CNVTOOLSR4_STGCBYTESTREAMDECODERTOOL_H

#include <cstdint>
#include <optional>
#include <vector>

#include "AthenaBaseComps/AthAlgTool.h"
#include "ByteStreamCnvSvcBase/IROBDataProviderSvc.h"
#include "GaudiKernel/ServiceHandle.h"
#include "Identifier/Identifier.h"
#include "Identifier/IdentifierHash.h"
#include "MuonCablingData/Nsw_CablingMap.h"
#include "MuonCnvToolInterfaces/IMuonRawDataProviderTool.h"
#include "MuonCondData/NswDcsDbData.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODMuonRawData/MuonRobHeaderContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

namespace MuonGMR4 {
    class MuonDetectorManager;
}

namespace MuonR4 {
    /**
     * @brief Decodes the sTGC ROBs into xAOD::sTgcRDO (sorted by identifierHash) and xAOD::MuonRobHeader (sorted
     *        by sourceId), following Muon::STGC_RawDataProviderTool and Muon::STGC_ROD_Decoder. It is called by
     *        Muon::MuonRawDataProvider: all the ROBs of the event, the ROBs of a list of ids or, from a list of
     *        module hashes, only the elinks of these modules. One pair of containers is recorded per call. A ROB that
     *        fails the fragment check keeps a header with the flag BadRobStatus and no RDOs (the legacy decoder
     *        skips it).
     */
    class sTgcByteStreamDecoderTool : public extends<AthAlgTool, Muon::IMuonRawDataProviderTool> {
    public:
        using base_class::base_class;
        virtual ~sTgcByteStreamDecoderTool() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode convert(const EventContext& ctx) const override final;
        virtual StatusCode convert(const std::vector<IdentifierHash>& moduleHashes,
                                   const EventContext& ctx) const override final;
        virtual StatusCode convert(const std::vector<std::uint32_t>& robIds,
                                   const EventContext& ctx) const override final;

    private:
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        ServiceHandle<IROBDataProviderSvc> m_robDataProvider{this, "ROBDataProviderSvc", "ROBDataProviderSvc"};
        SG::WriteHandleKey<xAOD::sTgcRDOContainer> m_rdoKey{this, "OutputObjectName", "sTgcRDOs",
                                                             "Decoded sTGC RDOs"};
        SG::WriteHandleKey<xAOD::MuonRobHeaderContainer> m_robHeaderKey{this, "RobHeaderObjectName",
                                                                         "sTgcRobHeaders",
                                                                         "Headers of the decoded sTGC ROBs"};
        SG::ReadCondHandleKey<Nsw_CablingMap> m_cablingKey{this, "CablingMap", "stgcCablingMap",
                                                           "Key of Nsw_CablingMap, empty to switch off the correction"};
        SG::ReadCondHandleKey<NswDcsDbData> m_dcsKey{this, "DcsKey", "NswDcsDbData",
                                                     "Key of the DCS conditions, empty to keep all channels"};

        Gaudi::Property<bool> m_skipDecoding{this, "SkipDecoding", false,
                                             "Skip the decoding but still write the containers"};

        /// R4 geometry, to find the HV section of the innermost quadruplet (only used with the DCS data)
        const MuonGMR4::MuonDetectorManager* m_detMgr{nullptr};

        /// Source identifiers of all the possible sTGC ROBs
        std::vector<std::uint32_t> m_allRobIds{};

        /// Decodes the ROBs of the list (none if the list is empty) and records the containers, the elinks of the
        /// modules in the hash list only if it is not empty
        StatusCode decode(const EventContext& ctx, const std::vector<std::uint32_t>& robIds,
                          const std::vector<IdentifierHash>& moduleHashes) const;

        /// Whether the channel is in the outer HV section of the innermost quadruplet (the only one split in two), or
        /// nothing if the readout element is not found, in which case the channel is not decoded as in the legacy
        /// decoder. Valid for all the channel types: the local position of a channel is the one of its strip, pad or
        /// wire group.
        std::optional<bool> isOuterQ1(const Identifier& channelId) const;
    };
}  // namespace MuonR4

#endif
