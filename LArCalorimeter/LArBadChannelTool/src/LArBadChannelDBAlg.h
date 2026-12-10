/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LArBadChannelDBAlg_H
#define LArBadChannelDBAlg_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArRecConditions/LArBadChannelCont.h"

#include <string>

class EventInfo;

class LArBadChannelDBAlg : public AthAlgorithm 
{
public:
  using AthAlgorithm::AthAlgorithm;
  ~LArBadChannelDBAlg();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();

private:

  SG::ReadCondHandleKey<LArBadChannelCont> m_BCKey{this, "BadChanKey", "LArBadChannel"};
  SG::ReadCondHandleKey<LArBadFebCont> m_BFKey{this, "MissingFEBKey", "LArBadFeb"};
  Gaudi::Property<std::string> m_dbFolder{this, "DBFolder", "/LAR/BadChannels/BadChannels"};
  Gaudi::Property<std::string> m_dbFebFolder{this, "FEBFolder", "/LAR/BadChannels/MissingFEBs"};
  Gaudi::Property<int> m_mode{this, "WritingMode", 0, "selects information written to DB: 0 for bad channels, 1 for missing febs"};
  Gaudi::Property<bool> m_isSC{this, "SuperCell", false};
};

#endif
