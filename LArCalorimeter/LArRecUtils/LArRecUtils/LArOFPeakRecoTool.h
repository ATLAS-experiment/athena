//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCALIBUTILS_LAROFPEAKRECOTOOL_H
#define LARCALIBUTILS_LAROFPEAKRECOTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"

#include "LArElecCalib/ILArOFC.h"
#include "LArElecCalib/ILArShape.h"
#include "CaloIdentifier/CaloGain.h"
#include "LArRawEvent/LArOFIterResults.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "GaudiKernel/SystemOfUnits.h"

class LArOnlineID_Base;

/**
  @brief Given a set of multiple samples, this class finds a peak using OFC.

*/

static const InterfaceID IID_LArOFPeakRecoTool("LArOFPeakRecoTool", 1 , 0); 


class LArOFPeakRecoTool: public AthAlgTool

{
 public:

  typedef LArOFIterResults Result;
  // constructor
  LArOFPeakRecoTool(const std::string& type, 
		    const std::string& name, 
		    const IInterface* parent); 
  
  // destructor 
  
  // Retrieve interface ID
  static const InterfaceID& interfaceID() { return IID_LArOFPeakRecoTool;}

  LArOFIterResults peak (const std::vector<short>& samples, HWIdentifier chID, CaloGain::CaloGain gain, int delay) const;

  LArOFIterResults peak(const std::vector<float>& samples, // raw data after pedestal subtraction
			const HWIdentifier chID,           // online channel id
			const CaloGain::CaloGain gain,     // gain 
			const float delayIn,               // initial delay for Shape and OFC  
			const unsigned  nIter=0,		  // number of iteration 
			const unsigned npeak=2,            // initial peak position.                  
			unsigned peak_low=2,         // lower limit for peak position
			unsigned peak_high=2        // upper limit for peak position
			) const;

  // initialize and finalize methods
  virtual StatusCode initialize();

  enum { ERROR = -99999999 } ;

 private:
  BooleanProperty m_iterate{this, "Iterate", false};
  SG::ReadCondHandleKey<ILArOFC>    m_keyOFC {this, "OFCKey", "LArOFC", "SG key for OFC object"};
  SG::ReadCondHandleKey<ILArShape>  m_keyShape {this, "ShapeKey", "LArShape", "SG key for Shape object"};
  BooleanProperty m_useShape{this, "UseShape", false, "Use the LArShape to compute quality factor"};
  BooleanProperty m_useShapeDer{this, "UseShapeDer", true, "Use the shape derivative in the quality factor computation"};
  // DelayShift = different with delay run in 25/24 ns units
  //   23 is the ad-hoc value for run 5640-5641
  IntegerProperty m_delayShift{this, "DelayShift", 23};
  FloatProperty m_samplingPeriod{this, "SamplingPeriod", 1./(40.08*Gaudi::Units::megahertz)};
  BooleanProperty m_forceHighGain{this, "forceHighGain", false, "Force use of high gain for all shapes and OFC (default=false)"};
  BooleanProperty m_isSC{this, "isSuperCell", false, "switch to use SuperCells"};
  const LArOnlineID_Base*        m_lar_on_id = nullptr; 

};


#endif
