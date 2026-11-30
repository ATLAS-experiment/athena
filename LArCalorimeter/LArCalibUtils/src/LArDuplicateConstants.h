/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-

/**
 * @file LArDuplicateConstants.h
 * @author Marco Delmastro <Marco.Delmastro@cern.ch>
 * @date Apr 2012
 * @brief Algorithm implementing ad-hoc duplication ofconstants
 * @brief e.g. fill PS LOW gain from MEDIUM gains values
 */

#ifndef LARDUPLICATECONSTANTS_H
#define LARDUPLICATECONSTANTS_H
 
#include "AthenaBaseComps/AthAlgorithm.h"
#include "StoreGate/StoreGateSvc.h"
#include "LArIdentifier/LArOnlineID.h"
#include "CxxUtils/checker_macros.h"


#include <vector>
#include <string>

class ATLAS_NOT_THREAD_SAFE LArDuplicateConstants : public AthAlgorithm 
{ 
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArDuplicateConstants();

  StatusCode initialize();
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;}
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:
  const LArOnlineID* m_onlineHelper{nullptr};

  UnsignedIntegerProperty m_gainIN{this, "SourceGain", 1};
  UnsignedIntegerProperty m_gainOUT{this, "TargetGain", 2};
 
  StringProperty m_keyPed{this, "KeyPedestal", ""};
  StringProperty m_keyRamp{this, "KeyRamp", ""};
  StringProperty m_keyMPMC{this, "KeyMphysMcali", ""};
  StringProperty m_keyOFC{this, "KeyOFC", ""};
  StringProperty m_keyShape{this, "KeyShape", ""};

};

#endif

