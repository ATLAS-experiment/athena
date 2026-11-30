/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LArAutoCorrAlgToDB_H
#define LArAutoCorrAlgToDB_H
/********************************************************************
 
 NAME:     LArAutoCorrAlgToDB.h
                      
********************************************************************/

// Include files
#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/StoreGateSvc.h"
#include "LArIdentifier/LArOnlineID.h"
#include "LArIdentifier/LArOnline_SuperCellID.h"
#include "LArRawConditions/LArAutoCorrTotal.h"
#include "StoreGate/ReadCondHandleKey.h"

//-----------------------------------------------------------------------
class LArAutoCorrAlgToDB : public AthAlgorithm
//-----------------------------------------------------------------------
{
 public:

  // Constructor
  using AthAlgorithm::AthAlgorithm;

  // Destructor
  ~LArAutoCorrAlgToDB();

  // Algorithm initialization   
  StatusCode initialize(); 

  StatusCode execute(const EventContext&){return StatusCode::SUCCESS;}; 

  // Algorithm stop
  StatusCode stop();
 
 private:
  const LArOnlineID_Base* m_onlineHelper{nullptr};
  
  BooleanProperty m_isSC{this, "isSC", false};

  SG::ReadCondHandleKey<LArAutoCorrTotal> m_autocorrKey{this,"LArAutoCorrTotal","LArPhysAutoCorr","Key for total autocorr on Conditions store"};

  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "ExtendedFeedThrough"};

  // key
  StringProperty m_acContName{this, "OutAutoCorrKey", "LArPhysAutoCorr"};
  
  // number of gains
  unsigned int m_nGains = 0U; 

  FloatProperty m_nMinbias{this, "NMinbias", 20.0};
};

#endif

