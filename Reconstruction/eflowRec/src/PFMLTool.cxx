/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PFMLTool.h"

#include "PFFlowElementClusterInfo.h"
#include "eflowCaloRegions.h"
#include "eflowRecTrack.h"

#include "AthContainers/Accessor.h"
#include "xAODCaloEvent/CaloCluster.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

namespace {
  // Calorimeter layers of the track extrapolation inputs TRACKS_<LAYER>_{ETA,PHI}
  constexpr std::array<std::pair<eflowCalo::LAYER, const char*>, 2> kLayers{{
    { eflowCalo::EMB1, "EMB1" }, { eflowCalo::EME1, "EME1" }
  }};

  const SG::Accessor<int> accClassId("PFMLClassId");
  const SG::Accessor<float> accScore("PFMLScore");
  const SG::Accessor<float> accExpectedEnergy("TracksExpectedEnergyDeposit");
  const SG::Accessor<float> accEMProbability("EM_PROBABILITY");
}

StatusCode PFMLTool::initialize() {
  ATH_CHECK(m_PFTritonTool.retrieve());
  return StatusCode::SUCCESS;
}

ElementLink<xAOD::IParticleContainer> PFMLTool::clusterLink(const EventContext& ctx,
                                                             const xAOD::CaloClusterContainer& inputClusters,
                                                             std::size_t row) {
  const ElementLink<xAOD::CaloClusterContainer>& sister = inputClusters[row]->getSisterClusterLink();
  if (sister.isValid()) return ElementLink<xAOD::IParticleContainer>(sister);
  return ElementLink<xAOD::IParticleContainer>(ElementLink<xAOD::CaloClusterContainer>(inputClusters, row, ctx));
}

