/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EFLOWREC_PFMLALGORITHM_H
#define EFLOWREC_PFMLALGORITHM_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"

#include "eflowRecTrack.h"
#include "IPFBaseTool.h"

#include "xAODCaloEvent/CaloClusterContainer.h"
#include "xAODPFlow/FlowElementContainer.h"

/**
Particle flow with a machine-learned model (e.g. GLOW, PF.Triton.model) in
place of matching and subtraction.

It runs a list of the standard PF tools (IPFBaseTool) on the standard PFData,
like PFAlgorithm, but without the cluster selection: an ML model does not
modify clusters, so no eflowRecCluster copies are made. PFData::tracks are the
eflowRecTracks of PFTrackSelector, filled as in PFAlgorithm; PFData::clusters
and PFData::caloObjects stay empty; PFData::inputClusters points to the
original input clusters, and PFData::{charged,neutral}FlowElements to the
output containers. The ML tool fills these; a calibration tool after it can
adjust the FlowElements. This algorithm then records them, pt ordered. It only
reads what it shares with the classical PFAlgorithm (tracks, clusters), so both
can run in the same job.
*/
class PFMLAlgorithm : public AthReentrantAlgorithm {

public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  /** List of IPFBaseTools run on the PFData, e.g. the ML tool and a calibration */
  ToolHandleArray<IPFBaseTool> m_IPFBaseTools{this, "BaseTools", {}, "List of Private IPFBaseTools"};

  SG::ReadHandleKey<eflowRecTrackContainer> m_eflowRecTracksReadHandleKey{this,
    "eflowRecTracksInputName", "eflowRecTracks", "eflowRecTracks of PFTrackSelector, only read"};

  SG::ReadHandleKey<xAOD::CaloClusterContainer> m_inputClustersReadHandleKey{this,
    "ClustersInputName", "CaloTopoClusters", "Input clusters, only read (PFData::inputClusters)"};

  SG::WriteHandleKey<xAOD::FlowElementContainer> m_chargedWriteHandleKey{this,
    "ChargedFlowElementOutputName", "MLPFChargedParticleFlowObjects", "Charged FlowElements"};

  SG::WriteHandleKey<xAOD::FlowElementContainer> m_neutralWriteHandleKey{this,
    "NeutralFlowElementOutputName", "MLPFNeutralParticleFlowObjects", "Neutral FlowElements"};

};

#endif
