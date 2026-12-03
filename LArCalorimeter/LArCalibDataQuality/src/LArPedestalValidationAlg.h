//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/**
 * @file  LArPedestalValidatonAlg.h
 * @author Walter Lampl <walter.lampl @cern.ch>
 * @date Feb 2008
 * @brief Uses the LArCalibValidationAlg to validate pedestal runs.
 */




#ifndef LARPEDESTALVALIDATIONALG_H
#define LARPEDESTALVALIDATIONALG_H
 
#include <vector>
#include <string>
 
#include "LArRawConditions/LArPedestalComplete.h"
#include "LArCalibValidationAlg.h"
#include "CaloIdentifier/CaloCellGroup.h"


typedef LArCalibValidationAlg<LArPedestalComplete,ILArPedestal> LArPedestalValidationBase;


/** 
  * @class LArCalibValidationAlg
  * @brief Algorithm to validate LAr Pedestal
  * Algorithm to validate LAr Pedestal runs by comparing them channel-by-channel with a reference run.
  * This is the first implementation, more inteded as test-case for the base-class. Needs certainly some
  * refinement.
  */
                                                   
class LArPedestalValidationAlg: public LArPedestalValidationBase {
 
 public:
  /** 
   * @brief Regular algorithm constructor
   */
  using LArPedestalValidationBase::LArPedestalValidationBase;
  
 private:
  /** @brief Method to validate the pedestal single readout channels
   */
  bool validateChannel(const LArCondObj& ref, const LArCondObj& val, const HWIdentifier chid, const int gain, const LArOnOffIdMapping *cabling,const LArBadChannelCont *bcCont) override final;

  virtual LArCondObj getRefObj(const HWIdentifier chid, const int gain) const override final;

  /** @brief Summary method executed after the loop over all channels */
  virtual StatusCode summary(const LArOnOffIdMapping *cabling, const LArBadChannelCont *bcCont) override;
  
  /** @brief Executed before the loop over all channels to reset global sums */
  virtual StatusCode preLoop() override;


  /** Pedestal tolerance (in ADC counts) (job-Property)*/
  //float m_pedTolerance;
  /** Pedestal RMS tolerance (in ADC counts) (job-Property)*/
  //float m_rmsTolerance;

  /** Pedestal tolerances as CaloCellGroupList (job-Properties)  */
  //Expectes three numbers (one per gain)
  StringArrayProperty m_pedToleranceInit{this, "PedestalTolerance", {}, "CaloCellGroup of allowed deviation of the pedestal (in ADC counts)"};
  CaloCellGroupList m_pedTolerance;

  
  /** Pedestal RMS tolerances as CaloCellGroupList (job-Properties) */
  //Expectes three numbers (one per gain)
  StringArrayProperty m_rmsToleranceInit{this, "PedestalRMSTolerance", {}, "CaloCellGroup of allowed deviation of the pedestal RMS (in ADC counts)"};
  CaloCellGroupList m_rmsTolerance;


  /** Tolerance fro the average pedestal of one FEB (in ADC counts) (job-Property) */
  //float m_pedToleranceFEB;
  StringArrayProperty m_pedToleranceFEBInit{this, "PedestalToleranceFEB", {}, "CaloCellGroup of allowed deviation of the pedestal (average over one FEB, in ADC counts)"};
  CaloCellGroupList m_pedToleranceFEB;

  /** Tolerance fro the average pedestal RMS (noise) of one FEB (in ADC counts) (job-Property) */
  //float m_rmsToleranceFEB;
  StringArrayProperty m_rmsToleranceFEBInit{this, "PedestalRMSToleranceFEB", {}, "CaloCellGroup Allowed deviation of the pedestal RMS (average over one FEB, in ADC counts)"};
  CaloCellGroupList m_rmsToleranceFEB;

  //The following is for keeping track of entire FEBs
  /** @brief Method to compare FEB averages */
  bool febSummary(const LArOnOffIdMapping *cabling, const LArBadChannelCont *bcCont);
  

  class DataPerFEB {
  public:
    DataPerFEB () : chid(0), febid(0), gain(0),
		   pedVal(0.),rmsVal(0.),pedRef(0.),rmsRef(0.), nEntries(0) {}
    DataPerFEB (const HWIdentifier cid, const HWIdentifier fid, int g) :  chid(cid), febid(fid), gain(g),
		   pedVal(0.),rmsVal(0.),pedRef(0.),rmsRef(0.),nEntries(0) {}
    HWIdentifier chid;  //We need to remember the first connected channel for the offline id conversion
    HWIdentifier febid;
    int          gain;
    double       pedVal;
    double       rmsVal;
    double       pedRef;
    double       rmsRef;
    unsigned     nEntries;
  };
  
  std::vector<DataPerFEB> m_vDataPerFEB;

  //The following is for keeping track of the global average
  double m_pedGlobalVal{0.};
  double m_rmsGlobalVal{0.};
  double m_pedGlobalRef{0.};
  double m_rmsGlobalRef{0.};
  unsigned m_nEntriesGlobal{0};
};


#endif

