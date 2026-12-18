/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_MMDIGITTORDOALG_H
#define MUONNSW_CNVTOOLSR4_MMDIGITTORDOALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonCablingData/Nsw_CablingMap.h"
#include "MuonDigitContainer/MmDigitContainer.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "NSWCalibTools/INSWCalibTool.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODMuonRawData/MmRDOContainer.h"

namespace MuonR4 {
    /** @brief Converts the MM digits into xAOD::MmRDOs (counts), sorted by identifierHash(). */
    class MmDigitToRdoAlg : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~MmDigitToRdoAlg() = default;
        virtual StatusCode initialize() override final;
        virtual StatusCode execute(const EventContext& ctx) const override final;

    private:
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc",
                                                            "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
        SG::ReadHandleKey<MmDigitContainer> m_digitKey{this, "InputObjectName", "MM_DIGITS", "MM digits to convert"};
        SG::WriteHandleKey<xAOD::MmRDOContainer> m_rdoKey{this, "OutputObjectName", "MmRDOs", "MM RDO output"};
        ToolHandle<Muon::INSWCalibTool> m_calibTool{this, "CalibrationTool", ""};
        /// Only needed for studies of the MM connector misalignment: left empty in regular jobs
        SG::ReadCondHandleKey<Nsw_CablingMap> m_cablingKey{this, "CablingMap", "", "Key of Nsw_CablingMap"};
    };
}  // namespace MuonR4

#endif
