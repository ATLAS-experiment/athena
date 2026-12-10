///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// ConditionTestAlg.h 
// Header file for class ConditionTestAlg
// Author: B. Wynne <bwynne@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef ATHVIEWS_CONDITIONTESTALG_H
#define ATHVIEWS_CONDITIONTESTALG_H 1

// STL includes
#include <string>

// FrameWork includes
#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "AthExHive/CondDataObj.h"

namespace AthViews {

class ConditionTestAlg : public AthCondAlgorithm
{ 
 public:
  using AthCondAlgorithm::AthCondAlgorithm;

  /// Destructor: 
  virtual ~ConditionTestAlg() = default;

  // Athena algorithm's Hooks
  virtual StatusCode  initialize() override;
  virtual StatusCode  execute(const EventContext& ctx) const override;
  virtual StatusCode  finalize() override;

 private: 
  /// Containers
  SG::WriteCondHandleKey<CondDataObj> m_condKeyTest{ this, "TestConditionsData", "testConditionsData", "" };

}; 

} //> end namespace AthViews
#endif //> !ATHVIEWS_CONDITIONTESTALG_H
