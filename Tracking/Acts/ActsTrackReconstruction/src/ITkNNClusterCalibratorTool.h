/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_NNCLUSTERCALIBRATORTOOL_H
#define ACTSTRACKRECONSTRUCTION_NNCLUSTERCALIBRATORTOOL_H

#include "src/detail/NNClusterCalibratorToolImpl.h"

namespace ActsTrk {
  /***
   * @brief Tool that allows to calibrate pixel clusters using NN
   * 
   * The implementation is actually in: @see NNClusterCalibratorToolImpl
   */
  class ITkNNClusterCalibratorTool :
    public detail::NNClusterCalibratorToolImpl<ITk::PixelOfflineCalibData> {
  public:
    using calib_data_t = ITk::PixelOfflineCalibData;
    
    using detail::NNClusterCalibratorToolImpl<calib_data_t>::NNClusterCalibratorToolImpl;
  };
  
} // namespace ActsTrk


#endif
