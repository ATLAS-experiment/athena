/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef PFODQA_PHYSVALCLUSTERGM_H
#define PFODQA_PHYSVALCLUSTERGM_H

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODEventInfo/EventInfo.h"
#include "xAODCaloEvent/CaloClusterContainer.h"

class PhysValClusterGM : public AthReentrantAlgorithm {
 public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  ToolHandle<GenericMonitoringTool> m_monTool{this, "MonTool", ""};

  /** String that defines with Cluster container to use */
  SG::ReadHandleKey<xAOD::CaloClusterContainer> m_clusterContainerName
    {this, "ClusterContainerName", "", "Validated cluster container key"};
  /** Event info key */
  SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoName
    {this, "EventInfoName", "EventInfo", "Key for event info"};

};
  
#endif
