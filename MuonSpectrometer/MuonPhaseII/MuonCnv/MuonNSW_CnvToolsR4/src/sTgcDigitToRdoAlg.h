/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_STGCDIGITTORDOALG_H
#define MUONNSW_CNVTOOLSR4_STGCDIGITTORDOALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonCablingData/Nsw_CablingMap.h"
#include "MuonDigitContainer/sTgcDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "NSWCalibTools/INSWCalibTool.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

namespace MuonR4 {
    /** @brief Converts the sTGC digits into xAOD::sTgcRDOs (counts), sorted by identifierHash(). */
    class sTgcDigitToRdoAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~sTgcDigitToRdoAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::ReadHandleKey<sTgcDigitContainer> m_digitKey{this, "InputObjectName", "sTGC_DIGITS",
                                                          "sTGC digits to convert"};
        SG::WriteHandleKey<xAOD::sTgcRDOContainer> m_rdoKey{this, "OutputObjectName", "sTgcRDOs", "sTGC RDO output"};
        ToolHandle<Muon::INSWCalibTool> m_calibTool{this, "CalibrationTool", ""};
        /// Only needed for studies of the connector misalignment: left empty in regular jobs
        SG::ReadCondHandleKey<Nsw_CablingMap> m_cablingKey{this, "CablingMap", "", "Key of Nsw_CablingMap"};
    };
}  // namespace MuonR4

#endif
