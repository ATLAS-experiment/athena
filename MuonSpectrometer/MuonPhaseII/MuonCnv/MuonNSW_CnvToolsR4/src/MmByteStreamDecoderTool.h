/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_MMBYTESTREAMDECODERTOOL_H
#define MUONNSW_CNVTOOLSR4_MMBYTESTREAMDECODERTOOL_H

#include <cstdint>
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
#include "xAODMuonRawData/MmRDOContainer.h"
#include "xAODMuonRawData/MuonRobHeaderContainer.h"

namespace MuonR4 {
    /**
     * @brief Decodes the MM ROBs into xAOD::MmRDO (sorted by identifierHash) and xAOD::MuonRobHeader (sorted
     *        by sourceId), following Muon::MM_RawDataProviderTool and Muon::MM_ROD_Decoder. It is called by
     *        Muon::MuonRawDataProvider: all the ROBs of the event, the ROBs of a list of ids or, from a list of
     *        module hashes, only the elinks of these modules. One pair of containers is recorded per call. A ROB that
     *        fails the fragment check keeps a header with the flag BadRobStatus and no RDOs (the legacy decoder
     *        skips it).
     */
    class MmByteStreamDecoderTool : public extends<AthAlgTool, Muon::IMuonRawDataProviderTool> {
    public:
        using base_class::base_class;
        virtual ~MmByteStreamDecoderTool() = default;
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
        SG::WriteHandleKey<xAOD::MmRDOContainer> m_rdoKey{this, "OutputObjectName", "MmRDOs",
                                                          "Decoded MM RDOs"};
        SG::WriteHandleKey<xAOD::MuonRobHeaderContainer> m_robHeaderKey{this, "RobHeaderObjectName", "MmRobHeaders",
                                                                         "Headers of the decoded MM ROBs"};
        SG::ReadCondHandleKey<Nsw_CablingMap> m_cablingKey{this, "CablingMap", "NswCabling",
                                                           "Key of Nsw_CablingMap, empty to switch off the correction"};
        SG::ReadCondHandleKey<NswDcsDbData> m_dcsKey{this, "DcsKey", "NswDcsDbData",
                                                     "Key of the DCS conditions, empty to keep all channels"};

        Gaudi::Property<bool> m_skipDecoding{this, "SkipDecoding", false,
                                             "Skip the decoding but still write the containers"};

        /// Source identifiers of all the possible MM ROBs
        std::vector<std::uint32_t> m_allRobIds{};

        /// Decodes the ROBs of the list (none if the list is empty) and records the containers, the elinks of the
        /// modules in the hash list only if it is not empty
        StatusCode decode(const EventContext& ctx, const std::vector<std::uint32_t>& robIds,
                          const std::vector<IdentifierHash>& moduleHashes) const;
    };
}  // namespace MuonR4

#endif
