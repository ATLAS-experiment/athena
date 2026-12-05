/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#include "EgammaTrackMatchBuilder.h"

#include "egammaRecEvent/egammaRec.h"
#include "egammaRecEvent/egammaRecContainer.h"

#include "xAODCaloEvent/CaloCluster.h"
#include "xAODEgamma/EgammaxAODHelpers.h"
#include "xAODTracking/TrackParticle.h"
#include "xAODTracking/TrackParticleContainer.h"

#include "FourMomUtils/P4Helpers.h"
#include "egammaUtils/CandidateMatchHelpers.h"

#include "GaudiKernel/EventContext.h"
#include "StoreGate/ReadHandle.h"

#include <algorithm>
#include <cmath>

using xAOD::EgammaHelpers::summaryValueInt;

namespace ActsTrk {


StatusCode
EgammaTrackMatchBuilder::initialize()
{
  ATH_CHECK(m_trackParticlesKey.initialize());
  ATH_CHECK(m_actsTrackLinkKey.initialize());
  ATH_CHECK(m_extrapolationTool.retrieve());

  // set things up for the sorting
  m_sorter = TrackMatchSorter(m_distanceForScore);
  m_deltaEtaWeight = 1.0 / m_deltaEtaResolution;
  m_deltaPhiWeight = 1.0 / m_deltaPhiResolution;
  m_deltaPhiRescaleWeight = 1.0 / m_deltaPhiRescaleResolution;

  return StatusCode::SUCCESS;
}

StatusCode
EgammaTrackMatchBuilder::executeRec(const EventContext& ctx,
                                    EgammaRecContainer* egammas) const
{
  // protection against bad pointers
  if (egammas == nullptr) {
    return StatusCode::SUCCESS;
  }
  // retrieve the trackparticle container
  SG::ReadHandle<xAOD::TrackParticleContainer> trackParticles(m_trackParticlesKey, ctx);
  ATH_CHECK(trackParticles.isValid());

  const Acts::GeometryContext gctx = m_extrapolationTool->geometryContext(ctx);
  // Loop over calling the trackExecute method
  for (std::size_t i = 0; i < egammas->size(); ++i) {
    egammaRec* eg = (*egammas)[i];
    if (eg == nullptr) {
      ATH_MSG_WARNING("egamma candidate " << i << " of " << egammas->size()
                      << " is missing (null egammaRec): not matched to tracks");
      continue;
    }
    ATH_CHECK(trackExecute(ctx, gctx, *eg, *trackParticles));
  }
  return StatusCode::SUCCESS;
}

StatusCode
EgammaTrackMatchBuilder::trackExecute(const EventContext& ctx,
                                      const Acts::GeometryContext& gctx,
                                      egammaRec& eg,
                                      const xAOD::TrackParticleContainer& tracks) const
{
  // retrieve corresponding cluster
  const xAOD::CaloCluster* cluster = eg.caloCluster();
  // check if the cluster is sane
  if (cluster == nullptr) {
    ATH_MSG_WARNING("egamma candidate without calorimeter cluster: not matched to tracks");
    return StatusCode::SUCCESS;
  }
  if (cluster->e() == 0.0) {
    ATH_MSG_WARNING("egamma cluster with zero energy (eta " << cluster->eta() << ", phi "
                    << cluster->phi() << "): not matched to tracks");
    return StatusCode::SUCCESS;
  }

  // Loop over tracks and fill TrackMatch vector
  std::vector<TrackMatch> trkMatches;
  for (std::size_t trackNumber = 0; trackNumber < tracks.size(); ++trackNumber) {
    const xAOD::TrackParticle& track = *tracks[trackNumber];
    if (isCandidateMatch(gctx, *cluster, track)) {
      inBroadWindow(ctx, trkMatches, *cluster, trackNumber, track);
    }
  }

  if (!trkMatches.empty()) {
    // sort the track matches
    std::sort(trkMatches.begin(), trkMatches.end(), m_sorter);
    // set the matching values
    TrackMatch bestTrkMatch = trkMatches.at(0);
    eg.setDeltaEta(bestTrkMatch.deltaEta);
    eg.setDeltaPhi(bestTrkMatch.deltaPhi);
    eg.setDeltaPhiRescaled(bestTrkMatch.deltaPhiRescaled);
    eg.setDeltaPhiLast(bestTrkMatch.deltaPhiLast);

    // set the element Links
    using EL = ElementLink<xAOD::TrackParticleContainer>;
    std::vector<EL> trackParticleLinks;
    trackParticleLinks.reserve(trkMatches.size());
    const std::string key = EL(tracks, 0, ctx).dataID();
    for (const TrackMatch& m : trkMatches) {
      ATH_MSG_DEBUG("Match  dR: " << m.dR << " second  dR: " << m.seconddR
                                  << " hasPix: " << m.hasPix
                                  << " hitsScore: " << m.hitsScore);
      if (key.empty()) {
        trackParticleLinks.emplace_back(tracks, m.trackNumber, ctx);
      } else {
        trackParticleLinks.emplace_back(key, m.trackNumber, ctx);
      }
    }
    eg.setTrackParticles(trackParticleLinks);
  }
  return StatusCode::SUCCESS;
}

bool
EgammaTrackMatchBuilder::extrapolate(const EventContext& ctx,
                                     const xAOD::CaloCluster& cluster,
                                     const xAOD::TrackParticle& track,
                                     const std::vector<CaloSampling::CaloSample>& samplings,
                                     EgammaExtrapolationTools::ExtrapolateFrom from,
                                     std::array<double, 4>& deltaEta,
                                     std::array<double, 4>& deltaPhi) const
{
  const std::optional<EgammaExtrapolationTools::CaloMatch> match =
    m_extrapolationTool->matchAtCalo(ctx, cluster, track, samplings, from);
  if (!match) {
    return false;
  }
  for (std::size_t i = 0; i < match->size(); ++i) {
    if ((*match)[i]) {
      deltaEta[i] = (*match)[i]->deltaEta;
      deltaPhi[i] = (*match)[i]->deltaPhi;
    }
  }
  return true;
}

bool
EgammaTrackMatchBuilder::inBroadWindow(const EventContext& ctx,
                                       std::vector<TrackMatch>& trackMatches,
                                       const xAOD::CaloCluster& cluster,
                                       int trackNumber,
                                       const xAOD::TrackParticle& track) const
{
  using From = EgammaExtrapolationTools::ExtrapolateFrom;

  // Samplings in which the track is compared with the cluster (barrel, endcap or forward).
  const std::vector<CaloSampling::CaloSample> samplings =
    EgammaExtrapolationTools::clusterSamplings(cluster);

  /*
   * Try both from perigee
   * and from perigee Rescale.
   *
   * We need anyhow both to be there at the end.
   */
  std::array<double, 4> deltaEta = s_noMatch;
  std::array<double, 4> deltaPhi = s_noMatch;
  if (!extrapolate(ctx, cluster, track, samplings, From::Perigee, deltaEta, deltaPhi)) {
    return false;
  }

  std::array<double, 4> deltaEtaRescaled = s_noMatch;
  std::array<double, 4> deltaPhiRescaled = s_noMatch;
  if (!extrapolate(ctx, cluster, track, samplings, From::PerigeeRescaled, deltaEtaRescaled, deltaPhiRescaled)) {
    return false;
  }

  const double deltaPhiRescale = deltaPhiRescaled[2];
  /*
   * Sanity check for very far away matches
   * The assumption is when we rescale we should be in the
   * correct neighborhood for a valid track-cluster pair.
   */
  if (std::abs(deltaPhiRescaled[2]) > m_MaxDeltaPhiRescale) {
    ATH_MSG_DEBUG("DeltaPhiRescaled above maximum: "
                  << deltaPhiRescaled[2] << " (max: " << m_MaxDeltaPhiRescale
                  << ")");
    return false;
  }
  /*
   * Try to match : First standard way.
   * If this fails and the cluster Et is larger than the track Pt
   * it might get matched only under the rescaled assumption that
   * should be less sensitive to radiative losses.
   */
  if (std::abs(deltaEta[2]) < m_narrowDeltaEta && deltaPhi[2] < m_narrowDeltaPhi &&
      deltaPhi[2] > -m_narrowDeltaPhiBrem) {
    ATH_MSG_DEBUG("Matched with Perigee");
  } else if (m_SecondPassRescale && cluster.et() > track.pt() &&
             std::abs(deltaEtaRescaled[2]) < m_narrowDeltaEta &&
             deltaPhiRescaled[2] < m_narrowDeltaPhiRescale &&
             deltaPhiRescaled[2] > -m_narrowDeltaPhiRescaleBrem) {
    ATH_MSG_DEBUG("Not Perigee but matched with Rescale");
  } else {
    ATH_MSG_DEBUG("Normal matched Failed deltaPhi/deltaEta "
                  << deltaPhi[2] << " / " << deltaEta[2]);
    ATH_MSG_DEBUG("Rescaled matched Failed deltaPhi/deltaEta "
                  << deltaPhiRescaled[2] << " / " << deltaEtaRescaled[2]);
    return false;
  }

  // Always the deltaPhiLast will be from the last measurement
  std::array<double, 4> deltaEtaFromLast = s_noMatch;
  std::array<double, 4> deltaPhiFromLast = s_noMatch;
  if (!extrapolate(ctx, cluster, track, samplings, From::LastMeasurement, deltaEtaFromLast, deltaPhiFromLast)) {
    ATH_MSG_DEBUG("Extrapolation from last measurement failed");
    return false;
  }
  const double deltaPhiLast = deltaPhiFromLast[2];
  ATH_MSG_DEBUG("Rescale dPhi " << deltaPhiRescale);
  ATH_MSG_DEBUG("dPhi Last measurement " << deltaPhiLast);
  /*
   * Done with extrapolation
   * Lets do the matching logic
   */
  TrackMatch trkmatch{};
  // Add the matching variable to the TrackMAtch
  trkmatch.deltaEta = deltaEta;
  trkmatch.deltaPhi = deltaPhi;
  trkmatch.deltaPhiRescaled = deltaPhiRescaled;
  trkmatch.deltaPhiLast = deltaPhiLast;

  // Variables used for the sorting. Note both dPhi's will be used.
  trkmatch.trackNumber = trackNumber;
  if (m_useRescaleMetric) {
    trkmatch.dR = std::hypot(m_deltaEtaWeight * deltaEta[2], 
                              m_deltaPhiRescaleWeight * deltaPhiRescale);
    trkmatch.seconddR = std::hypot(m_deltaEtaWeight * deltaEta[2],
                                   m_deltaPhiWeight * deltaPhi[2]);
  } else {
    trkmatch.dR = std::hypot(m_deltaEtaWeight * deltaEta[2], 
                             m_deltaPhiWeight * deltaPhi[2]);
    trkmatch.seconddR = std::hypot(m_deltaEtaWeight * deltaEta[2], 
                                   m_deltaPhiRescaleWeight * deltaPhiRescale);
  }
  ATH_MSG_DEBUG(" DR " << trkmatch.dR << " deltaPhi " << deltaPhi[2]
                       << " deltaEta " << deltaEta[2]);
  /*
   * The first thing is
   * Prefer pixel over SCT only
   */
  // Check number of pixel hits
  int nPixel = summaryValueInt(track, xAOD::numberOfPixelDeadSensors, 0);
  nPixel += summaryValueInt(track, xAOD::numberOfPixelHits, 0);
  trkmatch.hasPix = (nPixel > 0);

  /*
   * Seconday hitsScore score based on hits to be used
   * for track that are very close
   * to each other at the calo i.e similar dR with cluster,
   * pick the longest possible one
   */
  trkmatch.hitsScore = 0;
  if (m_useScoring) {
    // Check the 2 innermost layers
    const int nInnerMost = summaryValueInt(track, xAOD::numberOfInnermostPixelLayerHits, 0);
    const int expectInnermostPixelLayerHit = summaryValueInt(track, xAOD::expectInnermostPixelLayerHit, 0);
    const int nNextToInnerMost = summaryValueInt(track, xAOD::numberOfNextToInnermostPixelLayerHits, 0);
    const int expectNextToInnermostPixelLayerHit = summaryValueInt(track, xAOD::expectNextToInnermostPixelLayerHit, 0);

    // Secondary score , find the longest track possible,
    // i.e the one with the most inner hists  in the pixel
    // npixel*5
    trkmatch.hitsScore += (nPixel * 5);
    // Extra points for NextToInnermost
    if (!expectNextToInnermostPixelLayerHit || nNextToInnerMost > 0) {
      trkmatch.hitsScore += 5;
    }
    // Extra points for Innermost
    if (!expectInnermostPixelLayerHit || nInnerMost > 0) {
      trkmatch.hitsScore += 10;
    }
  }
  ATH_MSG_DEBUG("hasPix : " << trkmatch.hasPix
                            << " hitsScore : " << trkmatch.hitsScore);

  trackMatches.push_back(trkmatch);
  return true;
}

bool
EgammaTrackMatchBuilder::isCandidateMatch(const Acts::GeometryContext& gctx,
                                          const xAOD::CaloCluster& cluster,
                                          const xAOD::TrackParticle& track) const
{
  // loose cluster-track matching
  if (!m_useCandidateMatch) {
    return true;
  }

  // Tracking: parameters of the ACTS track at its perigee
  const std::optional<Acts::BoundTrackParameters> perigee =
    EgammaExtrapolationTools::perigeeParameters(track);
  if (!perigee) {
    ATH_MSG_WARNING("Track particle " << track.index() << " of " << m_trackParticlesKey.key()
                    << " has no link to its ACTS track: not matched to the egamma cluster");
    return false;
  }
  const Acts::Vector3 perigeePosition = perigee->position(gctx);
  const double trkPhi = perigee->phi();
  const double trkEta = perigee->direction().eta();
  const double r_perigee = perigeePosition.perp();
  // Cluster variables
  const double clusterEta = cluster.eta();
  const bool isEndCap = !xAOD::EgammaHelpers::isBarrel(&cluster);
  const double Et = cluster.e() / std::cosh(trkEta);
  const double clusterPhi = cluster.phi();

  // Avoid clusters with |eta| > 10 or Et less than 10 MeV
  if (std::abs(clusterEta) > 10.0 || Et < 10) {
    return false;
  }
  // Calculate the eta/phi of the cluster as would be seen from the perigee
  // position of the Track
  const Amg::Vector3D XYZClusterWrtTrackPerigee =
    CandidateMatchHelpers::approxXYZwrtPoint(cluster, perigeePosition, isEndCap);

  const double clusterEtaCorrected = XYZClusterWrtTrackPerigee.eta();
  // check eta match . Both metrics need to fail in order to disgard the track
  if ((std::abs(clusterEta - trkEta) > 2. * m_broadDeltaEta) &&
      (std::abs(clusterEtaCorrected - trkEta) > 2. * m_broadDeltaEta)) {
    ATH_MSG_DEBUG(" Fails broad window eta match (track eta, cluster eta, "
                  "cluster eta corrected): ( "
                  << trkEta << ", " << clusterEta << ", " << clusterEtaCorrected
                  << ")");
    return false;
  }
  // Calculate the possible rotation of the track
  // Once assuming the cluster Et being the better estimate (e.g big brem)
  const double phiRotRescaled = CandidateMatchHelpers::PhiROT(
    Et, trkEta, track.charge(), r_perigee, isEndCap);
  // And also assuming the track Pt being correct
  const double phiRotTrack = CandidateMatchHelpers::PhiROT(
    track.pt(), trkEta, track.charge(), r_perigee, isEndCap);
  //
  const double clusterPhiCorrected = XYZClusterWrtTrackPerigee.phi();
  // deltaPhi between the track and the cluster
  const double deltaPhiStd = P4Helpers::deltaPhi(clusterPhiCorrected, trkPhi);
  // deltaPhi between the track and the cluster accounting for rotation assuming
  // cluster Et is a better estimator
  const double trkPhiRescaled = P4Helpers::deltaPhi(trkPhi, phiRotRescaled);
  const double deltaPhiRescaled =
    P4Helpers::deltaPhi(clusterPhiCorrected, trkPhiRescaled);
  // deltaPhi between the track and the cluster accounting for rotation
  const double trkPhiCorrTrack = P4Helpers::deltaPhi(trkPhi, phiRotTrack);
  const double deltaPhiTrack =
    P4Helpers::deltaPhi(clusterPhiCorrected, trkPhiCorrTrack);

  // It has to fail all phi metrics in order to be disgarded
  if ((std::abs(deltaPhiRescaled) > 2. * m_broadDeltaPhi) &&
      (std::abs(deltaPhiTrack) > 2. * m_broadDeltaPhi) &&
      (std::abs(deltaPhiStd) > 2. * m_broadDeltaPhi)) {

    ATH_MSG_DEBUG(
      "FAILS broad window phi match (track phi, phirotCluster , phiRotTrack , "
      << "cluster phi corrected, cluster phi): ( " << trkPhi << ", "
      << phiRotRescaled << ", " << phiRotTrack << ", " << clusterPhiCorrected
      << ", " << clusterPhi << ")");

    return false;
  }
  // if not false returned we end up here
  return true;
}

bool
EgammaTrackMatchBuilder::TrackMatchSorter::operator()(
  const EgammaTrackMatchBuilder::TrackMatch& match1,
  const EgammaTrackMatchBuilder::TrackMatch& match2) const
{
  if (match1.hasPix != match2.hasPix) { // prefer pixels first
    return match1.hasPix;
  }
  // sqrt(0.025**2)*sqrt(2)/sqrt(12) ~ 0.01
  if (std::abs(match1.dR - match2.dR) < m_distance) {

    if (std::abs(match1.seconddR - match2.seconddR) >
        m_distance) { // Can the second distance separate them?
      return match1.seconddR < match2.seconddR;
    }
    if ((match1.hitsScore != match2.hitsScore)) { // use the one with more pixel
      return match1.hitsScore > match2.hitsScore;
    }
  }
  // closest DR
  return match1.dR < match2.dR;
}

} // namespace ActsTrk
