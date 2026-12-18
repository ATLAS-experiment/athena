/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGTOOLS_Gx2fSystem_H
#define MUONTRACKFINDINGTOOLS_Gx2fSystem_H

#include "Acts/Definitions/Algebra.hpp"

#include "MuonTrackFindingTools/MaterialProperties.h"

#include <stdint.h>

namespace MuonExperimental {

using namespace Acts;

struct Gx2fSystem;
/// Solve the gx2f system to get the delta parameters for the update
///
/// This function computes the delta parameters for the GX2F Actor fitting
/// process by solving the linear equation system [a] * delta = b. It uses the
/// column-pivoting Householder QR decomposition for numerical stability.
///
/// @param extendedSystem All parameters of the current equation system
/// @return Delta parameters for the GX2F update
Eigen::VectorXd computeGx2fDeltaParams(const Gx2fSystem& extendedSystem);

/// Update parameters (and scattering angles if applicable)
///
/// @param params Parameters to be updated
/// @param deltaParamsExtended Delta parameters for bound parameter and scattering angles
/// @param materialMap Map of geometry identifiers to scattering properties,
///        containing all scattering angles and covariances
/// @param geoIdVector Vector of geometry identifiers corresponding to material surfaces
void updateGx2fParams(BoundTrackParameters& params,                   
                      Gx2fMaterialMap_t& materialMap,
                      const Eigen::VectorXd& deltaParamsExtended);

/// Calculate and update the covariance of the fitted parameters
///
/// This function calculates the covariance of the fitted parameters using
/// cov = inv([a])
/// It then updates the first square block of size ndfSystem. This ensures,
/// that we only update the covariance for fitted parameters. (In case of
/// no qop/time fit)
///
/// @param fullCovariancePredicted The covariance matrix to update
/// @param extendedSystem All parameters of the current equation system
void updateGx2fCovarianceParams(BoundMatrix& fullCovariancePredicted,
                                Gx2fSystem& extendedSystem);

/// A container to manage all properties of a gx2f system
///
/// This struct manages the mathematical infrastructure for the gx2f. It
/// initializes and maintains the extended aMatrix and extended bVector.
struct Gx2fSystem {
  /// Constructor to initialize matrices and vectors to zero based on specified dimensions.
  ///
  /// @param nDims Number of dimensions for the extended matrix and vector.
  explicit Gx2fSystem(std::size_t nDims) : m_nDims{nDims} {}

  /// Accessor for the number of dimensions of the extended system
  /// @return Number of dimensions for the aMatrix and bVector (bound parameters + scattering angles)
  std::size_t nDims() const { return m_nDims; }

  /// Accessor for the accumulated chi-squared value (const version)
  /// @return Current sum of chi-squared contributions from measurements and material
  double chi2() const { return m_chi2; }

  /// Accessor for the accumulated chi-squared value (mutable version)
  /// @return Mutable reference to chi-squared sum for modification during fitting
  double& chi2() { return m_chi2; }

  /// Accessor for the extended system matrix (const version)
  /// @return Const reference to the aMatrix containing measurement and material contributions
  const Eigen::MatrixXd& aMatrix() const { return m_aMatrix; }

  /// Accessor for the extended system matrix (mutable version)
  /// @return Mutable reference to the aMatrix for adding measurement and material contributions
  Eigen::MatrixXd& aMatrix() { return m_aMatrix; }

  /// Accessor for the extended system vector (const version)
  /// @return Const reference to the bVector containing measurement and material contributions
  const Eigen::VectorXd& bVector() const { return m_bVector; }

  /// Accessor for the extended system vector (mutable version)
  /// @return Mutable reference to the bVector for adding measurement and material contributions
  Eigen::VectorXd& bVector() { return m_bVector; }

  /// Accessor for the number of degrees of freedom (const version)
  /// @return Current number of degrees of freedom from processed measurements
  std::size_t ndf() const { return m_ndf; }

  /// Accessor for the number of degrees of freedom (mutable version)
  /// @return Mutable reference to NDF counter for incrementing during measurement processing
  std::size_t& ndf() { return m_ndf; }

  /// Determines the minimum number of degrees of freedom required for the fit
  ///
  /// Automatically deduces the required NDF based on the system configuration.
  /// We have only 3 cases, because we always have l0, l1, phi, theta:
  /// - 4: no magnetic field -> q/p is empty
  /// - 5: no time measurement -> time is not fittable
  /// - 6: full fit with all parameters
  ///
  /// @return Required NDF based on which parameters can be fitted
  std::size_t findRequiredNdf() {
    std::size_t ndfSystem = 0;
    if (m_aMatrix(4, 4) == 0) {
      ndfSystem = 4;
    } else if (m_aMatrix(5, 5) == 0) {
      ndfSystem = 5;
    } else {
      ndfSystem = 6;
    }

    return ndfSystem;
  }

  /// Checks if the system has sufficient degrees of freedom for fitting
  /// @return True if NDF exceeds the minimum required for the parameter configuration
  bool isWellDefined() { return m_ndf > findRequiredNdf(); }

 private:
  /// Number of dimensions of the (extended) system
  std::size_t m_nDims{0u};

  /// Sum of chi-squared values.
  double m_chi2{0.};

  /// Extended matrix for accumulation.
  Eigen::MatrixXd m_aMatrix{Eigen::MatrixXd::Zero(m_nDims, m_nDims)};

  /// Extended vector for accumulation.
  Eigen::VectorXd m_bVector{Eigen::VectorXd::Zero(m_nDims)};

  /// Number of degrees of freedom of the system
  std::size_t m_ndf = 0u;
};


}
#endif