/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRACKRECONSTRUCTION_ITKTRUTHCLUSTERSPLITTINGTOOL_H
#define ACTSTRACKRECONSTRUCTION_ITKTRUTHCLUSTERSPLITTINGTOOL_H

#include "src/detail/TruthClusterSplittingToolImpl.h"

namespace ActsTrk {

  class ITkTruthClusterSplittingTool :
    public detail::TruthClusterSplittingToolImpl {
  public:
    using detail::TruthClusterSplittingToolImpl::TruthClusterSplittingToolImpl;
  };

} // namespace ActsTrk


#endif
