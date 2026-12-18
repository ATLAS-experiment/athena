/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_STGCRDOTODIGITALG_H
#define MUONNSW_CNVTOOLSR4_STGCRDOTODIGITALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonDigitContainer/sTgcDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "NSWCalibTools/INSWCalibTool.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

namespace MuonR4 {
    /** @brief Converts the xAOD::sTgcRDOs (counts) into sTGC digits (ns, charge). */
    class sTgcRdoToDigitAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~sTgcRdoToDigitAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::ReadHandleKey<xAOD::sTgcRDOContainer> m_rdoKey{this, "InputObjectName", "sTgcRDOs", "sTGC RDOs to convert"};
        SG::WriteHandleKey<sTgcDigitContainer> m_digitKey{this, "OutputObjectName", "sTGC_DIGITS", "sTGC digit output"};
        ToolHandle<Muon::INSWCalibTool> m_calibTool{this, "CalibrationTool", ""};
    };
}  // namespace MuonR4

#endif
