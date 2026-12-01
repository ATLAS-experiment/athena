/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARDSPCONFIGNTUPLE_H
#define LARDSPCONFIGNTUPLE_H

#include "LArCond2NtupleBase.h"


class LArDSPConfig2Ntuple : public LArCond2NtupleBase
{
 public:
   using LArCond2NtupleBase::LArCond2NtupleBase;
   ~LArDSPConfig2Ntuple();

   //standard algorithm methods
  StatusCode initialize();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  StatusCode stop();

 private:
   StringProperty m_ntTitleProp{this, "NtupleTitle", "DSP Config"};
   StringProperty m_ntname{this, "NtupleName", "DSPCONFIG"}; 
   StringProperty m_folder{this, "Folder", ""};

   NTuple::Item<short> m_peakSample;
   NTuple::Item<short> m_useHgIntercept;
   NTuple::Item<short> m_useMgIntercept;
   NTuple::Item<short> m_useLgIntercept;
};

#endif
