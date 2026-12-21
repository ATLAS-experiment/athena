/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EFLOWREC_PFDATA_H
#define EFLOWREC_PFDATA_H

#include <vector>

#include "xAODCaloEvent/CaloClusterContainerFwd.h"
#include "xAODPFlow/FlowElementContainer.h"

#include "eflowRecCluster.h"
class eflowCaloObjectContainer;
class eflowRecTrack;
class eflowRecCluster;

struct PFData {
  eflowCaloObjectContainer* caloObjects{};
  std::vector<eflowRecTrack*> tracks;
  std::vector<eflowRecCluster*> clusters;
  /** For tools that do not modify clusters (PFMLAlgorithm; all null in PFAlgorithm): the original input clusters,
      instead of eflowRecCluster copies, and the charged and neutral FlowElement output containers. */
  const xAOD::CaloClusterContainer* inputClusters{};
  xAOD::FlowElementContainer* chargedFlowElements{};
  xAOD::FlowElementContainer* neutralFlowElements{};
  // eflowRec::EtaPhiLUT clusterLUT;

  unsigned int nMatches = 0;
  unsigned int nOrigCaloObj = 0;
};

#endif
