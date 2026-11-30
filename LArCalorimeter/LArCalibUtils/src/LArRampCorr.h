/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARRAMPCORR_H
#define LARRAMPCORR_H
#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/IIncidentListener.h" 
#include "StoreGate/StoreGateSvc.h"
#include "LArIdentifier/LArOnlineID.h"
#include "LArRawConditions/LArRawRampContainer.h"
#include "LArRawConditions/LArRampComplete.h"

#include <vector>

// Simple algorithm to produce correction for Ramps from an ascii file
// author: G.Unal

class LArRampCorr : public AthAlgorithm//, public IIncidentListener 
{
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArRampCorr();

  //standard algorithm methods
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

private:
  // Output key
  StringProperty m_keyoutput{this, "KeyOutput", "LArRampCorr"};
    
  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "SubDetector"};

  // list of corrections
  StringArrayProperty m_inputStringIDs{this, "Corrections", {}};
  
  const LArOnlineID* m_onlineHelper{nullptr};
};

#endif
