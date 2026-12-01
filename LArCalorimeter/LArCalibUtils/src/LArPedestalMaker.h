/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARPEDESTALMAKER_H
#define LARPEDESTALMAKER_H
/********************************************************************
 
 NAME:     LArPedestalMaker.h
 PACKAGE:  offline/LArCalorimeter/LArCalibUtils
 
 AUTHORS:  M. AHARROUCHE
 CREATED:  Jan. 12, 2004
 UPDATED:  Mar. 10, 2004 by Remi Lafaye
  	   Oct, 4, 2007 by M. Delmastro
           May, 5, 2008 W.Lampl (use LArConditionsContainer instead of std::map)
  
 PURPOSE:  Computes the pedestal and rms for each cell
           at each gain and records them in TDS

********************************************************************/

#include "AthenaBaseComps/AthAlgorithm.h"

#include "LArRawEvent/LArPedestal.h"
#include "LArRawEvent/LArDigitContainer.h"

#include "LArRawConditions/LArPedestalComplete.h"

#include <vector>


//-----------------------------------------------------------------------
class LArPedestalMaker : public AthAlgorithm
//-----------------------------------------------------------------------
{
 public:

  // Constructor
  using AthAlgorithm::AthAlgorithm;

  // Destructor
  ~LArPedestalMaker();

  // Algorithm initialization   
  StatusCode initialize(); 

  // Algorithm execution
  StatusCode execute(const EventContext& ctx);

  // Algorithm finalization
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  
 private:
  // Container key list
  StringArrayProperty m_keylist{this, "KeyList", {}};
  StringProperty m_keyoutput{this, "KeyOutput", "LArPedestal"};
  
  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "SubDetector"};
  
  // Number of events used to define window
  IntegerProperty m_nref{this, "events_ref", 50}; 

  // Number of sigma
  DoubleProperty m_rms_cut{this, "nsigma", 5.0};
 
  // Sample number for pedestal 
  IntegerProperty m_which_sample{this, "which_sample", -1};

  IntegerProperty m_sample_min{this, "sample_min", -1};
  IntegerProperty m_sample_max{this, "sample_max", -1};
 
 // Vector of LArPedestal
  //typedef std::map<HWIdentifier, LArPedestal >  LARPEDMAP;
  typedef LArConditionsContainer<LArPedestal>  LARPEDMAP;
  LARPEDMAP m_pedestal;
  
  // Vector of pedestal and rms
  std::vector<float> m_mean;
  std::vector<float> m_rms;
  
};

#endif
