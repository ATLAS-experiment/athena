/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCALIBUTILS_LArOFPhasePicker_H
#define LARCALIBUTILS_LArOFPhasePicker_H

/********************************************************************

NAME:     LArOFPhasePicker.h 
AUTHORS:  P. Strizenec
CREATED:  Mar. 2008

Used to pick-up a one OFC phase to fill online Db
Use a phases stored in CondDB (using a Tshaper raw condition) or a default from jO
Adding possibility to weights OFCb for SC before storing
********************************************************************/

#include "AthenaBaseComps/AthAlgorithm.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArRawConditions/LArConditionsContainerBase.h"
#include "LArCOOLConditions/LArOFCweightSC.h"

class LArOFCBinComplete;
class LArOnlineID_Base;

class LArOFPhasePicker : public AthAlgorithm
{

 public:

  using AthAlgorithm::AthAlgorithm;
  ~LArOFPhasePicker();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:

  const LArOFCBinComplete* m_inputPhase{nullptr};
  const LArOnlineID_Base*  m_onlineID{nullptr};

  SG::ReadCondHandleKey<LArOFCweightSC> m_ofcWKey{this,"OFCbWeightKey","","Key for weighting the OFCb"};

  //Job properties
  StringProperty m_keyOFC{this, "KeyOFC", "LArOFC_org"};
  StringProperty m_keyOFC_new{this, "KeyOFC_new", "LArOFC"};
  StringProperty m_keyShape{this, "KeyShape", "LArShape_org"};
  StringProperty m_keyShape_new{this, "KeyShape_new", "LArShape"};
  StringProperty m_keyPhase{this, "KeyPhase", ""};
  StringProperty m_groupingName{this, "GroupingType", "ExtendedSubDetector"};

  int m_groupingType{LArConditionsContainerBase::Unknown};
  IntegerProperty m_timeOffsetCorr{this, "TimeOffsetCorrection", 0};
  IntegerProperty m_defaultPhase{this, "DefaultPhase", 4};
  BooleanProperty m_doShape{this, "doShape", true};
  BooleanProperty m_doOFC{this, "doOFC", true};
  BooleanProperty m_isSC{this, "isSC", false};

  //private methods:
  StatusCode pickOFC();
  StatusCode pickShape();



};
#endif
