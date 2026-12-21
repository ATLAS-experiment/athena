/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EFLOWREC_PFMLTOOL_H
#define EFLOWREC_PFMLTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "AthOnnxInterfaces/IAthInferenceTool.h"
#include "GaudiKernel/ToolHandle.h"

#include "IPFBaseTool.h"
#include "PFData.h"
#include "PFMLOutput.h"

#include "xAODCaloEvent/CaloClusterContainer.h"
#include "xAODPFlow/FlowElement.h"

#include <vector>

/**
PF tool of PFMLAlgorithm that runs a Triton-served ML particle flow model on the
whole event, in place of matching and subtraction, and makes the charged and
neutral FlowElements in PFData's output containers.

The tool is for any model served with the inputs and the output contract
below, selected by its Triton name (PF.Triton.model). What depends on the model
is the list of inputs, which is the one GLOW, the first model, needs (a model
that needs more means adding them here), and the cluster acceptance
(ClusterEtaAbsMax). The output contract and the FlowElements made from it do
not.

Per event it sends the tracks (PFData::tracks) and the input clusters
(PFData::inputClusters) inside the model's acceptance (EM-scale energy >= 0 and
|eta| <= ClusterEtaAbsMax), one request per event:
  - TRACKS_{PT,ETA,PHI,D0,Z0}, TRACKS_{EMB1,EME1}_{ETA,PHI} (extrapolated position)
  - TOPOCLUSTERS_{E,PT,ETA,PHI} (EM scale), TOPOCLUSTERS_NUM_CELLS,
    TOPOCLUSTERS_{CENTER_MAG,CENTER_LAMBDA}, and TOPOCLUSTERS_EM_PROBABILITY from
    the LC-calibrated sister cluster (it is made by the LC classification).
A cluster without one of these moments fails the event. The model returns
particles and edge lists (see PFMLOutput.h). Each particle becomes one
FlowElement, with the meaning these fields have on classical FlowElements:
  - charged (at least one track): the model's p4, track links (charge = sum),
    cluster weights = EM-scale energy taken from each cluster, and
    TracksExpectedEnergyDeposit = their sum;
  - neutral: the model's p4, the fractional cluster weights, and the cluster
    information of the highest-weight cluster, whose energy-valued entries are
    scaled by the particle's share of that cluster;
  - both: cluster links ordered by weight (the main cluster first), and the
    model class and score as PFMLClassId and PFMLScore.
Clusters outside the acceptance pass through as neutral FlowElements, as in
classical particle flow (PFMLClassId -1).
*/
class PFMLTool : public extends<AthAlgTool, IPFBaseTool> {

public:
  using base_class::base_class;

  virtual StatusCode initialize() override;
  virtual StatusCode processPFlowData(const EventContext& ctx, PFData& thePFData) const override;

private:
  /** One FlowElement from a model particle; `clusterRows` maps the particle's
      cluster indices (rows sent to the model) to input cluster indices */
  void fillModelFlowElement(const EventContext& ctx, xAOD::FlowElement& flowElement,
                            const PFMLOutput::Particle& particle, const PFData& thePFData,
                            const std::vector<std::size_t>& clusterRows,
                            const std::vector<float>& emProbability) const;

  /** A neutral FlowElement for an input cluster the model did not see */
  void fillPassThroughFlowElement(const EventContext& ctx, xAOD::FlowElement& flowElement,
                                  const xAOD::CaloClusterContainer& inputClusters, std::size_t row) const;

  /** Link to the LC-calibrated sister of an input cluster where there is one,
      as on classical FlowElements, else to the cluster itself */
  static ElementLink<xAOD::IParticleContainer> clusterLink(const EventContext& ctx,
                                                           const xAOD::CaloClusterContainer& inputClusters,
                                                           std::size_t row);

  Gaudi::Property<float> m_clusterEtaAbsMax{this, "ClusterEtaAbsMax", 3.0f,
    "Clusters with |eta| above this (the model's training acceptance; 3.0 for GLOW) pass through"};

  ToolHandle<AthInfer::IAthInferenceTool> m_PFTritonTool{this, "TritonTool", "AthInfer::TritonTool",
    "Triton client for the model"};

};

#endif
