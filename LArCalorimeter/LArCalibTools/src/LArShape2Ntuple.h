//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/* 
    
    This algorithm produces a column-wise NTuple out of a LArShapeContainer. 
    Only the finalize method is used, initalize and execute are empty. 
    The key of the container is given by the jobOption  'ContainerKey'.

   * @author M. Delmastro
   * 19. 6. 2008

*/

#ifndef LARShape2NTUPLE_H
#define LARShape2NTUPLE_H
#include "LArCond2NtupleBase.h"
#include "LArElecCalib/ILArShape.h"

class LArShape2Ntuple : public LArCond2NtupleBase {
public:

  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~LArShape2Ntuple();

  //standard algorithm methods
  StatusCode initialize();
  virtual StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  


  SG::ReadCondHandleKey<ILArShape> m_contKey{this,"ContainerKey","LArShape"};
  StringProperty m_ntName{this, "NtupleName", "SHAPE"};
  StringProperty m_ntFile{this, "NtupleFile", "FILE1"};
  BooleanProperty m_isComplete{this, "isComplete", false};
   
};

#endif
