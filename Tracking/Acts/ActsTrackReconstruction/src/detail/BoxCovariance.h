/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_BOXCOVARIANCE_H
#define ACTSTRACKRECONSTRUCTION_BOXCOVARIANCE_H

#include "xAODInDetMeasurement/PixelCluster.h"
#include "xAODInDetMeasurement/StripCluster.h"
#include "xAODMeasurementBase/MeasurementDefs.h"

namespace ActsTrk::detail {

/// @brief box variance of a single cell, or of the whole cluster if broad
inline float boxVariance(float width, int channels, bool broad) {
  const float box = broad ? width : width / channels;
  return box * box / 12.f;
}

/// @brief box covariance from the cluster widths, the stored covariance if the producer did not set them
inline xAOD::MeasMatrix<2> boxCovariance(const xAOD::PixelCluster& cluster, bool broad) {
  if (!(cluster.widthInPhi() > 0.f && cluster.widthInEta() > 0.f &&
        cluster.channelsInPhi() > 0 && cluster.channelsInEta() > 0)) {
    return cluster.localCovariance<2>();
  }
  xAOD::MeasMatrix<2> cov = xAOD::MeasMatrix<2>::Zero();
  cov(0, 0) = boxVariance(cluster.widthInPhi(), cluster.channelsInPhi(), broad);
  cov(1, 1) = boxVariance(cluster.widthInEta(), cluster.channelsInEta(), broad);
  return cov;
}

inline xAOD::MeasMatrix<1> boxCovariance(const xAOD::StripCluster& cluster, bool broad) {
  if (!(cluster.widthInPhi() > 0.f && cluster.channelsInPhi() > 0)) {
    return cluster.localCovariance<1>();
  }
  xAOD::MeasMatrix<1> cov;
  cov(0, 0) = boxVariance(cluster.widthInPhi(), cluster.channelsInPhi(), broad);
  return cov;
}

}  // namespace ActsTrk::detail

#endif