StatusCode PFMLTool::processPFlowData(const EventContext& ctx, PFData& thePFData) const {

  if (!thePFData.inputClusters || !thePFData.chargedFlowElements || !thePFData.neutralFlowElements) {
    ATH_MSG_ERROR("PFData has no input clusters or no FlowElement output containers: PFMLTool runs in PFMLAlgorithm");
    return StatusCode::FAILURE;
  }
  const xAOD::CaloClusterContainer& inputClusters = *thePFData.inputClusters;

  // ---------- Tracks: all of PFData::tracks, in order -----------------------
  const std::size_t nTrack = thePFData.tracks.size();
  std::vector<float> trackPt, trackEta, trackPhi, trackD0, trackZ0;
  for (std::vector<float>* v : {&trackPt, &trackEta, &trackPhi, &trackD0, &trackZ0}) v->reserve(nTrack);
  std::array<std::vector<float>, kLayers.size()> layerEta, layerPhi;
  for (const eflowRecTrack* recTrack : thePFData.tracks) {
    const xAOD::TrackParticle* track = recTrack->getTrack();
    trackPt.push_back(track->pt() * 1e-3f);  // the model inputs are in GeV
    trackEta.push_back(track->eta());
    trackPhi.push_back(track->phi());
    trackD0.push_back(track->d0());
    trackZ0.push_back(track->z0());
    const eflowTrackCaloPoints& caloPoints = recTrack->getTrackCaloPoints();
    for (std::size_t iLayer = 0; iLayer < kLayers.size(); ++iLayer) {
      const eflowEtaPhiPosition position = caloPoints.getEtaPhiPos(kLayers[iLayer].first);
      layerEta[iLayer].push_back(position.getEta());
      layerPhi[iLayer].push_back(position.getPhiD());
    }
  }

  // ---------- Clusters: inside the acceptance to the model, others pass through
  std::vector<std::size_t> sentRows, passThroughRows;
  std::vector<float> topoE, topoPt, topoEta, topoPhi, topoNumCells, topoEMProbability, topoCenterMag, topoCenterLambda;
  for (std::size_t row = 0; row < inputClusters.size(); ++row) {
    const xAOD::CaloCluster* cluster = inputClusters[row];
    if (cluster->rawE() < 0. || std::abs(cluster->rawEta()) > m_clusterEtaAbsMax) {
      passThroughRows.push_back(row);
      continue;
    }
    double centerMag = 0., centerLambda = 0., emProbability = 0.;
    const ElementLink<xAOD::CaloClusterContainer>& sister = cluster->getSisterClusterLink();
    if (!cluster->retrieveMoment(xAOD::CaloCluster::CENTER_MAG, centerMag) ||
        !cluster->retrieveMoment(xAOD::CaloCluster::CENTER_LAMBDA, centerLambda) ||
        !sister.isValid() || !(*sister)->retrieveMoment(xAOD::CaloCluster::EM_PROBABILITY, emProbability)) {
      ATH_MSG_ERROR("Input cluster " << row << " lacks CENTER_MAG or CENTER_LAMBDA, or EM_PROBABILITY on its "
                    "LC-calibrated sister cluster: the model needs them");
      return StatusCode::FAILURE;
    }
    sentRows.push_back(row);
    topoE.push_back(cluster->rawE() * 1e-3f);  // GeV
    topoPt.push_back(cluster->p4(xAOD::CaloCluster::UNCALIBRATED).Pt() * 1e-3f);
    topoEta.push_back(cluster->rawEta());
    topoPhi.push_back(cluster->rawPhi());
    topoNumCells.push_back(static_cast<float>(cluster->size()));
    topoEMProbability.push_back(static_cast<float>(emProbability));
    topoCenterMag.push_back(static_cast<float>(centerMag));
    topoCenterLambda.push_back(static_cast<float>(centerLambda));
  }
  const std::size_t nCluster = sentRows.size();

  // ---------- Inference, if there is anything to send ------------------------
  if (nTrack + nCluster > 0) {
    AthInfer::InputDataMap inputData;
    const auto addTrackInput = [&](const std::string& name, std::vector<float>&& v) {
      inputData[name] = std::make_pair(std::vector<int64_t>{static_cast<int64_t>(nTrack), 1}, std::move(v));
    };
    const auto addClusterInput = [&](const std::string& name, std::vector<float>&& v) {
      inputData[name] = std::make_pair(std::vector<int64_t>{static_cast<int64_t>(nCluster), 1}, std::move(v));
    };
    addTrackInput("TRACKS_PT", std::move(trackPt));
    addTrackInput("TRACKS_ETA", std::move(trackEta));
    addTrackInput("TRACKS_PHI", std::move(trackPhi));
    addTrackInput("TRACKS_D0", std::move(trackD0));
    addTrackInput("TRACKS_Z0", std::move(trackZ0));
    for (std::size_t iLayer = 0; iLayer < kLayers.size(); ++iLayer) {
      addTrackInput(std::string("TRACKS_") + kLayers[iLayer].second + "_ETA", std::move(layerEta[iLayer]));
      addTrackInput(std::string("TRACKS_") + kLayers[iLayer].second + "_PHI", std::move(layerPhi[iLayer]));
    }
    addClusterInput("TOPOCLUSTERS_E", std::move(topoE));
    addClusterInput("TOPOCLUSTERS_PT", std::move(topoPt));
    addClusterInput("TOPOCLUSTERS_ETA", std::move(topoEta));
    addClusterInput("TOPOCLUSTERS_PHI", std::move(topoPhi));
    addClusterInput("TOPOCLUSTERS_NUM_CELLS", std::move(topoNumCells));
    addClusterInput("TOPOCLUSTERS_EM_PROBABILITY", std::vector<float>(topoEMProbability));
    addClusterInput("TOPOCLUSTERS_CENTER_MAG", std::move(topoCenterMag));
    addClusterInput("TOPOCLUSTERS_CENTER_LAMBDA", std::move(topoCenterLambda));

    // The shapes registered here are placeholders: the Triton client fills the
    // data vectors but not the shapes, so PFMLOutput::parse uses the vector
    // lengths. Index tensors are int64 (AthInfer::DataVariant holds float,
    // int64 and uint8 vectors).
    AthInfer::OutputDataMap outputData;
    outputData[PFMLOutput::kP4] = std::make_pair(std::vector<int64_t>{0, 4}, std::vector<float>{});
    outputData[PFMLOutput::kClass] = std::make_pair(std::vector<int64_t>{0}, std::vector<int64_t>{});
    outputData[PFMLOutput::kScore] = std::make_pair(std::vector<int64_t>{0}, std::vector<float>{});
    outputData[PFMLOutput::kTrackEdges] = std::make_pair(std::vector<int64_t>{0, 2}, std::vector<int64_t>{});
    outputData[PFMLOutput::kClusterEdges] = std::make_pair(std::vector<int64_t>{0, 2}, std::vector<int64_t>{});
    outputData[PFMLOutput::kClusterWeight] = std::make_pair(std::vector<int64_t>{0}, std::vector<float>{});

    ATH_CHECK(m_PFTritonTool->inference(inputData, outputData));

    std::vector<PFMLOutput::Particle> particles;
    const std::string violation = PFMLOutput::parse(
      std::get<std::vector<float> >(outputData.at(PFMLOutput::kP4).second),
      std::get<std::vector<int64_t> >(outputData.at(PFMLOutput::kClass).second),
      std::get<std::vector<float> >(outputData.at(PFMLOutput::kScore).second),
      std::get<std::vector<int64_t> >(outputData.at(PFMLOutput::kTrackEdges).second),
      std::get<std::vector<int64_t> >(outputData.at(PFMLOutput::kClusterEdges).second),
      std::get<std::vector<float> >(outputData.at(PFMLOutput::kClusterWeight).second),
      nTrack, nCluster, particles);
    if (!violation.empty()) {
      ATH_MSG_ERROR("Model output violates the PFML output contract: " << violation);
      return StatusCode::FAILURE;
    }

    for (const PFMLOutput::Particle& particle : particles) {
      xAOD::FlowElementContainer& container =
        particle.tracks.empty() ? *thePFData.neutralFlowElements : *thePFData.chargedFlowElements;
      xAOD::FlowElement* flowElement = new xAOD::FlowElement();
      container.push_back(flowElement);
      fillModelFlowElement(ctx, *flowElement, particle, thePFData, sentRows, topoEMProbability);
    }
    ATH_MSG_DEBUG("Model returned " << particles.size() << " particles for " << nTrack << " tracks and "
                  << nCluster << " clusters");
  }

  // ---------- Clusters outside the acceptance: neutral FlowElements ----------
  for (std::size_t row : passThroughRows) {
    xAOD::FlowElement* flowElement = new xAOD::FlowElement();
    thePFData.neutralFlowElements->push_back(flowElement);
    fillPassThroughFlowElement(ctx, *flowElement, inputClusters, row);
  }

  return StatusCode::SUCCESS;
}

