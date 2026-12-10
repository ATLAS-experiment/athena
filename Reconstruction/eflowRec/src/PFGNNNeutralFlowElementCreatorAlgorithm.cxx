/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PFGNNNeutralFlowElementCreatorAlgorithm.h"

#include "AthContainers/ConstDataVector.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"
#include "xAODCaloEvent/CaloClusterContainer.h"
#include "xAODCore/ShallowCopy.h"

#include <cmath>
#include <vector>

StatusCode PFGNNNeutralFlowElementCreatorAlgorithm::initialize(){

  ATH_CHECK(m_calibTool.retrieve());
  ATH_CHECK(m_neutralFEContainerReadHandleKey.initialize());
  ATH_CHECK(m_neutralFEGNNContainerWriteHandleKey.initialize());

  ATH_MSG_INFO("GNN calibration will be applied to neutral FE clusters with raw energy >= " << m_minClusterEnergy << " MeV");

  return StatusCode::SUCCESS;
}

StatusCode PFGNNNeutralFlowElementCreatorAlgorithm::execute(const EventContext& ctx) const {

  ATH_MSG_DEBUG("Executing");

  SG::ReadHandle<xAOD::FlowElementContainer> neutralFEContainerReadHandle(m_neutralFEContainerReadHandleKey,ctx);
  if (!neutralFEContainerReadHandle.isValid()) {
    ATH_MSG_ERROR("cannot retrieve the neutral FlowElementContainer with key <" << m_neutralFEContainerReadHandleKey.key() << ">");
    return StatusCode::FAILURE;
  }

  xAOD::ShallowCopyResult_t<xAOD::FlowElementContainer> shallowCopyPair =
    xAOD::shallowCopy(*neutralFEContainerReadHandle, ctx);

  SG::WriteHandle<xAOD::FlowElementContainer> neutralFEGNNContainerWriteHandle(m_neutralFEGNNContainerWriteHandleKey,ctx);
  ATH_CHECK( neutralFEGNNContainerWriteHandle.record(std::move(shallowCopyPair.first),std::move(shallowCopyPair.second)));

  const static SG::Accessor<ElementLink<xAOD::CaloClusterContainer> > accShowerSubtractedClusterLink("FEShowerSubtractedClusterLink");

  //select the shower subtracted clusters on which we run the GNN inference
  ConstDataVector<xAOD::CaloClusterContainer> selectedClusters(SG::VIEW_ELEMENTS);
  std::vector<std::size_t> selectedFEIndices;
  selectedFEIndices.reserve(neutralFEContainerReadHandle->size());

  for (std::size_t counter = 0; counter < neutralFEContainerReadHandle->size(); ++counter){
    const xAOD::FlowElement* thisFE = (*neutralFEContainerReadHandle)[counter];

    const ElementLink<xAOD::CaloClusterContainer>& clusElementLink = accShowerSubtractedClusterLink(*thisFE);
    if (!clusElementLink.isValid()) {
      ATH_MSG_DEBUG("Neutral FE " << counter << " has no valid shower subtracted cluster link; leaving it at EM scale");
      continue;
    }
    const xAOD::CaloCluster* cluster = *clusElementLink;

    // minimum cluster energy cut; in MeV
    if (cluster->rawE() < m_minClusterEnergy) continue;

    selectedClusters.push_back(cluster);
    selectedFEIndices.push_back(counter);
  }

  if (selectedClusters.empty()) return StatusCode::SUCCESS;

  std::vector<double> clusterE_GNN_vec;
  ATH_CHECK(m_calibTool->inference(*selectedClusters.asDataVector(), clusterE_GNN_vec));

  if (clusterE_GNN_vec.size() != selectedClusters.size()) {
    ATH_MSG_ERROR("Tool returned " << clusterE_GNN_vec.size() << " energies for "
                  << selectedClusters.size() << " selected clusters");
    return StatusCode::FAILURE;
  }

  for (std::size_t i = 0; i < selectedFEIndices.size(); ++i){
    const xAOD::CaloCluster* cluster = selectedClusters[i];
    xAOD::FlowElement* theCopiedFE = (*neutralFEGNNContainerWriteHandle)[selectedFEIndices[i]];
    const double eta = cluster->rawEta();
    //same convention as the EM scale neutral FE (see PFNeutralFlowElementCreatorAlgorithm), with the raw energy replaced by the GNN energy
    theCopiedFE->setP4(clusterE_GNN_vec[i] / std::cosh(eta), eta, cluster->rawPhi(), cluster->rawM());
    ATH_MSG_DEBUG("Neutral FE " << selectedFEIndices[i] << ": EM scale E " << cluster->rawE()
                  << " MeV, GNN E " << clusterE_GNN_vec[i] << " MeV");
  }

  return StatusCode::SUCCESS;
}
