/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonTrackFindingTools/Chi2Fitter.h"

#include "Acts/Definitions/TrackParametrization.hpp"
#include "Acts/Definitions/Units.hpp"

using namespace Acts::UnitLiterals;

namespace MuonExperimental {



void updateGx2fParams(BoundTrackParameters& params, 
                      Gx2fMaterialMap_t& materialMap,
                      const Eigen::VectorXd& deltaParamsExtended) {
  // update params
  params.parameters() +=
      deltaParamsExtended.topLeftCorner<eBoundSize, 1>().eval();
  
  for (Gx2fMaterialProperties& materialState : materialMap) {
    materialState.updateParameters(deltaParamsExtended);
  }
}

void updateGx2fCovarianceParams(BoundMatrix& fullCovariancePredicted,
                                Gx2fSystem& extendedSystem) {
  const std::size_t nDof = extendedSystem.findRequiredNdf();
  // make invertible
  for (std::size_t i = 0; i < extendedSystem.nDims(); ++i) {
    if (extendedSystem.aMatrix()(i, i) == 0.) {
      extendedSystem.aMatrix()(i, i) = 1.;
    }
  }

  visit_measurement(nDof, [&](auto N) {
    fullCovariancePredicted.topLeftCorner<N, N>() =
        extendedSystem.aMatrix().inverse().topLeftCorner<N, N>();
  });

  return;
}

Eigen::VectorXd computeGx2fDeltaParams(const Gx2fSystem& extendedSystem) {
  return extendedSystem.aMatrix().colPivHouseholderQr().solve(
      extendedSystem.bVector());
}

}  // namespace Acts::Experimental
