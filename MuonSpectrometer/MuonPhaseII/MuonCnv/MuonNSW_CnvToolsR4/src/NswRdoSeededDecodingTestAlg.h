/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_NSWRDOSEEDEDDECODINGTESTALG_H
#define MUONNSW_CNVTOOLSR4_NSWRDOSEEDEDDECODINGTESTALG_H

#include <cstdint>
#include <string>
#include <vector>

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "Identifier/IdentifierHash.h"
#include "MuonCnvToolInterfaces/IMuonRawDataProviderTool.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"

namespace MuonR4 {
    /**
     * @brief Test algorithm: calls the legacy and the xAOD MM or sTGC raw data provider tool with the same list of
     *        ROB ids (the even sectors) or of module hashes (the even hashes), as the seeded decoding does with the
     *        lists from the region selector.
     */
    class NswRdoSeededDecodingTestAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~NswRdoSeededDecodingTestAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        ToolHandle<Muon::IMuonRawDataProviderTool> m_legacyTool{this, "LegacyTool", "",
                                                                 "Legacy tool, writes the legacy RDOs"};
        ToolHandle<Muon::IMuonRawDataProviderTool> m_tool{this, "Tool", "", "Tool writing the xAOD RDOs"};
        Gaudi::Property<std::string> m_technology{this, "Technology", "MM", "MM or sTGC"};
        Gaudi::Property<bool> m_useHashIds{this, "UseHashIds", false, "Seed with module hashes instead of ROB ids"};

        /// The ROB ids of the even sectors
        std::vector<std::uint32_t> m_robIds{};
        /// The even module hashes
        std::vector<IdentifierHash> m_moduleHashes{};
    };
}  // namespace MuonR4

#endif
