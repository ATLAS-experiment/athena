/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_MMRDOTODIGITALG_H
#define MUONNSW_CNVTOOLSR4_MMRDOTODIGITALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonDigitContainer/MmDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "NSWCalibTools/INSWCalibTool.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODMuonRawData/MmRDOContainer.h"

namespace MuonR4 {
    /** @brief Converts the xAOD::MmRDOs (counts) into MM digits (ns, charge). */
    class MmRdoToDigitAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~MmRdoToDigitAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::ReadHandleKey<xAOD::MmRDOContainer> m_rdoKey{this, "InputObjectName", "MmRDOs", "MM RDOs to convert"};
        SG::WriteHandleKey<MmDigitContainer> m_digitKey{this, "OutputObjectName", "MM_DIGITS", "MM digit output"};
        ToolHandle<Muon::INSWCalibTool> m_calibTool{this, "CalibrationTool", ""};
    };
}  // namespace MuonR4

#endif
