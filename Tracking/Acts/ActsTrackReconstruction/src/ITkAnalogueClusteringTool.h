/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_ITKANALOGUECLUSTERINGTOOL_H
#define ACTSTRACKRECONSTRUCTION_ITKANALOGUECLUSTERINGTOOL_H

#include "src/detail/AnalogueClusteringToolImpl.h"

namespace ActsTrk {

  class ITkAnalogueClusteringTool :
    public detail::AnalogueClusteringToolImpl<ITk::PixelOfflineCalibData> {
  public:
    using calib_data_t = ITk::PixelOfflineCalibData;
    
    using detail::AnalogueClusteringToolImpl<calib_data_t>::AnalogueClusteringToolImpl;
  };
  
} // namespace ActsTrk


#endif
