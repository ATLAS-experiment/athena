/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_NSWRDOCOMPAREALG_H
#define MUONNSW_CNVTOOLSR4_NSWRDOCOMPAREALG_H

#include <atomic>

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonDigitContainer/MmDigitContainer.h"
#include "MuonDigitContainer/sTgcDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonRDO/MM_RawDataContainer.h"
#include "MuonRDO/STGC_RawDataContainer.h"
#include "StoreGate/ReadHandleKey.h"
#include "xAODMuonRawData/MmRDOContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

namespace MuonR4 {
    /**
     * @brief Checks the xAOD RDO conversions against the legacy chain run on the same digits:
     *  - the xAOD RDOs against the legacy RDOs (same hits, same tdo, pdo and relative BCID)
     *  - the digits decoded from the xAOD RDOs against the digits decoded from the legacy RDOs
     * Any difference is an error and fails the event.
     */
    class NswRdoCompareAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~NswRdoCompareAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;
        virtual StatusCode finalize() override final;

    private:
        StatusCode compareMm(const EventContext& ctx) const;
        StatusCode compareSTgc(const EventContext& ctx) const;

        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::ReadHandleKey<xAOD::MmRDOContainer> m_mmRdoKey{this, "MmRdoContainer", "MmRDOs"};
        SG::ReadHandleKey<Muon::MM_RawDataContainer> m_mmLegacyRdoKey{this, "MmLegacyRdoContainer", "MMRDO"};
        SG::ReadHandleKey<MmDigitContainer> m_mmDigitKey{this, "MmDigitContainer", "MM_DIGITS_xAODRdo"};
        SG::ReadHandleKey<MmDigitContainer> m_mmLegacyDigitKey{this, "MmLegacyDigitContainer", "MM_DIGITS_legacyRdo"};
        SG::ReadHandleKey<xAOD::sTgcRDOContainer> m_sTgcRdoKey{this, "sTgcRdoContainer", "sTgcRDOs"};
        SG::ReadHandleKey<Muon::STGC_RawDataContainer> m_sTgcLegacyRdoKey{this, "sTgcLegacyRdoContainer", "sTGCRDO"};
        SG::ReadHandleKey<sTgcDigitContainer> m_sTgcDigitKey{this, "sTgcDigitContainer", "sTGC_DIGITS_xAODRdo"};
        SG::ReadHandleKey<sTgcDigitContainer> m_sTgcLegacyDigitKey{this, "sTgcLegacyDigitContainer",
                                                                      "sTGC_DIGITS_legacyRdo"};

        /// Number of RDOs and digits compared in the job
        mutable std::atomic<unsigned long> m_nMmRdos{0}, m_nMmDigits{0}, m_nsTgcRdos{0}, m_nsTgcDigits{0};
    };
}  // namespace MuonR4

#endif
