//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @LArAutoCorrValidatonAlg.h
 * @date Feb 2008
 * @brief Uses the LArCalibValidationAlg to validate the noise autocorrelation measurement
 */

#ifndef LARAUTOCORRVALIDATIONALG_H
#define LARAUTOCORRVALIDATIONALG_H
 
#include <vector>
#include <string>
 
#include "LArRawConditions/LArAutoCorrComplete.h"
#include "LArCalibValidationAlg.h"
#include "CaloIdentifier/CaloCellGroup.h"

typedef LArCalibValidationAlg<LArAutoCorrComplete,LArAutoCorrComplete> LArAutoCorrValidationBase;


/** 
  * @class LArCalibValidationAlg
  * @brief Algorithm to validate LAr Autocorr; 
  */
                                                   
class LArAutoCorrValidationAlg: public LArAutoCorrValidationBase 
{
  

 
 public:
  /** 
   * @brief Regular algorithm constructor
   */
  using LArAutoCorrValidationBase::LArAutoCorrValidationBase;
  
 private:
  /** @brief Method to validate readout channels
   */
  bool validateChannel(const LArCondObj& ref, const LArCondObj& val, const HWIdentifier chid, const int gain, const LArOnOffIdMapping *cabling,const LArBadChannelCont *bcCont) override final;

  LArCondObj getRefObj(const HWIdentifier chid, const int gain) const override final{
      return m_reference->get(chid,gain);
  }


  /** @brief Summary method executed after the loop over all channels */
  virtual StatusCode summary(const LArOnOffIdMapping *cabling,const LArBadChannelCont *bcCont) override;
  
  /** @brief Executed before the loop over all channels to reset global sums */
  virtual StatusCode preLoop() override;


  /** Covariace tolerance of one FEB  (job-Property)*/
  //float m_covTolerance;
  StringArrayProperty m_covToleranceFEBInit{this, "AutoCorrToleranceFEB", {}, "CaloCellGroup of allowed deviation of cov[i] (average over one FEB,"};
  CaloCellGroupList m_covToleranceFEB;

  /** Covariance tolerance (job-Property) */
  //float m_covToleranceFEB;
  StringArrayProperty m_covToleranceInit{this, "AutoCorrTolerance", {}, "CaloCellGroup of allowed deviation of cov[i]"};
  CaloCellGroupList m_covTolerance;

  /** Number of elements of the Covariance vector that should be checked */
  UnsignedIntegerProperty m_nSamplesToCheck{this, "NSamplesToCheck", 1, "Number of samples (covr elements) to check"};

  BooleanProperty m_checkFifthSample{this, "CheckFifthSample", false};

  //The following is for keeping track of entire FEBs
  /** @brief Method to compare FEB averages */
  bool febSummary(const LArOnOffIdMapping *cabling,const LArBadChannelCont *bcCont);

  class DataPerFEB {
  public:
    DataPerFEB () : chid(0), febid(0), gain(0),
		   covVal(0.),covRef(0.) {}
    DataPerFEB (const HWIdentifier cid, const HWIdentifier fid, int g) : chid(cid), febid(fid), gain(g),
		   covVal(0.),covRef(0.),nEntries(0) {}
    HWIdentifier chid{};  //We need to remember the first connected channel for the offline id conversion
    HWIdentifier febid;
    int          gain{};
    double       covVal{};
    double       covRef{};
    unsigned     nEntries{};
  };
  
  std::vector<DataPerFEB> m_vDataPerFEB;

  //The following is for keeping track of the global average
  double m_covGlobalVal{},m_covGlobalRef{};
  unsigned m_nEntriesGlobal{};
};


#endif

