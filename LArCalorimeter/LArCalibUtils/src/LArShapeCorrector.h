/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCALIBUTILS_LArShapeCorrector_H
#define LARCALIBUTILS_LArShapeCorrector_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "LArRawConditions/LArConditionsContainerBase.h"

class LArShapeCorrector : public AthAlgorithm
{

 public:

  using AthAlgorithm::AthAlgorithm;
  ~LArShapeCorrector();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:

  //Job properties
  StringProperty m_keyShape{this, "KeyShape", "LArShape_org"};
  StringProperty m_keyShape_newcorr{this, "KeyShape_newcorr", "LArShape"};
  StringProperty m_keyShapeResidual{this, "KeyShapeResidual", "LArResiduals"};

  StringProperty m_groupingName{this, "GroupingType", "ExtendedSubDetector"};
  int m_groupingType{LArConditionsContainerBase::Unknown};
  IntegerProperty m_phase{this, "ShapePhase", 0};
};
#endif
