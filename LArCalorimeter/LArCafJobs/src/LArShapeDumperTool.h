/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCAFJOBS_LARSHAPEDUMPERTOOL_H
#define LARCAFJOBS_LARSHAPEDUMPERTOOL_H

#include "LArCafJobs/ILArShapeDumperTool.h"
#include "AthenaBaseComps/AthAlgTool.h"

#include "GaudiKernel/ToolHandle.h"

#include "CaloIdentifier/LArEM_ID.h"
#include "CaloIdentifier/LArHEC_ID.h"
#include "CaloIdentifier/LArFCAL_ID.h"

class ILArShape;
class LArOnlineID_Base;

class ATLAS_NOT_THREAD_SAFE LArShapeDumperTool : public AthAlgTool, public virtual ILArShapeDumperTool
{
 public:
 
  LArShapeDumperTool(const std::string& type, const std::string& name,
                     const IInterface* parent);
 
  virtual ~LArShapeDumperTool();

  StatusCode initialize() override;
  StatusCode finalize() override;
  
  virtual LArSamples::CellInfo* makeCellInfo(const HWIdentifier& channelID, const Identifier& id, const CaloDetDescrElement* caloDetElement = 0) const override;
  virtual LArSamples::ShapeInfo* retrieveShape(const HWIdentifier& channelID, CaloGain::CaloGain gain) const override;

  virtual bool doShape() const override { return m_doShape; }
  
 private:
  
  BooleanProperty m_doShape{this, "DoShape", true};
  BooleanProperty m_doAllShapes{this, "DoAllShapes", false};
  BooleanProperty m_isSC{this, "IsSC", false};
  StringProperty m_shapeKey{this, "ShapeKey", "LArShape17phases"};
   
  const LArOnlineID_Base* m_onlineHelper{nullptr};
  const LArEM_Base_ID* m_emId{nullptr};
  const LArHEC_Base_ID* m_hecId{nullptr};
  const LArFCAL_Base_ID* m_fcalId{nullptr};
};
#endif
