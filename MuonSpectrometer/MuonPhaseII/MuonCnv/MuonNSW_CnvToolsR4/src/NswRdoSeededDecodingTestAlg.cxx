/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "NswRdoSeededDecodingTestAlg.h"

#include <array>
#include <cstdint>
#include <vector>

#include "Identifier/IdentifierHash.h"
#include "eformat/SourceIdentifier.h"

namespace {
    /// The number of sectors per side, each with one ROB
    constexpr std::uint16_t nSectors{16};
}  // namespace

namespace MuonR4 {
    StatusCode NswRdoSeededDecodingTestAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_legacyTool.retrieve());
        ATH_CHECK(m_tool.retrieve());
        if (m_technology != "MM" && m_technology != "sTGC") {
            ATH_MSG_FATAL("The technology has to be MM or sTGC, not " << m_technology.value());
            return StatusCode::FAILURE;
        }
        const bool isMm = m_technology == "MM";

        const unsigned int nModules = isMm ? m_idHelperSvc->mmIdHelper().module_hash_max()
                                           : m_idHelperSvc->stgcIdHelper().module_hash_max();
        for (unsigned int hash = 0; hash < nModules; hash += 2) {
            m_moduleHashes.emplace_back(hash);
        }
        const auto detIds = isMm ? std::array{eformat::MUON_MMEGA_ENDCAP_A_SIDE, eformat::MUON_MMEGA_ENDCAP_C_SIDE}
                                 : std::array{eformat::MUON_STGC_ENDCAP_A_SIDE, eformat::MUON_STGC_ENDCAP_C_SIDE};
        for (const auto detId : detIds) {
            for (std::uint16_t sector = 0; sector < nSectors; sector += 2) {
                m_robIds.push_back(eformat::helper::SourceIdentifier(detId, sector).simple_code());
            }
        }
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoSeededDecodingTestAlg::execute(const EventContext& ctx) const {
        if (m_useHashIds) {
            ATH_CHECK(m_legacyTool->convert(m_moduleHashes, ctx));
            ATH_CHECK(m_tool->convert(m_moduleHashes, ctx));
        } else {
            ATH_CHECK(m_legacyTool->convert(m_robIds, ctx));
            ATH_CHECK(m_tool->convert(m_robIds, ctx));
        }
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
