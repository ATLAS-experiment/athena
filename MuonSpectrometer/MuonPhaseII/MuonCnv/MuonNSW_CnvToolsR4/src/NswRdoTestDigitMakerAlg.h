/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_NSWRDOTESTDIGITMAKERALG_H
#define MUONNSW_CNVTOOLSR4_NSWRDOTESTDIGITMAKERALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonDigitContainer/MmDigitContainer.h"
#include "MuonDigitContainer/sTgcDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "StoreGate/WriteHandleKey.h"

namespace MuonR4 {
    /**
     * @brief Test algorithm: writes a few hand-made MM and sTGC digits (deliberately not sorted by detector element)
     *        to be converted by the xAOD RDO converters. A technology is skipped if its output key is empty.
     */
    class NswRdoTestDigitMakerAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~NswRdoTestDigitMakerAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        StatusCode makeMmDigits(const EventContext& ctx) const;
        StatusCode makeSTgcDigits(const EventContext& ctx) const;

        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::WriteHandleKey<MmDigitContainer> m_mmDigitKey{this, "MmDigitContainer", "MM_DIGITS"};
        SG::WriteHandleKey<sTgcDigitContainer> m_sTgcDigitKey{this, "sTgcDigitContainer", "sTGC_DIGITS"};
    };
}  // namespace MuonR4

#endif
