/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PFMLAlgorithm.h"

#include "PFData.h"
#include "PFTrackFiller.h"

#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"
#include "xAODPFlow/FlowElementAuxContainer.h"

#include <algorithm>
#include <cmath>
#include <memory>

StatusCode PFMLAlgorithm::initialize() {
  ATH_CHECK(m_IPFBaseTools.retrieve());
  ATH_CHECK(m_eflowRecTracksReadHandleKey.initialize());
  ATH_CHECK(m_inputClustersReadHandleKey.initialize());
  ATH_CHECK(m_chargedWriteHandleKey.initialize());
  ATH_CHECK(m_neutralWriteHandleKey.initialize());
  return StatusCode::SUCCESS;
}

StatusCode PFMLAlgorithm::execute(const EventContext& ctx) const {

  SG::ReadHandle<eflowRecTrackContainer> eflowRecTracksReadHandle(m_eflowRecTracksReadHandleKey, ctx);
  ATH_CHECK(eflowRecTracksReadHandle.isValid());
  SG::ReadHandle<xAOD::CaloClusterContainer> inputClustersReadHandle(m_inputClustersReadHandleKey, ctx);
  ATH_CHECK(inputClustersReadHandle.isValid());

  /* The standard PF payload: tracks as in PFAlgorithm, the original clusters
     instead of eflowRecCluster copies, and the output containers. There are no
     eflowCaloObjects, so classical tools put in BaseTools by mistake (moments,
     LC calibration) fail instead of running on nothing. */
  auto charged = std::make_unique<xAOD::FlowElementContainer>();
  auto chargedAux = std::make_unique<xAOD::FlowElementAuxContainer>();
  charged->setStore(chargedAux.get());
  auto neutral = std::make_unique<xAOD::FlowElementContainer>();
  auto neutralAux = std::make_unique<xAOD::FlowElementAuxContainer>();
  neutral->setStore(neutralAux.get());

  eflowRecTrackContainer localEFlowRecTrackContainer(*eflowRecTracksReadHandle.ptr());
  PFData data;
  data.inputClusters = inputClustersReadHandle.cptr();
  data.chargedFlowElements = charged.get();
  data.neutralFlowElements = neutral.get();
  PFTrackFiller::fillTracksToConsider(data, localEFlowRecTrackContainer);

  for (const auto& thisIPFBaseTool : m_IPFBaseTools) {
    ATH_CHECK(thisIPFBaseTool->processPFlowData(ctx, data));
  }

  // pt ordered, as the classical FlowElements; a non-finite pt (from a tool
  // after the model) would make the ordering undefined
  for (const xAOD::FlowElementContainer* container : {charged.get(), neutral.get()}) {
    for (const xAOD::FlowElement* flowElement : *container) {
      if (!std::isfinite(flowElement->pt())) {
        ATH_MSG_ERROR("FlowElement with non-finite pt");
        return StatusCode::FAILURE;
      }
    }
  }
  const auto byPt = [](const xAOD::FlowElement* a, const xAOD::FlowElement* b) {
    return a->pt() > b->pt();
  };
  std::sort(charged->begin(), charged->end(), byPt);
  std::sort(neutral->begin(), neutral->end(), byPt);

  ATH_MSG_DEBUG("Wrote " << charged->size() << " charged and " << neutral->size() << " neutral ML FlowElements");

  SG::WriteHandle<xAOD::FlowElementContainer> chargedHandle(m_chargedWriteHandleKey, ctx);
  ATH_CHECK(chargedHandle.record(std::move(charged), std::move(chargedAux)));
  SG::WriteHandle<xAOD::FlowElementContainer> neutralHandle(m_neutralWriteHandleKey, ctx);
  ATH_CHECK(neutralHandle.record(std::move(neutral), std::move(neutralAux)));

  return StatusCode::SUCCESS;
}
