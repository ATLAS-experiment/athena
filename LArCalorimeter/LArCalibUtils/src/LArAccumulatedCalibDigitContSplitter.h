/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// ----------------------------------------------------------------------------
// Splitting AccumulatedCalibDigits container according pulsed calibration line
//
// Author: F. Tomasz
// May 2007
// ----------------------------------------------------------------------------

#ifndef LARACCUMULATEDCALIBDIGITCONTSPLITTER_H
#define LARACCUMULATEDCALIBDIGITCONTSPLITTER_H

#include "AthenaBaseComps/AthAlgorithm.h"

#include <vector>
#include <string>
#include <map>

class LArAccumulatedCalibDigitContSplitter : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArAccumulatedCalibDigitContSplitter();

  //standard algorithm methods
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode stop();
  StatusCode finalize(){ return StatusCode::SUCCESS;}
    
 private:
  
  StatusCode executeWithAccumulatedDigits();
  
  StringArrayProperty m_keylist{this, "KeyList", {}};
  StringArrayProperty m_OutputList{this, "KeyOutputList", {}};

  BooleanProperty m_recAll{this, "RecAllCells", false};
  UnsignedIntegerProperty m_numLine{this, "NumberSplitted", 4};

  unsigned m_event_counter{0}; 
};  

#endif
