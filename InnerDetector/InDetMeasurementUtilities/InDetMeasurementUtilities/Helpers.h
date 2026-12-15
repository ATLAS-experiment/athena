/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "xAODInDetMeasurement/PixelClusterContainer.h"
#include "InDetIdentifier/PixelID.h"

namespace TrackingUtilities {

  // returns the stored omegas if available, otherwise computes them from the cell charges
  std::pair<float, float> computeOmegas(const xAOD::PixelCluster& cluster,
					 const PixelID& pixelID);

}

