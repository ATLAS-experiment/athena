/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSEVENT_SPACEPOINTVARIANCE_H
#define ACTSEVENT_SPACEPOINTVARIANCE_H

#include "xAODInDetMeasurement/PixelCluster.h"
#include "xAODInDetMeasurement/SpacePoint.h"

#include "Acts/Definitions/Algebra.hpp"
#include "Acts/SpacePointFormation/PixelSpacePointBuilder.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>

namespace ActsTrk {

/// @brief Choice of a seeder for the (z, r) variances of its space points
struct SpacePointVarianceConfig {
  enum class PixelModel {
    /// box of a single cell, projected onto z and r
    SingleCell,
    /// box of the whole cluster, projected onto z and r
    Broad,
    /// scaled variance of the cluster eta width, split by the module normal
    Width
  };
  PixelModel pixelModel{PixelModel::SingleCell};
  /// scale of the eta width variance in the Width model
  float pixelWidthVarianceScale{6.f};
  /// cap the pixel variances
  bool useMaxVariance{false};
  float maxVarianceZ{0.0014f};
  float maxVarianceR{0.015f};

  /// strip pair variances, as in SCT_SpacePoint: along z (r) and across in the barrel (endcap)
  float stripVarianceAlong{5.12f};
  float stripVarianceAcross{0.1f};
};

/// @brief Pixel model from its name in the job configuration
inline std::optional<SpacePointVarianceConfig::PixelModel> pixelVarianceModelFromName(std::string_view name) {
  using enum SpacePointVarianceConfig::PixelModel;
  if (name == "SingleCell") return SingleCell;
  if (name == "Broad") return Broad;
  if (name == "Width") return Width;
  return std::nullopt;
}

/// @brief (z, r) variances of a pixel space point
/// @param rotation the reference frame of the surface of the cluster
inline Acts::Vector2 pixelSpacePointVarianceZR(const xAOD::PixelCluster& cluster,
                                               const Acts::RotationMatrix3& rotation,
                                               const SpacePointVarianceConfig& cfg) {
  using enum SpacePointVarianceConfig::PixelModel;
  Acts::Vector2 varianceZR;
  if (cfg.pixelModel == Width) {
    const float width = cluster.widthInEta();
    const float variance = cfg.pixelWidthVarianceScale * (width * width / 12.f);
    const double nx = rotation(0, 2);
    const double ny = rotation(1, 2);
    const double nz = rotation(2, 2);
    varianceZR = Acts::Vector2(variance * static_cast<float>(nx * nx + ny * ny),
                               variance * static_cast<float>(nz * nz));
  } else {
    const bool broad = cfg.pixelModel == Broad;
    const float phiWidth = broad ? cluster.widthInPhi() : cluster.widthInPhi() / cluster.channelsInPhi();
    const float etaWidth = broad ? cluster.widthInEta() : cluster.widthInEta() / cluster.channelsInEta();
    Acts::SquareMatrix2 localCov = Acts::SquareMatrix2::Zero();
    localCov(0, 0) = phiWidth * phiWidth / 12.f;
    localCov(1, 1) = etaWidth * etaWidth / 12.f;
    varianceZR = Acts::PixelSpacePointBuilder::computeVarianceZR(
        rotation, cluster.globalPosition().cast<double>(), localCov);
  }
  if (cfg.useMaxVariance) {
    varianceZR[0] = std::min(varianceZR[0], static_cast<double>(cfg.maxVarianceZ));
    varianceZR[1] = std::min(varianceZR[1], static_cast<double>(cfg.maxVarianceR));
  }
  return varianceZR;
}

/// @brief (z, r) variances of a strip space point
/// @param rotation the reference frame of the surface of the first cluster
inline Acts::Vector2 stripSpacePointVarianceZR(const Acts::RotationMatrix3& rotation,
                                               const SpacePointVarianceConfig& cfg) {
  const bool isEndcap = std::abs(rotation(2, 2)) > 0.5;
  return isEndcap ? Acts::Vector2(cfg.stripVarianceAcross, cfg.stripVarianceAlong)
                  : Acts::Vector2(cfg.stripVarianceAlong, cfg.stripVarianceAcross);
}

/// @brief (z, r) variances of a space point with at least one measurement
/// @param rotation the reference frame of the surface of the first measurement
inline Acts::Vector2 spacePointVarianceZR(const xAOD::SpacePoint& sp,
                                          const Acts::RotationMatrix3& rotation,
                                          const SpacePointVarianceConfig& cfg) {
  if (sp.measurements().size() > 1) {
    return stripSpacePointVarianceZR(rotation, cfg);
  }
  const auto& cluster = static_cast<const xAOD::PixelCluster&>(*sp.measurements().front());
  return pixelSpacePointVarianceZR(cluster, rotation, cfg);
}

}  // namespace ActsTrk

#endif
