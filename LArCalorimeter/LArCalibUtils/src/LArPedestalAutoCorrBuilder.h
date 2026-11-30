/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-
#ifndef LARPEDESTALAUTOCORRBUILDER_H
#define LARPEDESTALAUTOCORRBUILDER_H
/********************************************************************
 
 NAME:     LArPedestalAutoCorrBuilder.h
 PACKAGE:  offline/LArCalorimeter/LArCalibUtils
 
 AUTHORS:  W. Lampl
 CREATED:  Aug 17th, 2009, merging LArPedestalBuilder & LArAutoCorrBuilder
  
 PURPOSE:  Create LArPedestalComplete and LArAutoCorrComplete objects 
           out of pre-accumulated LArAccumulatedDigits

********************************************************************/

#include "AthenaBaseComps/AthAlgorithm.h"
#include "LArRawEvent/LArAccumulatedDigitContainer.h"
#include "LArRawConditions/LArConditionsContainer.h"

class  LArOnlineID_Base;

//-----------------------------------------------------------------------
class LArPedestalAutoCorrBuilder : public AthAlgorithm
//-----------------------------------------------------------------------
{
 public:

  // Constructor
  using AthAlgorithm::AthAlgorithm;

  // Destructor
  ~LArPedestalAutoCorrBuilder();

  // Algorithm initialization   
  StatusCode initialize(); 

  // Algorithm execution
  StatusCode execute(const EventContext& ctx);

  // endRun - real work
  virtual StatusCode stop();

  // Algorithm finalization
  virtual StatusCode finalize(){return StatusCode::SUCCESS;}

private:
  const LArOnlineID_Base *m_onlineHelper{nullptr};
  // Container key list
  StringArrayProperty m_keylist{this, "KeyList", {}};
  
  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "ExtendedFeedThrough"};
  
  // Cache to accumulated substeps (internal use only)
  typedef LArConditionsContainer<LArAccumulatedDigit> ACCU;
  ACCU m_accu;

  unsigned m_event_counter{0};

  StringProperty m_pedContName{this, "PedestalKey", "LArPedestal"};
  StringProperty m_acContName{this, "AutoCorrKey", "LArAutoCorr"};

  BooleanProperty m_doPedestal{this, "doPedestal", true};
  BooleanProperty m_doAutoCorr{this, "doAutoCorr", true};

  uint16_t m_fatalFebErrorPattern{0xffff};

  IntegerProperty m_normalize{this, "normalize", 1};

  IntegerProperty m_sample_min{this, "sample_min", -1};
  IntegerProperty m_sample_max{this, "sample_max", -1};
};

#endif
