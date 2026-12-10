/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EFLOWREC_PFGNNNEUTRALFLOWELEMENTCREATORALGORITHM_H
#define EFLOWREC_PFGNNNEUTRALFLOWELEMENTCREATORALGORITHM_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"

#include "CaloInterface/ICaloClusterTritonTool.h"
#include "xAODPFlow/FlowElementContainer.h"

/**
 * @class PFGNNNeutralFlowElementCreatorAlgorithm
 * @brief Creates a shallow copy of the neutral FlowElements and sets their
 *        four-momentum to the GNN (Triton-served) calibrated energy of the
 *        shower-subtracted cluster each one links to.
 *
 * FlowElements whose cluster is below the minimum raw energy are left at
 * EM scale, as CaloClusterTritonAlg does for clusters.
 */
class PFGNNNeutralFlowElementCreatorAlgorithm : public AthReentrantAlgorithm {

public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  StatusCode initialize() override;
  StatusCode execute(const EventContext& ctx) const override;

private:

  /** GNN cluster calibration tool */
  ToolHandle<ICaloClusterTritonTool> m_calibTool{this,"CaloClusterTritonTool","CaloClusterTritonTool","GNN cluster calibration tool"};

  /** ReadHandleKey for the EM scale neutral FlowElementContainer */
  SG::ReadHandleKey<xAOD::FlowElementContainer> m_neutralFEContainerReadHandleKey{this,"FEInputContainerName","JetETMissNeutralParticleFlowObjects","ReadHandleKey for neutral FlowElementContainer"};

  /** WriteHandleKey for GNN calibrated neutral FE */
  SG::WriteHandleKey<xAOD::FlowElementContainer> m_neutralFEGNNContainerWriteHandleKey{this,"FEGNNOutputName","JetETMissGNNNeutralParticleFlowObjects","WriteHandleKey for GNN neutral FlowElementContainer"};

  /** Minimum cluster raw energy in MeV above which GNN calibration will be applied */
  Gaudi::Property<double> m_minClusterEnergy{this,"MinClusterEnergy",300.0,"Minimum cluster energy (MeV) to apply GNN calibration"};

};
#endif
