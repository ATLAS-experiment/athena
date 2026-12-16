/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-
#ifndef LARCOOLCONDITIONS_LARSHAPEFLAT_H
#define LARCOOLCONDITIONS_LARSHAPEFLAT_H

#include "LArElecCalib/ILArShape.h" 
#include "LArCOOLConditions/LArCondFlatBase.h"
#include "LArCOOLConditions/LArShapeBlob.h"
#include "LArElecCalib/LArCalibErrorCode.h"
#include <vector>

class CondAttrListCollection;
class LArOnlineID_Base;

class LArShapeFlat: public ILArShape, 
		    public LArShapeBlob,
		    public LArCondFlatBase {

 public:   
  LArShapeFlat() = delete;
  LArShapeFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId);
  virtual ~LArShapeFlat( );

  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }

 
  // retrieving coefficients using online ID
  
  virtual ShapeRef_t Shape(const HWIdentifier&  CellID,
			   int gain,
			   int tbin=0,
			   int mode=0) const override;

  virtual ShapeRef_t ShapeDer(const HWIdentifier&  CellID,
			      int gain,
			      int tbin=0,
			      int mode=0) const override;
  
  // retrieving time offset using online/offline ID

  virtual  float timeOffset(const HWIdentifier&  CellID, int gain) const override;

  //For the TB / cosmic case: retrieve the number of time-bins (aka "phases")
  virtual unsigned nTimeBins(const HWIdentifier&  CellID, int gain) const override;
 
  // width of the time bin (single bin of 25 ns)
  virtual float timeBinWidth(const HWIdentifier&  CellID, int gain) const override;

};  
#include "AthenaKernel/CondCont.h"
CLASS_DEF( LArShapeFlat , 192810633 , 1 )
CONDCONT_DEF( LArShapeFlat, 264124099, ILArShape );

#endif 
