/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARAUTOCORRExtrapolate_H
#define LARAUTOCORRExtrapolate_H
/********************************************************************
 
 NAME:     LArAutoCorrExtrapolate.h
 PACKAGE:  offline/LArCalorimeter/LArCalibUtils
 
 AUTHORS:  G.Unal
 CREATED:  sept 2008
  
 PURPOSE:  Extrapolate measured covariance matrix from highest gain in random
            to all gains
                      
********************************************************************/

// Include files
#include "AthenaBaseComps/AthAlgorithm.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArRecConditions/LArBadChannelCont.h"
#include "LArCabling/LArOnOffIdMapping.h"


class LArOnlineID;

//-----------------------------------------------------------------------
class LArAutoCorrExtrapolate : public AthAlgorithm
//-----------------------------------------------------------------------
{
 public:

  // Constructor
  using AthAlgorithm::AthAlgorithm;

  // Destructor
  ~LArAutoCorrExtrapolate();

  // Algorithm initialization   
  StatusCode initialize(); 

  // Algorithm execution
  StatusCode execute(const EventContext& ctx);

  // Algorithm finalization
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  
 private:

  SG::ReadCondHandleKey<LArBadFebCont> m_BFKey { this, "MissingFebsKey", "LArBadFeb", "SG Key of LArBadFebCont object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  // Container key list
  StringProperty m_keyoutput{this, "KeyOutput", "LArAutoCorr"};
  StringProperty m_keyPedestal{this, "keyPedestal", "Pedestal"};
  StringProperty m_keyinput{this, "keyAutoInput", "LArAutoCorrElec"};
  StringProperty m_keyPedInput{this, "keyPedInput", "PedestalElec"};
  StringProperty m_keyRamp{this, "keyRamp", "LArRamp"};

  IntegerProperty m_Nsamples{this, "nSamples", 5};

  const LArOnlineID*        m_onlineId{nullptr};

  bool m_useBad{true};

  
};

#endif

