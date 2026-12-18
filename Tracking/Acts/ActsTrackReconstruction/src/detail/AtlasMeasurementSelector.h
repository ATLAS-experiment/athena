/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_ATLASMEASUREMENTSELECTOR_H
#define ACTSTRACKRECONSTRUCTION_ATLASMEASUREMENTSELECTOR_H

#include "src/IMeasurementSelector.h"
#include <array>
#include <vector>
#include <utility>
#include <memory>

#include "src/detail/AtlasUncalibSourceLinkAccessor.h"
#include "Definitions.h"

#include <vector>
#include <utility>

namespace InDet {
   class SiDetectorElementStatus;
}

namespace ActsTrk {
   class ActsVolumeIdToDetectorElementCollectionMap;
   struct CalibratorTools;
}

namespace ActsTrk::detail {
   bool checkNumMeasurementsCutOff(const std::vector<size_t> &numMeasurementsCutOff);
   std::unique_ptr<ActsTrk::IMeasurementSelector>  getMeasurementSelector(
           const EventContext &ctx,
           const ActsTrk::CalibratorTools &calibratorTools,
           const ActsTrk::detail::MeasurementRangeList &measurementRanges,
           const std::vector<const InDet::SiDetectorElementStatus *> &detectorElementStatus,
           const ActsTrk::ActsVolumeIdToDetectorElementCollectionMap &volumeIdMap,
           const std::vector<float> &etaBinsf,
           const std::vector<std::array<std::pair<float, float>, 4> > &chi2CutOffOutlier,
           const std::vector<size_t> &numMeasurementsCutOff,
           double edge_hole_border_width);

}

#endif
