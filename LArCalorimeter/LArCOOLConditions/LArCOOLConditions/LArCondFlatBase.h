/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCONDFLATBASE_H
#define LARCONDFLATBASE_H

#include <string>
#include "AthenaBaseComps/AthMessaging.h"

class LArOnlineID_Base;
class StatusCode;

class LArCondFlatBase
  : public AthMessaging
{

 public:
  LArCondFlatBase() = delete;
  LArCondFlatBase(const std::string& name, const LArOnlineID_Base* onlineId=nullptr);
    //nullptr only for backward compatiblity, remove later
  ~LArCondFlatBase() = default;
  StatusCode initializeBase();
  
 protected:
  const LArOnlineID_Base* m_onlineHelper=nullptr;
  bool 	m_isInitialized=false; 
};

#endif
