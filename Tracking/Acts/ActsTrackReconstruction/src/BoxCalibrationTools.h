/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_BOXCALIBRATIONTOOLS_H
#define ACTSTRACKRECONSTRUCTION_BOXCALIBRATIONTOOLS_H

#include "ActsToolInterfaces/IPixelOnBoundStateCalibratorTool.h"
#include "ActsToolInterfaces/IStripOnBoundStateCalibratorTool.h"
#include "src/detail/BoxCalibratorToolImpl.h"

namespace ActsTrk {

  class PixelBoxCalibrationTool :
    public detail::BoxCalibratorToolImpl<IPixelOnBoundStateCalibratorTool, xAOD::PixelCluster, 2> {
  public:
    using BoxCalibratorToolImpl::BoxCalibratorToolImpl;
  };

  class StripBoxCalibrationTool :
    public detail::BoxCalibratorToolImpl<IStripOnBoundStateCalibratorTool, xAOD::StripCluster, 1> {
  public:
    using BoxCalibratorToolImpl::BoxCalibratorToolImpl;
  };

} // namespace ActsTrk

#endif
