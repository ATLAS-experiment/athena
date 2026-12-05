/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef ACTSEGAMMATRACKING_EGAMMATRACKMATCHBUILDER_H
#define ACTSEGAMMATRACKING_EGAMMATRACKMATCHBUILDER_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/EventContext.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadDecorHandleKey.h"
#include "StoreGate/ReadHandleKey.h"

#include "Acts/Geometry/GeometryContext.hpp"
#include "Acts/Utilities/ArrayHelpers.hpp"
#include "egammaInterfaces/IEMTrackMatchBuilder.h"
#include "egammaRecEvent/egammaRecContainer.h"
#include "xAODCaloEvent/CaloClusterFwd.h"
#include "xAODTracking/TrackParticleContainer.h"

#include "EgammaExtrapolationTools.h"

#include <array>
#include <vector>

namespace ActsTrk {

/**
  @class EgammaTrackMatchBuilder
  Track-cluster matching of the egamma candidates with ACTS: ACTS version of EMTrackMatchBuilder,
  used by egammaRecBuilder, electronSuperClusterBuilder and egammaForwardBuilder through
  IEMTrackMatchBuilder.

  Same selection, sorting and scoring as EMTrackMatchBuilder: for each cluster, the GSF tracks
  passing the broad window are extrapolated (ActsTrk::EgammaExtrapolationTools) from the perigee
  and from the perigee rescaled to the cluster energy, matched in the second sampling, and the
  matches are sorted (pixel hits first, then the distance, then the hit score). The deltaPhi from
  the last measurement is stored as well. The track parameters are those of the ACTS track of the
  track particle (decoration actsTrack).
  */
class EgammaTrackMatchBuilder final
  : public extends<AthAlgTool, IEMTrackMatchBuilder>
{
public:
  /** @brief Default constructor */
  using base_class::base_class;
  /** @brief Destructor */
  virtual ~EgammaTrackMatchBuilder() = default;

  /** @brief Gaudi algorithm hooks */
  virtual StatusCode initialize() override final;

  /** @brief execute method */
  virtual StatusCode executeRec(const EventContext& ctx,
                                EgammaRecContainer* egammas) const override final;

private:
  /** @brief Value of the deltaEta and deltaPhi in a sampling the track is not extrapolated to
   *         (the egammaRec default) */
  static constexpr double s_noMatchValue = -999.;
  static constexpr std::array<double, 4> s_noMatch = Acts::filledArray<double, 4>(s_noMatchValue);

  /** @brief A structure for keeping track match information */
  struct TrackMatch
  {
    bool hasPix{false};
    int trackNumber{-1};
    int hitsScore{0};
    double dR{0.};
    double seconddR{0.};
    double deltaPhiLast{0.};
    std::array<double, 4> deltaEta{};
    std::array<double, 4> deltaPhi{};
    std::array<double, 4> deltaPhiRescaled{};
  };

  /** @brief function object to sort track matches based on quality */
  class TrackMatchSorter
  {
  public:
    TrackMatchSorter(double distance = 0.0)
      : m_distance(distance){};
    bool operator()(const TrackMatch& match1, const TrackMatch& match2) const;

  private:
    double m_distance;
  };

  /** @brief Track matching of one egamma candidate */
  StatusCode trackExecute(const EventContext& ctx,
                          const Acts::GeometryContext& gctx,
                          egammaRec& eg,
                          const xAOD::TrackParticleContainer& tracks) const;

  /** @brief Compute for tracks passing the loose matching
    the distance between track extrapolated to 2nd sampling and cluster */
  bool inBroadWindow(const EventContext& ctx,
                     std::vector<TrackMatch>& trackMatches,
                     const xAOD::CaloCluster& cluster,
                     int trackNumber,
                     const xAOD::TrackParticle& track) const;

  /** @brief Loose track-cluster matching, from the perigee of the ACTS track */
  bool isCandidateMatch(const Acts::GeometryContext& gctx,
                        const xAOD::CaloCluster& cluster,
                        const xAOD::TrackParticle& track) const;

  /** @brief deltaEta and deltaPhi in the four EM samplings (unchanged where the track does not
   *         cross the sampling); false if the extrapolation fails */
  bool extrapolate(const EventContext& ctx,
                   const xAOD::CaloCluster& cluster,
                   const xAOD::TrackParticle& track,
                   const std::vector<CaloSampling::CaloSample>& samplings,
                   EgammaExtrapolationTools::ExtrapolateFrom from,
                   std::array<double, 4>& deltaEta,
                   std::array<double, 4>& deltaPhi) const;

  /** @brief Track extrapolation to the calorimeter */
  ToolHandle<EgammaExtrapolationTools> m_extrapolationTool{
    this,
    "ExtrapolationTool",
    "ActsTrk::EgammaExtrapolationTools",
    "Track extrapolation to the calorimeter"
  };

  /** @brief name of TrackParticle container in TDS*/
  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trackParticlesKey{
    this,
    "TrackParticlesName",
    "",
    "Name of the input track particle container"
  };

  /** @brief Link from the track particles to their ACTS tracks (data dependency) */
  SG::ReadDecorHandleKey<xAOD::TrackParticleContainer> m_actsTrackLinkKey{
    this,
    "ActsTrackLink",
    m_trackParticlesKey,
    "actsTrack",
    "Link from the input track particles to their ACTS tracks"
  };

  /** @brief broad cut on deltaEta*/
  Gaudi::Property<double> m_broadDeltaEta{ this,
                                           "broadDeltaEta",
                                           0.1,
                                           "Value of broad cut for delta eta" };

  /** @brief broad cut on deltaPhi*/
  Gaudi::Property<double> m_broadDeltaPhi{ this,
                                           "broadDeltaPhi",
                                           0.1,
                                           "Value of broad cut for delta phi" };

  /** @brief narrow cut on deltaEta*/
  Gaudi::Property<double> m_narrowDeltaEta{
    this,
    "narrowDeltaEta",
    0.05,
    "Value of narrow cut for delta eta"
  };

  /** @brief narrow cut on deltaPhi*/
  Gaudi::Property<double> m_narrowDeltaPhi{
    this,
    "narrowDeltaPhi",
    0.05,
    "Value of the narrowd cut for delta phi"
  };

  /** @brief narrow cut on deltaPhi for electrons*/
  Gaudi::Property<double> m_narrowDeltaPhiBrem{
    this,
    "narrowDeltaPhiBrem",
    0.1,
    "Value of the narrow cut for delta phi  Brem"
  };

  /** @brief narrow cut on deltaPhiRescale*/
  Gaudi::Property<double> m_narrowDeltaPhiRescale{
    this,
    "narrowDeltaPhiRescale",
    0.05,
    "Value of the narrow cut for delta phi Rescale"
  };

  /** @brief narrow cut on deltaPhiRescale for electrons*/
  Gaudi::Property<double> m_narrowDeltaPhiRescaleBrem{
    this,
    "narrowDeltaPhiRescaleBrem",
    0.1,
    "Value of the narrow cut for delta phi Rescale Brem"
  };

  /** @brief Maximum deltaPhi (Res) allowed for a match */
  Gaudi::Property<double> m_MaxDeltaPhiRescale{
    this,
    "MaxDeltaPhiRescale",
    0.25,
    "Maximum Value of the deltaPhi rescale"
  };

  /** @brief flag to turn on/off use of isCandidateMatch*/
  Gaudi::Property<bool> m_useCandidateMatch{
    this,
    "useCandidateMatch",
    true,
    "Boolean to use candidate matching"
  };

  /** @brief Boolean to apply heuristic when tracks have close deltaR */
  Gaudi::Property<bool> m_useScoring{
    this,
    "useScoring",
    true,
    "Boolean to apply heuristic when tracks have close deltaR"
  };

  /** @brief Boolean to use Rescale in the metric*/
  Gaudi::Property<bool> m_useRescaleMetric{ this,
                                            "UseRescaleMetric",
                                            true,
                                            "Use Rescale Metric" };

  /** @brief Boolean to do second pass with Rescale*/
  Gaudi::Property<bool> m_SecondPassRescale{ this,
                                             "SecondPassRescale",
                                             true,
                                             "Do second pass with rescale" };

  /// The resolutions:  might be good to split in barrel/end-cap in the future
  Gaudi::Property<float> m_deltaEtaResolution{ this,
                                               "DeltaEtaResolution",
                                               1.0,
                                               "The deltaEta resolution" };

  Gaudi::Property<float> m_deltaPhiResolution{ this,
                                               "DeltaPhiResolution",
                                               1.0,
                                               "The deltaPhi resolution" };

  Gaudi::Property<float> m_deltaPhiRescaleResolution{
    this,
    "DeltaPhiRescaleResolution",
    1.0,
    "The deltaPhiRescale resolution"
  };

  /** @brief The distance from which one goes from using better deltaR to using
     score. Note that this distance varies depending on the resolutions entered
     above. If you don't use resolutions (resolution = 1.0) this becomes deltaR
     distance.
  */
  Gaudi::Property<float> m_distanceForScore{
    this,
    "DistanceForScore",
    0.01,
    "The distance from which one goes from using better deltaR to using score."
  };

  // Calculated values based on resolutions
  double m_deltaEtaWeight{};
  double m_deltaPhiWeight{};
  double m_deltaPhiRescaleWeight{};
  TrackMatchSorter m_sorter;
};

} // namespace ActsTrk

#endif
