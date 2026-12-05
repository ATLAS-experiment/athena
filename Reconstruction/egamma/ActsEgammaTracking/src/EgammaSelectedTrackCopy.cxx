/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#include "EgammaSelectedTrackCopy.h"
//
#include "CaloDetDescr/CaloDetDescrManager.h"
#include "FourMomUtils/P4Helpers.h"
#include "GaudiKernel/EventContext.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"
#include "egammaUtils/CandidateMatchHelpers.h"
#include "xAODCaloEvent/CaloCluster.h"
#include "xAODCaloEvent/CaloClusterContainer.h"
#include "xAODEgamma/EgammaxAODHelpers.h"
#include "xAODTracking/TrackParticle.h"
#include "xAODTracking/TrackParticleContainer.h"
// std includes
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace ActsTrk {

EgammaSelectedTrackCopy::EgammaSelectedTrackCopy(const std::string& name,
                                                 ISvcLocator* pSvcLocator)
  : AthReentrantAlgorithm(name, pSvcLocator)
{}

StatusCode
EgammaSelectedTrackCopy::initialize()
{
  ATH_CHECK(m_trackParticleContainerKey.initialize());
  ATH_CHECK(m_actsTrackLinkKey.initialize());
  ATH_CHECK(m_clusterContainerKey.initialize());
  ATH_CHECK(m_forwardClusterContainerKey.initialize(m_doForwardTracks));
  ATH_CHECK(m_trackParticleTimeDecorKey.initialize(!m_trackParticleTimeDecorKey.empty()));
  ATH_CHECK(m_OutputTrkPartContainerKey.initialize());
  ATH_CHECK(m_egammaCaloClusterSelector.retrieve());
  ATH_CHECK(m_caloDetDescrMgrKey.initialize());
  ATH_CHECK(m_extrapolationTool.retrieve());

  return StatusCode::SUCCESS;
}

StatusCode
EgammaSelectedTrackCopy::finalize()
{
  ATH_MSG_INFO("===> ACTS egamma Selected Tracks Statistics ======");
  ATH_MSG_INFO("--- All Central Clusters: " << m_AllClusters);
  ATH_MSG_INFO("--- Selected Central Clusters: " << m_SelectedClusters);
  ATH_MSG_INFO("--- All Tracks: " << m_AllTracks);
  ATH_MSG_INFO("--- Selected Central Tracks: " << m_SelectedTracks);
  if (m_doForwardTracks) {
    ATH_MSG_INFO("--- All Forward Clusters: " << m_AllForwardClusters);
    ATH_MSG_INFO("--- Selected Forward Tracks: " << m_SelectedForwardTracks);
  }
  ATH_MSG_INFO("<=================================================");

  return StatusCode::SUCCESS;
}

StatusCode
EgammaSelectedTrackCopy::execute(const EventContext& ctx) const
{
  SG::ReadHandle<xAOD::CaloClusterContainer> clusters = SG::makeHandle(m_clusterContainerKey, ctx);
  ATH_CHECK(clusters.isValid());
  m_AllClusters += clusters->size();

  SG::ReadHandle<xAOD::CaloClusterContainer> forwardClusters;
  if (m_doForwardTracks) {
    forwardClusters = SG::makeHandle(m_forwardClusterContainerKey, ctx);
    ATH_CHECK(forwardClusters.isValid());
    m_AllForwardClusters += forwardClusters->size();
  }

  SG::ReadHandle<xAOD::TrackParticleContainer> trackParticles = SG::makeHandle(m_trackParticleContainerKey, ctx);
  ATH_CHECK(trackParticles.isValid());
  m_AllTracks += trackParticles->size();

  // Here it just needs to be a view copy , i.e the collection of selected
  // trackParticles we create does not really own its elements.
  using output_collection_t = ConstDataVector<xAOD::TrackParticleContainer>;
  SG::WriteHandle<output_collection_t> outputTrkPartContainer = SG::makeHandle(m_OutputTrkPartContainerKey, ctx);
  auto viewCopy = std::make_unique<output_collection_t>(SG::VIEW_ELEMENTS);

  SG::ReadCondHandle<CaloDetDescrManager> caloDetDescrMgrHandle = SG::makeHandle(m_caloDetDescrMgrKey, ctx);
  ATH_CHECK(caloDetDescrMgrHandle.isValid());
  const CaloDetDescrManager& caloDD = **caloDetDescrMgrHandle;

  // Check which clusters to seed on.
  std::vector<const xAOD::CaloCluster*> passingClusters;
  passingClusters.reserve(clusters->size());
  for (const xAOD::CaloCluster* cluster : *clusters) {
    if (m_egammaCaloClusterSelector->passSelection(cluster, caloDD)) {
      passingClusters.push_back(cluster);
    }
  }
  m_SelectedClusters += passingClusters.size();

  auto selectedTracks = m_SelectedTracks.buffer();
  auto selectedForwardTracks = m_SelectedForwardTracks.buffer();

  const Acts::GeometryContext gctx = m_extrapolationTool->geometryContext(ctx);
  for (const xAOD::TrackParticle* track : *trackParticles) {
    // Track parameters at the perigee, from the ACTS track.
    const std::optional<Acts::BoundTrackParameters> perigee =
      EgammaExtrapolationTools::perigeeParameters(*track);
    if (!perigee) {
      ATH_MSG_WARNING("Track particle " << track->index() << " of " << m_trackParticleContainerKey.key()
                      << " has no link to its ACTS track: not selected for the GSF refit");
      continue;
    }
    const Acts::Vector3 perigeePosition = perigee->position(gctx);

    // Check if the track is selected for a central electron due to a central cluster.
    bool selected = false;
    for (const xAOD::CaloCluster* cluster : passingClusters) {
      if (selectTrack(ctx, *cluster, *track, *perigee, perigeePosition)) {
        viewCopy->push_back(track);
        ++selectedTracks;
        selected = true;
        break;
      }
    }

    // Check if the track is selected for a forward electron due to a forward cluster
    // (a track already selected is not added twice).
    if (selected || !m_doForwardTracks) {
      continue;
    }
    for (const xAOD::CaloCluster* cluster : *forwardClusters) {
      if (selectTrack(ctx, *cluster, *track, *perigee, perigeePosition)) {
        viewCopy->push_back(track);
        ++selectedForwardTracks;
        break;
      }
    }
  }

  ATH_CHECK(outputTrkPartContainer.record(std::move(viewCopy)));

  return StatusCode::SUCCESS;
}

bool
EgammaSelectedTrackCopy::selectTrack(const EventContext& ctx,
                                     const xAOD::CaloCluster& cluster,
                                     const xAOD::TrackParticle& track,
                                     const Acts::BoundTrackParameters& perigee,
                                     const Acts::Vector3& perigeePosition) const
{
  // First we will see if it fails the quick match.
  // Then if it passed it will get 2 chances to be selected.
  // One if it matches from last measurement.
  // The second if it matched from Perigee rescales.
  return checkBroadCriteria(cluster, track, perigee, perigeePosition) &&
         matchWithExtrapolation(ctx, cluster, track);
}

bool
EgammaSelectedTrackCopy::matchWithExtrapolation(const EventContext& ctx,
                                                const xAOD::CaloCluster& cluster,
                                                const xAOD::TrackParticle& track) const
{
  using From = EgammaExtrapolationTools::ExtrapolateFrom;
  ATH_MSG_VERBOSE("Extrapolating track to calo cluster at position: "
                  << cluster.eta() << ", " << cluster.phi());

  // Samplings in which the track is compared with the cluster (barrel, endcap or forward).
  const std::vector<CaloSampling::CaloSample> samplings =
    EgammaExtrapolationTools::clusterSamplings(cluster);

  // Extrapolate from last measurement to the EM samplings, match in the second sampling.
  // Since this is before brem fit last measurement is OK.
  const auto fromLast = m_extrapolationTool->matchAtCalo(ctx, cluster, track, samplings, From::LastMeasurement);
  if (!fromLast || !(*fromLast)[2]) {
    ATH_MSG_DEBUG("No match in the second sampling from last measurement");
    return false;
  }
  const EgammaExtrapolationTools::LayerMatch& last = *(*fromLast)[2];

  // Selection in narrow eta/phi window from last measurement.
  if (std::abs(last.deltaEta) < m_narrowDeltaEta &&
      last.deltaPhi < m_narrowDeltaPhi &&
      last.deltaPhi > -m_narrowDeltaPhiBrem) {
    ATH_MSG_DEBUG("Match from Last measurement is successful, deta=" << last.deltaEta
                  << " , dphi=" << last.deltaPhi);
    return true;
  }

  // Cases where:
  // - It passes deltaEta from last measurement (rescaling should not affect the eta side).
  // - and we have a cluster with higher Et.
  // Rescale up the track to account for radiative loses and retry.
  if (std::abs(last.deltaEta) >= m_narrowDeltaEta || cluster.et() <= track.pt()) {
    ATH_MSG_DEBUG("Match not successful, no rescale");
    return false;
  }
  const auto fromRescaled = m_extrapolationTool->matchAtCalo(ctx, cluster, track, samplings, From::PerigeeRescaled);
  if (!fromRescaled || !(*fromRescaled)[2]) {
    ATH_MSG_DEBUG("No match in the second sampling from rescaled perigee");
    return false;
  }
  const EgammaExtrapolationTools::LayerMatch& rescaled = *(*fromRescaled)[2];

  // Redo the check with rescale.
  if (std::abs(rescaled.deltaEta) < m_narrowDeltaEta &&
      rescaled.deltaPhi < m_narrowRescale &&
      rescaled.deltaPhi > -m_narrowRescaleBrem) {
    ATH_MSG_DEBUG("Match from Perigee Rescaled is successful, dphi=" << rescaled.deltaPhi);
    return true;
  }

  ATH_MSG_DEBUG("Match not successful");
  return false;
}

bool
EgammaSelectedTrackCopy::checkBroadCriteria(const xAOD::CaloCluster& cluster,
                                            const xAOD::TrackParticle& track,
                                            const Acts::BoundTrackParameters& perigee,
                                            const Acts::Vector3& perigeePosition) const
{
  // Get Perigee Parameters.
  const double trkPhi = perigee.phi();
  const double trkEta = perigee.direction().eta();
  const double perigeeR = perigeePosition.perp();

  // Get Cluster parameters.
  const double clusterEta = xAOD::EgammaHelpers::isFCAL(&cluster) ? cluster.eta() : cluster.etaBE(2);
  const bool isEndCap = !xAOD::EgammaHelpers::isBarrel(&cluster);

  // Cluster Et along the track direction.
  const double Et = cluster.e() / std::cosh(trkEta);

  ATH_MSG_VERBOSE("clusterEta: " << clusterEta);
  ATH_MSG_VERBOSE("track eta: " << trkEta);
  ATH_MSG_VERBOSE("Et: " << Et);
  ATH_MSG_VERBOSE("isEndCap: " << std::boolalpha << isEndCap);

  // A few sanity checks.
  if (std::abs(clusterEta) > 10.0 || std::abs(trkEta) > 10.0 || Et < 10.0) {
    ATH_MSG_DEBUG("FAILS sanity checks :  Track Eta : " << trkEta
                  << ", Cluster Eta " << clusterEta);
    return false;
  }

  // Calculate the eta/phi of the cluster as would be seen from the perigee
  // position of the Track.
  const Amg::Vector3D globalClusterPosWrtPerigee = CandidateMatchHelpers::approxXYZwrtPoint(
    cluster, perigeePosition, isEndCap);

  // Calculate the possible rotation of the track.
  // Once assuming the cluster Et being the better estimate (e.g big brem).
  const double phiRotRescaled = CandidateMatchHelpers::PhiROT(
    Et, trkEta, track.charge(), perigeeR, isEndCap);

  // And also assuming the track Pt being correct.
  const double phiRotTrack = CandidateMatchHelpers::PhiROT(
    track.pt(), trkEta, track.charge(), perigeeR, isEndCap);

  const double clusterPhiCorrected = globalClusterPosWrtPerigee.phi();

  // DeltaPhi between the track and the cluster.
  const double deltaPhiStd = P4Helpers::deltaPhi(clusterPhiCorrected, trkPhi);
  const bool failPhiStd = std::abs(deltaPhiStd) > m_broadDeltaPhi;

  // DeltaPhi between the track and the cluster accounting for rotation assuming
  // cluster Et is a better estimator.
  const double trkPhiRescaled = P4Helpers::deltaPhi(trkPhi, phiRotRescaled);
  const double deltaPhiRescaled = P4Helpers::deltaPhi(clusterPhiCorrected, trkPhiRescaled);
  const bool failPhiRescalded = std::abs(deltaPhiRescaled) > m_broadDeltaPhi;

  // DeltaPhi between the track and the cluster accounting for rotation.
  const double trkPhiCorrTrack = P4Helpers::deltaPhi(trkPhi, phiRotTrack);
  const double deltaPhiTrack = P4Helpers::deltaPhi(clusterPhiCorrected, trkPhiCorrTrack);
  const bool failPhiTrack = std::abs(deltaPhiTrack) > m_broadDeltaPhi;

  // Broad phi check.
  if (failPhiRescalded && failPhiTrack && failPhiStd) {
    ATH_MSG_DEBUG(
      "FAILS broad window phi match (track phi, phirotCluster , phiRotTrack , " <<
      "cluster phi corrected, cluster phi): ( " <<
      trkPhi << ", " <<
      phiRotRescaled << ", " <<
      phiRotTrack << ", " <<
      clusterPhiCorrected << ", " <<
      cluster.phi() << ")"
    );
    return false;
  }

  // Broad eta check.
  const double clusterEtaCorrected = globalClusterPosWrtPerigee.eta();
  const bool failEta = std::abs(cluster.eta() - trkEta) > m_broadDeltaEta;
  const bool failEtaCorrected = std::abs(clusterEtaCorrected - trkEta) > m_broadDeltaEta;

  if (failEta && failEtaCorrected) {
    ATH_MSG_DEBUG(
      "FAILS broad window eta match (track eta, cluster eta, cluster eta corrected): ( " <<
      trkEta << ", " <<
      cluster.eta() << ", " <<
      clusterEtaCorrected << " )"
    );
    return false;
  }

  return true;
}

} // namespace ActsTrk
