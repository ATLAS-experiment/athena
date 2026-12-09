/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArCondFlatBase.h"
#include "LArIdentifier/LArOnlineID_Base.h"

LArCondFlatBase::LArCondFlatBase (const std::string& name, const LArOnlineID_Base* onlineId) :
  AthMessaging(name),
  m_onlineHelper(onlineId)
{}
