/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef ACTSEGAMMATRACKING_EGAMMASELECTEDTRACKCOPY_H
#define ACTSEGAMMATRACKING_EGAMMASELECTEDTRACKCOPY_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/EventContext.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/ReadDecorHandleKey.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteHandleKey.h"

#include "AthContainers/ConstDataVector.h"
#include "CaloDetDescr/CaloDetDescrManager.h"
#include "egammaInterfaces/IegammaCaloClusterSelector.h"
#include "xAODCaloEvent/CaloClusterContainer.h"
#include "xAODTracking/TrackParticleContainer.h"

#include <Gaudi/Accumulators.h>

#include "EgammaExtrapolationTools.h"

namespace ActsTrk {

/**
  @class EgammaSelectedTrackCopy
  Selection of the tracks to be GSF refitted, for the egamma reconstruction with ACTS (ITk).

  ACTS version of egammaSelectedTrackCopy. A track is selected if it passes the broad eta/phi
  window of a central cluster (or, with doFwdTracks, of a forward cluster) and its extrapolation
  to the calorimeter (ActsTrk::EgammaExtrapolationTools) matches the cluster in the second
  sampling (EMB2, EME2 or FCAL0), from the last measurement or from the perigee rescaled to the
  cluster energy. The track parameters are those of the ACTS track of the track particle.

  - Input container xAOD::CaloClusterContainer: ClusterContainerName
  - Input container xAOD::CaloClusterContainer: FwdClusterContainerName (doFwdTracks)
  - Input container xAOD::TrackParticleContainer: TrackParticleContainerName,
    with the link to the ACTS track (decoration actsTrack)
  - Output container xAOD::TrackParticleContainer: OutputTrkPartContainerName
  */
class EgammaSelectedTrackCopy : public AthReentrantAlgorithm
{
public:
  /** @brief Default constructor. */
  EgammaSelectedTrackCopy(const std::string& name, ISvcLocator* pSvcLocator);
  virtual ~EgammaSelectedTrackCopy() override = default;

  virtual StatusCode initialize() override final;
  virtual StatusCode finalize() override final;
  virtual StatusCode execute(const EventContext& ctx) const override final;

private:
  /** @brief Track selection: broad criteria, then extrapolation to the calorimeter.
   *  @param perigee: parameters of the ACTS track at its perigee
   *  @param perigeePosition: their global position */
  bool selectTrack(const EventContext& ctx,
                   const xAOD::CaloCluster& cluster,
                   const xAOD::TrackParticle& track,
                   const Acts::BoundTrackParameters& perigee,
                   const Acts::Vector3& perigeePosition) const;

  /** @brief Match in the second sampling, from the last measurement and from the
   *         perigee rescaled to the cluster energy (as egammaSelectedTrackCopy). */
  bool matchWithExtrapolation(const EventContext& ctx,
                              const xAOD::CaloCluster& cluster,
                              const xAOD::TrackParticle& track) const;

  /** @brief Broad eta/phi window around the cluster, seen from the perigee of the track. */
  bool checkBroadCriteria(const xAOD::CaloCluster& cluster,
                          const xAOD::TrackParticle& track,
                          const Acts::BoundTrackParameters& perigee,
                          const Acts::Vector3& perigeePosition) const;

  /** @brief Track extrapolation to the calorimeter. */
  ToolHandle<EgammaExtrapolationTools> m_extrapolationTool {
    this,
    "ExtrapolationTool",
    "ActsTrk::EgammaExtrapolationTools",
    "Track extrapolation to the calorimeter"
  };

  /** @brief Tool to filter the calo clusters. */
  ToolHandle<IegammaCaloClusterSelector> m_egammaCaloClusterSelector {
    this,
    "egammaCaloClusterSelector",
    "egammaCaloClusterSelector",
    "Tool that makes the cluster selection"
  };

