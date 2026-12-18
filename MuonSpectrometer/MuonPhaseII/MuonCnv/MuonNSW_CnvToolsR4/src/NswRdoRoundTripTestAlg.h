/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_NSWRDOROUNDTRIPTESTALG_H
#define MUONNSW_CNVTOOLSR4_NSWRDOROUNDTRIPTESTALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonDigitContainer/MmDigitContainer.h"
#include "MuonDigitContainer/sTgcDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "StoreGate/ReadHandleKey.h"
#include "xAODMuonRawData/MmRDOContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

namespace MuonR4 {
    /**
     * @brief Test algorithm: checks the xAOD RDOs made from the digits of NswRdoTestDigitMakerAlg and the digits
     *        decoded from them. A technology is skipped if its digit key is empty. A failed check fails the event.
     */
    class NswRdoRoundTripTestAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~NswRdoRoundTripTestAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        StatusCode checkMm(const EventContext& ctx) const;
        StatusCode checkSTgc(const EventContext& ctx) const;

        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::ReadHandleKey<MmDigitContainer> m_mmDigitKey{this, "MmDigitContainer", "MM_DIGITS"};
        SG::ReadHandleKey<xAOD::MmRDOContainer> m_mmRdoKey{this, "MmRdoContainer", "MmRDOs"};
        SG::ReadHandleKey<MmDigitContainer> m_mmDecodedKey{this, "MmDecodedDigitContainer", "MM_DIGITS_roundTrip"};
        SG::ReadHandleKey<sTgcDigitContainer> m_sTgcDigitKey{this, "sTgcDigitContainer", "sTGC_DIGITS"};
        SG::ReadHandleKey<xAOD::sTgcRDOContainer> m_sTgcRdoKey{this, "sTgcRdoContainer", "sTgcRDOs"};
        SG::ReadHandleKey<sTgcDigitContainer> m_sTgcDecodedKey{this, "sTgcDecodedDigitContainer",
                                                               "sTGC_DIGITS_roundTrip"};
        Gaudi::Property<double> m_timeTolerance{this, "TimeTolerance", 1.,
                                               "Maximal time change by the round trip [ns]"};
        Gaudi::Property<double> m_relChargeTolerance{this, "RelChargeTolerance", 0.05,
                                                     "Maximal relative charge change by the round trip"};
    };
}  // namespace MuonR4

#endif
