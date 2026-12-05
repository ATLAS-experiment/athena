/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef ACTSEGAMMATRACKING_EGAMMAEXTRAPOLATIONTOOLS_H
#define ACTSEGAMMATRACKING_EGAMMAEXTRAPOLATIONTOOLS_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/EventContext.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GeoPrimitives/GeoPrimitives.h"

#include "Acts/EventData/BoundTrackParameters.hpp"
#include "Acts/Geometry/GeometryContext.hpp"
#include "Acts/Propagator/Propagator.hpp"
#include "Acts/Propagator/SympyStepper.hpp"
#include "Acts/Propagator/VoidNavigator.hpp"
#include "Acts/Utilities/Logger.hpp"
#include "ActsGeometry/ContextUtility.h"
#include "ActsGeometryInterfaces/ITrackingGeometrySvc.h"
#include "CaloGeoHelpers/CaloSampling.h"
#include "xAODCaloEvent/CaloClusterFwd.h"
#include "xAODTracking/TrackParticleFwd.h"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace ActsTrk {

/**
  @class EgammaExtrapolationTools
  Track extrapolation to the calorimeter for the egamma track-cluster matching with ACTS,
  used by ActsTrk::EgammaSelectedTrackCopy and ActsTrk::EgammaTrackMatchBuilder.

  As in EMExtrapolationTools, the track is extrapolated directly (magnetic field only: no
  navigation and no material effects) from the perigee, the perigee rescaled to the cluster
  energy or the last measurement, from one sampling surface to the next, and compared with the
  cluster in the samplings the cluster has energy in (barrel: PreSamplerB, EMB1-3; endcap:
  PreSamplerE, EME1-3, only EME2-3 above |eta| = 2.5; forward: FCAL0). The start parameters are
  those of the ACTS track of the track particle (decoration actsTrack). The sampling surfaces
  are the calorimeter surfaces of the ACTS tracking geometry (calorimeter volume,
  layer = CaloSampling::CaloSample), the endcap ones on the side of the cluster; as in legacy,
  the intersection is not required to be within the surface bounds.
  */
class EgammaExtrapolationTools final : public AthAlgTool
{
public:
  /** @brief Where the extrapolation starts (as IEMExtrapolationTools::TrkExtrapDef) */
  enum class ExtrapolateFrom { LastMeasurement, Perigee, PerigeeRescaled };

  /** @brief Track position in one EM sampling and its distance to the cluster
   *         (deltaPhi = cluster - track, sign flipped for positive tracks, as EMExtrapolationTools) */
  struct LayerMatch {
    CaloSampling::CaloSample sampling{CaloSampling::Unknown};
    double eta{0.};
    double phi{0.};
    double deltaEta{0.};
    double deltaPhi{0.};
  };
  /** @brief Index 0-3: presampler, 1st, 2nd (EMB2, EME2 or FCAL0) and 3rd EM sampling */
  using CaloMatch = std::array<std::optional<LayerMatch>, 4>;

  /** @brief Constructor with parameters */
  using AthAlgTool::AthAlgTool;
  /** @brief Destructor */
  virtual ~EgammaExtrapolationTools();

  /** @brief initialize method */
  virtual StatusCode initialize() override final;

  /** @brief Samplings of the cluster to compare the track with: barrel, endcap or forward */
  static std::vector<CaloSampling::CaloSample> clusterSamplings(const xAOD::CaloCluster& cluster);

  /** @brief Parameters of the ACTS track of the track particle at its reference surface
   *         (the perigee); std::nullopt if the track particle has no link to an ACTS track */
  static std::optional<Acts::BoundTrackParameters> perigeeParameters(const xAOD::TrackParticle& track);

  /** @brief Geometry context of the event (for the global positions of the parameters) */
  Acts::GeometryContext geometryContext(const EventContext& ctx) const;

  /** @brief Extrapolates the track to the given samplings of the cluster.
   *  @return std::nullopt if there are no start parameters or no sampling surface is reached */
  std::optional<CaloMatch> matchAtCalo(const EventContext& ctx,
                                       const xAOD::CaloCluster& cluster,
                                       const xAOD::TrackParticle& track,
                                       const std::vector<CaloSampling::CaloSample>& samplings,
                                       ExtrapolateFrom from) const;

private:
  using Propagator_t = Acts::Propagator<Acts::SympyStepper, Acts::VoidNavigator>;

  /** @brief Surfaces of one sampling in the tracking geometry, on the negative and the
   *         positive z side (the same surface for a barrel sampling) */
  struct SamplingSurfaces {
    std::shared_ptr<const Acts::Surface> negative;
    std::shared_ptr<const Acts::Surface> positive;
  };

  /** @brief Start parameters of the extrapolation (std::nullopt if not available) */
  std::optional<Acts::BoundTrackParameters> startParameters(const Acts::GeometryContext& gctx,
                                                            const xAOD::CaloCluster& cluster,
                                                            const xAOD::TrackParticle& track,
                                                            ExtrapolateFrom from) const;

  /** @brief ACTS logger of the propagator */
  const Acts::Logger& logger() const { return *m_logger; }

  ServiceHandle<ActsTrk::ITrackingGeometrySvc> m_trackingGeometrySvc{
    this,
    "TrackingGeometrySvc",
    "ActsTrackingGeometrySvc"
  };

  /** @brief Geometry and magnetic field contexts of the event */
  ContextUtility m_ctxProvider{this};

  std::unique_ptr<const Acts::Logger> m_logger;
  std::optional<Propagator_t> m_propagator;
  std::map<CaloSampling::CaloSample, SamplingSurfaces> m_samplingSurfaces;
};

} // namespace ActsTrk

#endif