  /** @brief Names of input output collections. */
  SG::ReadHandleKey<xAOD::CaloClusterContainer> m_clusterContainerKey {
    this,
    "ClusterContainerName",
    "egammaTopoCluster",
    "Input calo cluster for seeding"
  };

  /** @brief Forward clusters (FwdClusterContainerName), used if doFwdTracks. */
  SG::ReadHandleKey<xAOD::CaloClusterContainer> m_forwardClusterContainerKey {
    this,
    "FwdClusterContainerName",
    "",
    "Input calo cluster for seeding forward electrons"
  };

  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trackParticleContainerKey {
    this,
    "TrackParticleContainerName",
    "InDetTrackParticles",
    "Input TrackParticles to select from"
  };

  /** @brief Link from the track particles to their ACTS tracks (data dependency). */
  SG::ReadDecorHandleKey<xAOD::TrackParticleContainer> m_actsTrackLinkKey {
    this,
    "ActsTrackLink",
    m_trackParticleContainerKey,
    "actsTrack",
    "Link from the input track particles to their ACTS tracks"
  };

  SG::ReadDecorHandleKey<xAOD::TrackParticleContainer> m_trackParticleTimeDecorKey{
    this,
    "TrackParticleTimeDecoration",
    "",
    "Time assigned to this track"};

  SG::ReadCondHandleKey<CaloDetDescrManager> m_caloDetDescrMgrKey {
    this,
    "CaloDetDescrManager",
    "CaloDetDescrManager",
    "SG Key for CaloDetDescrManager in the Condition Store"
  };

  SG::WriteHandleKey<ConstDataVector<xAOD::TrackParticleContainer>> m_OutputTrkPartContainerKey {
    this,
    "OutputTrkPartContainerName",
    "ActsEgammaSelectedTrackParticles",
    "Output selected TrackParticles"
  };

  /** @brief Broad windows. */
  Gaudi::Property<double> m_broadDeltaEta {
    this,
    "broadDeltaEta",
    0.2,
    "Value of broad cut for delta eta"
  };

  Gaudi::Property<double> m_broadDeltaPhi {
    this,
    "broadDeltaPhi",
    0.3,
    "Value of broad cut for delta phi"
  };

  /** @brief Narrow windows. */
  Gaudi::Property<double> m_narrowDeltaEta{
    this,
    "narrowDeltaEta",
    0.05,
    "Value of narrow cut for delta eta"
  };

  Gaudi::Property<double> m_narrowDeltaPhi{
    this,
    "narrowDeltaPhi",
    0.05,
    "Value of narrow cut for delta phi"
  };

  Gaudi::Property<double> m_narrowDeltaPhiBrem{
    this,
    "narrowDeltaPhiBrem",
    0.2,
    "Value of the narrow cut for delta phi in the brem direction"
  };

  Gaudi::Property<double> m_narrowRescale{
    this,
    "narrowDeltaPhiRescale",
    0.05,
    "Value of the narrow cut for delta phi Rescale"
  };

  Gaudi::Property<double> m_narrowRescaleBrem{
    this,
    "narrowDeltaPhiRescaleBrem",
    0.1,
    "Value of the narrow cut for delta phi Rescale Brem"
  };

  /** @brief Also select tracks for the forward clusters (forward electrons). */
  Gaudi::Property<bool> m_doForwardTracks {
    this,
    "doFwdTracks",
    false,
    "Boolean to select tracks in the forward region"
  };

  mutable Gaudi::Accumulators::Counter<> m_AllClusters {};
  mutable Gaudi::Accumulators::Counter<> m_SelectedClusters {};
  mutable Gaudi::Accumulators::Counter<> m_AllTracks {};
  mutable Gaudi::Accumulators::Counter<> m_SelectedTracks {};
  mutable Gaudi::Accumulators::Counter<> m_AllForwardClusters {};
  mutable Gaudi::Accumulators::Counter<> m_SelectedForwardTracks {};
};

} // namespace ActsTrk

#endif
