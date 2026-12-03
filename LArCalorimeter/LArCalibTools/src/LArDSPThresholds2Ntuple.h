/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARDSPTHRESHOLDS2NTUPLE_H
#define LARDSPTHRESHOLDS2NTUPLE_H

#include "LArCond2NtupleBase.h"


class LArDSPThresholds2Ntuple : public LArCond2NtupleBase
{
 public:
   using LArCond2NtupleBase::LArCond2NtupleBase;
   ~LArDSPThresholds2Ntuple();

   //standard algorithm methods
  StatusCode initialize();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  StatusCode stop();

 private:
   StringProperty m_ntTitleProp{this, "NtupleTitle", "Gain Thresholds"};
   StringProperty m_ntname{this, "NtupleName", "DSPTHR"}; 
   StringProperty m_folder{this, "FlatFolder", ""};
   BooleanProperty m_doFlat{this, "DumpFlat", false};

  NTuple::Item<float> m_tQThr;
  NTuple::Item<float> m_samplesThr;
  NTuple::Item<float> m_trigThr;
 
};

#endif
