/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/********************************************************************
 
 NAME:     LArAutoCorr2Ntuple.h
 PACKAGE:  offline/LArCalorimeter/LArCalibUtils
 
 AUTHORS:  M. AHARROUCHE
 CREATED:  Mar. 21, 2004
  
 PURPOSE:  Create a column-wise ntuple
             
********************************************************************/
#ifndef LARAUTOCORR2NTUPLE_H
#define LARAUTOCORR2NTUPLE_H
#include "LArCond2NtupleBase.h"
#include "LArElecCalib/ILArAutoCorr.h"

class LArAutoCorr2Ntuple : public LArCond2NtupleBase
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  virtual ~LArAutoCorr2Ntuple() = default;

  //standard algorithm methods
  virtual StatusCode stop();
  virtual StatusCode initialize();
 
 private:

  // Key of the AutocorrComplete object
  SG::ReadCondHandleKey<ILArAutoCorr> m_objKey{this,"ContainerKey",""};

  BooleanProperty m_applyCorr{this, "ApplyCorrection", false};
  BooleanProperty m_addCorrUndo{this, "AddCorrUndo", true};

  // Number of samples
  UnsignedIntegerProperty m_nsamples{this, "Nsamples", 32};

};

#endif
