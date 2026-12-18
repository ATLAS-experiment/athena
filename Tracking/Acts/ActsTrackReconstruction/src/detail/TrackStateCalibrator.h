/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_TRACKSTATECALIBRATOR_H
#define ACTSTRACKRECONSTRUCTION_TRACKSTATECALIBRATOR_H

#include "Acts/EventData/BoundTrackParameters.hpp"
#include "Acts/EventData/ParticleHypothesis.hpp"
#include "ActsToolInterfaces/IOnBoundStateCalibratorTool.h"
#include "src/detail/TrackStateFlagHelper.h"

#include <cassert>
#include <memory>
#include <optional>
#include <utility>

namespace ActsTrk::detail {

/// @brief runs a cluster calibrator on the parameters of a track state and stores the result in the state
template <typename cluster_t, std::size_t DIM, typename track_state_proxy_t>
class TrackStateCalibrator : public ClusterCalibratorBase {
public:
  using CalibratorBase = OnBoundStateCalibratorBase<cluster_t, DIM>;

  explicit TrackStateCalibrator(std::unique_ptr<CalibratorBase> calibrator)
    : m_calibrator(std::move(calibrator)) {
    m_calibrator->connectCalibrator(m_delegate);
  }

  void calibrate(const Acts::GeometryContext& gctx,
                 const Acts::CalibrationContext& cctx,
                 const cluster_t& cluster,
                 track_state_proxy_t& trackState) const {
    const Acts::Surface& surface = trackState.referenceSurface();
    // the calibrators do not use the particle hypothesis
    const Acts::BoundTrackParameters parameters(surface.getSharedPtr(), trackState.parameters(),
                                                std::nullopt, Acts::ParticleHypothesis::pion());
    const auto [pos, cov, flags] = m_delegate(gctx, cctx, surface, cluster, parameters);
    assert(!trackState.hasCalibrated());
    trackState.allocateCalibrated(DIM);
    trackState.template calibrated<DIM>() = pos.template cast<double>();
    trackState.template calibratedCovariance<DIM>() = cov.template cast<double>();
    if (testTrackStateFlag(Acts::TrackStateFlag::IsSplitHit, flags)) {
      trackState.typeFlags().setIsSplitHit();
    }
  }

private:
  std::unique_ptr<CalibratorBase> m_calibrator;
  typename CalibratorBase::Calibrator m_delegate;
};

/// @brief create the calibrator of a tool for this event and connect it to a track state delegate
template <typename track_state_proxy_t, typename tool_t, typename delegate_t>
std::unique_ptr<ClusterCalibratorBase> connectTrackStateCalibrator(const EventContext& ctx,
                                                                   const tool_t& tool,
                                                                   delegate_t& delegate) {
  auto calibrator = tool.create(ctx);
  using CalibratorBase = typename decltype(calibrator)::element_type;
  using StateCalibrator = TrackStateCalibrator<typename CalibratorBase::ClusterType, CalibratorBase::ClusterDIM,
                                               track_state_proxy_t>;
  auto stateCalibrator = std::make_unique<StateCalibrator>(std::move(calibrator));
  delegate.template connect<&StateCalibrator::calibrate>(stateCalibrator.get());
  return stateCalibrator;
}

}  // namespace ActsTrk::detail

#endif
