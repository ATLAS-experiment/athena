/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//dear emacs, this is -*-c++-*-

#ifndef LARAUTOCORRMAKER_H
#define LARAUTOCORRMAKER_H
/********************************************************************
 
 NAME:     LArAutoCorrMaker.h
 PACKAGE:  offline/LArCalorimeter/LArCalibUtils
 
 AUTHORS:  M. AHARROUCHE
 CREATED:  Dec. 16, 2003
  
 PURPOSE:  Selects the good events and computes the autocorrelation 
           matrix for each cell. It processes all the gains
           simultaneously.
           In fact only the last (m_nsamples-1) elements of the 
           first line (or column) of autocorrelation matrix are
           computed and stored in TDS, for these reasons:
           - symetrie of autocorrelation matrix
           - equivalence of autocorrelation elements: 
             B(n,n+i)\eq B(m,m+i) (eg B12 \eq B23).
                      
********************************************************************/

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArRawEvent/LArAutoCorr.h"
#include "LArRawConditions/LArConditionsContainer.h"

#include "LumiBlockData/BunchCrossingCondData.h"
#include "StoreGate/ReadCondHandleKey.h"

//-----------------------------------------------------------------------
class LArAutoCorrMaker : public AthAlgorithm
//-----------------------------------------------------------------------
{
 public:

  // Constructor
  using AthAlgorithm::AthAlgorithm;

  // Destructor
  ~LArAutoCorrMaker();

  // Algorithm initialization   
  StatusCode initialize(); 

  // Algorithm execution
  StatusCode execute(const EventContext& ctx);

  // Algorithm finalization
  StatusCode stop();
  StatusCode finalize(){ return StatusCode::SUCCESS;}
  
 private:

  SG::ReadCondHandleKey<BunchCrossingCondData> m_bcDataKey {this, "BunchCrossingCondDataKey", "BunchCrossingData" ,"SG Key of BunchCrossing CDO"};

  IntegerProperty m_bunchCrossingsFromFront{this, "MinBCFromFront", 0};

  // Container key list
  std::vector<std::string> m_keylist;
  StringArrayProperty m_keylistproperty{this, "KeyList", {}};
  StringProperty m_keyoutput{this, "KeyOutput", "LArAutoCorr"};
  
  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "ExtendedSubDetector"};
  
  // Number of events used to define window
  IntegerProperty m_nref{this, "events_ref", 50}; 

  // Number of sigma
  IntegerProperty m_rms_cut{this, "nsigma", 5};
  int m_nsamples = 0;

  //MGV Decide whether or not to normalize autocorr elements
  IntegerProperty m_normalize{this, "normalize", 1};

  // flag save full N(N+1)/2 matrix   (relevant for pileup)
   IntegerProperty m_physics{this, "physics", 0};
  
  typedef LArConditionsContainer<LArAutoCorr>  LARACMAP;
  LARACMAP m_autocorr;


  //counter for accepted events
  unsigned m_nEvents{0};
};

#endif

