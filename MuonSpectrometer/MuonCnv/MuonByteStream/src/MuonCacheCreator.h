/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#pragma once

#include "GaudiKernel/ServiceHandle.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonRDO/CscRawDataCollection_Cache.h"
#include "MuonRDO/MdtCsm_Cache.h"
#include "MuonRDO/RpcPad_Cache.h"
#include "MuonRDO/TgcRdo_Cache.h"
#include "ViewAlgs/IDCCacheCreatorBase.h"

class MuonCacheCreator : public IDCCacheCreatorBase {
public:
    /// Constructor
    using IDCCacheCreatorBase::IDCCacheCreatorBase;
    /// Destructor
    virtual ~MuonCacheCreator() = default;

    /// Initialize the algorithm
    virtual StatusCode initialize() override;

    /// Execture the algorithm
    virtual StatusCode execute(const EventContext &ctx) const override;

protected:
    /// Write handle key for the MDT CSM cache container
    SG::WriteHandleKey<MdtCsm_Cache> m_MdtCsmCacheKey{this, "MdtCsmCacheKey", ""};
    SG::WriteHandleKey<CscRawDataCollection_Cache> m_CscCacheKey{this, "CscCacheKey", ""};
    SG::WriteHandleKey<RpcPad_Cache> m_RpcCacheKey{this, "RpcCacheKey", ""};
    SG::WriteHandleKey<TgcRdo_Cache> m_TgcCacheKey{this, "TgcCacheKey", ""};
    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
    BooleanProperty m_disableWarning{this, "DisableViewWarning", false};

};  // class MuonCacheCreator
