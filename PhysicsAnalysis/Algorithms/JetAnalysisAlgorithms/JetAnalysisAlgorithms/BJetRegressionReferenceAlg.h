/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JET_ANALYSIS_ALGORITHMS__BJET_REGRESSION_REFERENCE_ALG_H
#define JET_ANALYSIS_ALGORITHMS__BJET_REGRESSION_REFERENCE_ALG_H

#include <AnaAlgorithm/AnaAlgorithm.h>
#include <SystematicsHandles/SysListHandle.h>
#include <SystematicsHandles/SysReadHandle.h>
#include <SystematicsHandles/SysWriteDecorHandle.h>

#include "xAODJet/JetContainer.h"

namespace CP
{
  /// @brief Store the calibrated jet kinematics that the b-jet regression is
  /// referenced to.
  ///
  /// Scheduled by the jet block after the calibration and BEFORE the jet
  /// uncertainties, while the container still holds only the nominal jets. The
  /// systematic variations are shallow copies of this container, so a decoration
  /// written here is visible from every one of them. CP::BJetRegressionAlg reads
  /// it back from each systematic copy and forms the regression ratio against it,
  /// which keeps the jet uncertainty shifts on the regressed jet.
  ///
  /// The decorations carry no systematic suffix: the reference is the same number
  /// for every variation by construction.
  class BJetRegressionReferenceAlg final : public EL::AnaAlgorithm
  {
  public:
    using EL::AnaAlgorithm::AnaAlgorithm;
    StatusCode initialize () override;
    StatusCode execute (const EventContext& ctx) override;

  private:

    SysListHandle m_systematicsList {this};

    /// @brief the calibrated jet collection, before any systematic variation
    SysReadHandle<xAOD::JetContainer> m_jetHandle {
      this, "jets", "", "the jet collection to run on"};

    /// @brief the calibrated pT and mass, in MeV; the mass may be left empty for
    /// a pT-only regression
    SysWriteDecorHandle<float> m_refPt {
      this, "refPtDecoration", "bjrRefPt", "decoration for the reference pT"};
    SysWriteDecorHandle<float> m_refMass {
      this, "refMassDecoration", "", "decoration for the reference mass; empty to skip"};
  };
}

#endif
