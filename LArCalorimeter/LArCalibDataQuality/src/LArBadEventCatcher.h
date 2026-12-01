/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emeacs, this is -*-C++-*-

/**
 * @file  LArBadEventCatcher.h
 * @author Walter Lampl <walter.lampl @cern.ch>
 * @date June 2008
 * @brief Algorithm to catch corrupt events and stop the job
 */

#ifndef LARCALIBUTILS_LARBADEVENTCATCHER
#define LARCALIBUTILS_LARBADEVENTCATCHER

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/MsgStream.h"
#include "GaudiKernel/ToolHandle.h"

#include <string>
#include <vector>

class LArOnlineID;

/** 
  * @class LArBadEventCatcher
  * Algorithm to catch corrupt events 
  *
  * Unlike monitoring algorithms (that wait for the job to finish, need subsequent DQMF checks, etc)
  * this algorithm reacts imedatly if a corrupt event is identfied.It returns a StatusCode::FAILURE 
  * in the execute as well as in the finalize and causes athena to exit without any delay.
  */

class LArBadEventCatcher: public AthAlgorithm {
public:

  // Constructor
  using AthAlgorithm::AthAlgorithm;

  // Destructor
  ~LArBadEventCatcher();

  // Algorithm initialization   
  StatusCode initialize(); 

  // Algorithm execution
  StatusCode execute(const EventContext& ctx);

  // Algorithm finalization
  StatusCode finalize(){return StatusCode::SUCCESS;}
  StatusCode stop();
  
 private:


  std::string decipherFebError(const uint32_t errword) const;


  std::string eventDetails() const;
 
  //Online ID helper
  const LArOnlineID* m_onlineID{nullptr};

  
  //jobProperties
  BooleanProperty m_checkDigits{this, "CheckDigitCont", false};
  BooleanProperty m_checkAccCalibDigits{this, "CheckAccCalibDigitCont", false};
  BooleanProperty m_checkFebHeaders{this, "CheckFebHeader", false};
  BooleanProperty m_checkBSErrors{this, "CheckBSErrors", false};
  

  uint16_t  m_BSErrFailMask{0};
  unsigned m_nEvent{0};

  std::size_t m_nDigits{0};
  std::size_t m_nAccCalibDigits{0};
  std::size_t m_nFebheaders{0};
  std::size_t m_thisSize{0};
  StringArrayProperty m_keyList{this, "KeyList", {"HIGH", "MEDIUM", "LOW"}};

  bool m_stopJob{false};
  BooleanProperty m_stopOnError{this, "StopOnError", true};
};

#endif