void PFMLTool::fillModelFlowElement(const EventContext& ctx, xAOD::FlowElement& flowElement,
                                    const PFMLOutput::Particle& particle, const PFData& thePFData,
                                    const std::vector<std::size_t>& clusterRows,
                                    const std::vector<float>& emProbability) const {
  const xAOD::CaloClusterContainer& inputClusters = *thePFData.inputClusters;
  const bool charged = !particle.tracks.empty();
  flowElement.setSignalType(charged ? xAOD::FlowElement::ChargedPFlow : xAOD::FlowElement::NeutralPFlow);
  // The output contract has pt and mass in MeV (PFMLOutput.h): no conversion
  flowElement.setP4(particle.pt, particle.eta, particle.phi, particle.mass);
  accClassId(flowElement) = static_cast<int>(particle.classId);
  accScore(flowElement) = particle.score;

  // Tracks; the charge is their sum (usually one track, pairs can give more)
  std::vector<ElementLink<xAOD::IParticleContainer> > trackLinks;
  float charge = 0.f;
  for (std::size_t iTrack : particle.tracks) {
    const eflowRecTrack* recTrack = thePFData.tracks[iTrack];
    trackLinks.emplace_back(recTrack->getTrackElemLink());
    charge += recTrack->getTrack()->charge();
  }
  flowElement.setChargedObjectLinks(trackLinks);
  flowElement.setCharge(charge);

  // Clusters, highest weight first. Charged: the weight is the EM-scale energy
  // taken from the cluster (the subtracted energy on classical charged
  // FlowElements). Neutral: the fraction of the cluster's energy.
  std::vector<std::pair<float, std::size_t> > weighted;  // (weight, index into clusterRows)
  float expectedEnergy = 0.f;
  for (const auto& [iCluster, fraction] : particle.clusters) {
    const float energy = fraction * static_cast<float>(inputClusters[clusterRows[iCluster]]->rawE());
    weighted.emplace_back(charged ? energy : fraction, iCluster);
    expectedEnergy += energy;
  }
  std::stable_sort(weighted.begin(), weighted.end(),
                   [](const auto& a, const auto& b) { return a.first > b.first; });
  std::vector<ElementLink<xAOD::IParticleContainer> > clusterLinks;
  std::vector<float> clusterWeights;
  for (const auto& [weight, iCluster] : weighted) {
    clusterLinks.push_back(clusterLink(ctx, inputClusters, clusterRows[iCluster]));
    clusterWeights.push_back(weight);
  }
  flowElement.setOtherObjectLinks(clusterLinks, clusterWeights);

  if (charged) {
    accExpectedEnergy(flowElement) = expectedEnergy;
  } else if (!weighted.empty()) {
    // The main cluster's information, its energies scaled by this particle's share
    const std::size_t iMain = weighted.front().second;
    PFFlowElementClusterInfo::addNeutralClusterInformation(flowElement, *inputClusters[clusterRows[iMain]],
                                                           false, weighted.front().first);
    accEMProbability(flowElement) = emProbability[iMain];
  }
}

void PFMLTool::fillPassThroughFlowElement(const EventContext& ctx, xAOD::FlowElement& flowElement,
                                          const xAOD::CaloClusterContainer& inputClusters, std::size_t row) const {
  const xAOD::CaloCluster* cluster = inputClusters[row];
  flowElement.setSignalType(xAOD::FlowElement::NeutralPFlow);
  flowElement.setCharge(0);
  // as classical neutral FlowElements: EM scale, a negative energy keeps its sign in pt
  flowElement.setP4(cluster->rawE() / std::cosh(cluster->rawEta()), cluster->rawEta(), cluster->rawPhi(),
                    cluster->rawM());
  flowElement.setOtherObjectLinks({clusterLink(ctx, inputClusters, row)}, {1.f});
  accClassId(flowElement) = -1;
  accScore(flowElement) = -1.f;
  PFFlowElementClusterInfo::addNeutralClusterInformation(flowElement, *cluster, false);
  double emProbability = 0.;
  const ElementLink<xAOD::CaloClusterContainer>& sister = cluster->getSisterClusterLink();
  if (sister.isValid() && (*sister)->retrieveMoment(xAOD::CaloCluster::EM_PROBABILITY, emProbability))
    accEMProbability(flowElement) = static_cast<float>(emProbability);
}
