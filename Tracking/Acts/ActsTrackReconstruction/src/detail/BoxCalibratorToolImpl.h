/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_BOXCALIBRATORTOOLIMPL_H
#define ACTSTRACKRECONSTRUCTION_BOXCALIBRATORTOOLIMPL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "ActsToolInterfaces/IOnBoundStateCalibratorTool.h"
#include "src/detail/BoxCovariance.h"

#include <memory>
#include <tuple>

namespace ActsTrk::detail {

/// @brief keeps the cluster position and assigns the box covariance
template <typename cluster_t, std::size_t DIM>
class BoxCalibrator : public OnBoundStateCalibratorBase<cluster_t, DIM> {
public:
  using BASE = OnBoundStateCalibratorBase<cluster_t, DIM>;
  using Pos = typename BASE::Pos;
  using Cov = typename BASE::Cov;

  explicit BoxCalibrator(bool broad) : m_broad(broad) {}

  std::tuple<Pos, Cov, unsigned int> calibrate(const Acts::GeometryContext&,
                                               const Acts::CalibrationContext&,
                                               const Acts::Surface&,
                                               const cluster_t& cluster,
                                               const Acts::BoundTrackParameters&) const {
    return {cluster.template localPosition<DIM>(), boxCovariance(cluster, m_broad), 0u};
  }

  virtual void connectCalibrator(typename BASE::Calibrator& calibrator) const override {
    calibrator.template connect<&BoxCalibrator::calibrate>(this);
  }

private:
  bool m_broad;
};

/// @brief tool creating a box calibrator
template <typename tool_interface_t, typename cluster_t, std::size_t DIM>
class BoxCalibratorToolImpl : public extends<AthAlgTool, tool_interface_t> {
public:
  using base_class = typename extends<AthAlgTool, tool_interface_t>::base_class;
  using base_class::base_class;

  virtual std::unique_ptr<OnBoundStateCalibratorBase<cluster_t, DIM>> create(const EventContext&) const override {
    return std::make_unique<BoxCalibrator<cluster_t, DIM>>(m_broad.value());
  }

private:
  Gaudi::Property<bool> m_broad{this, "BroadErrors", false, "Box of the whole cluster instead of a single cell"};
};

}  // namespace ActsTrk::detail

#endif
