/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JET_ANALYSIS_ALGORITHMS__BJET_REGRESSION_ALG_H
#define JET_ANALYSIS_ALGORITHMS__BJET_REGRESSION_ALG_H

#include <AnaAlgorithm/AnaAlgorithm.h>
#include <SelectionHelpers/SysReadSelectionHandle.h>
#include <SystematicsHandles/SysCopyHandle.h>
#include <SystematicsHandles/SysListHandle.h>
#include <SystematicsHandles/SysReadDecorHandle.h>
#include <SystematicsHandles/SysWriteDecorHandle.h>

#include "xAODJet/JetContainer.h"

namespace CP
{
  /// @brief Fold a b-jet energy regression into the jet four-momentum.
  ///
  /// The flavour-tagging inference writes the regression output at derivation
  /// time as an ABSOLUTE prediction in MeV, \c bJR4v01_pt for R=0.4 and
  /// \c bJR10v01_pt / \c bJR10v01_mass for R=1.0. Nothing is computed in the
  /// derivation beyond the inference itself, and no ratio is stored there: the
  /// derivation cannot know which calibration configuration an analysis will
  /// choose, so anything it stored relative to a calibration would be valid for
  /// one guess only.
  ///
  /// This algorithm runs after the jet block, so after JetUncertaintiesAlg. The
  /// uncertainty tool therefore sees the standard calibrated jet and reads its
  /// histograms at the standard kinematics. Because the uncertainty application
  /// is purely multiplicative, applying the regression afterwards is exactly
  /// equivalent to applying it first:
  ///
  ///     calibrated x ratio x shift  ==  calibrated x shift x ratio
  ///
  /// \par The reference is the calibrated jet, not the current variation
  ///
  /// The regression output is a single absolute number with no systematic
  /// dependence. A ratio taken against the jet of the CURRENT systematic would
  /// give
  ///
  ///     (calibrated x shift) x regPt/(calibrated x shift) = regPt
  ///
  /// for every variation: the shift cancels exactly and no systematic would
  /// propagate. The ratio is instead taken against the calibrated jet as it was
  /// before any variation, which CP::BJetRegressionReferenceAlg stores as a
  /// decoration ahead of the jet uncertainties. Every systematic copy sees that
  /// decoration, so each jet carries its own reference and the result is
  /// \c regPt*shift as intended.
  ///
  /// \par Which jets are corrected
  ///
  /// The kinematic gate is evaluated on the reference pT and mass and on the jet
  /// eta, none of which depends on the variation, so a jet is either corrected in
  /// every variation or in none. Evaluating the gate per variation instead would
  /// correct a jet near a threshold in the up variation but not in the down one,
  /// putting a step into the systematic that is far larger than the shift itself.
  /// The selections of the jet block are deliberately not part of the gate, as
  /// they are evaluated per variation; they apply downstream as usual.
  class BJetRegressionAlg final : public EL::AnaAlgorithm
  {
  public:
    using EL::AnaAlgorithm::AnaAlgorithm;
    StatusCode initialize () override;
    StatusCode execute (const EventContext& ctx) override;

  private:

    SysListHandle m_systematicsList {this};

    /// @brief the jet collection to modify, one instance per systematic
    SysCopyHandle<xAOD::JetContainer> m_jetHandle {
      this, "jets", "", "the jet collection to run on"};

    /// @brief an additional selection on which jets to correct; empty means
    /// every jet that passes the kinematic gate
    SysReadSelectionHandle m_jetPreselection {
      this, "jetPreselection", "", "the preselection to apply to jets"};

    /// @brief the kinematic gate, applied to the reference pT and mass and to
    /// the jet |eta|. A mass bound of zero means no cut; a mass cut needs the
    /// reference mass.
    Gaudi::Property<float> m_gateMinPt {
      this, "gateMinPt", 0, "minimum reference pT (MeV) of a corrected jet"};
    Gaudi::Property<float> m_gateMinMass {
      this, "gateMinMass", 0, "minimum reference mass (MeV) of a corrected jet; 0 for none"};
    Gaudi::Property<float> m_gateMaxMass {
      this, "gateMaxMass", 0, "reference mass (MeV) at or above which a jet is not corrected; 0 for none"};
    Gaudi::Property<float> m_gateMaxAbsEta {
      this, "gateMaxAbsEta", 2.5, "jets at or beyond this |eta| are not corrected"};

    /// @brief regression output decorations, absolute and in MeV. The mass may
    /// be left empty for a pT-only model.
    SysReadDecorHandle<float> m_regPt {
      this, "regressedPtName", "", "decoration holding the absolute regressed pT in MeV"};
    SysReadDecorHandle<float> m_regMass {
      this, "regressedMassName", "", "decoration holding the absolute regressed mass in MeV;"
                                     " empty for a pT-only model"};

    /// @brief the calibrated kinematics the ratio is formed against, written by
    /// CP::BJetRegressionReferenceAlg. The mass is needed only with a mass model.
    SysReadDecorHandle<float> m_refPt {
      this, "refPtDecoration", "bjrRefPt", "decoration holding the reference pT in MeV"};
    SysReadDecorHandle<float> m_refMass {
      this, "refMassDecoration", "", "decoration holding the reference mass in MeV"};

    /// @brief the ratio, written out so an analysis can divide it out and recover
    /// the standard calibration for a cross-check. Its value is the same for every
    /// variation; the suffix follows the convention for algorithm output.
    SysWriteDecorHandle<float> m_ptRatio {
      this, "ptRatioDecorName", "bjrPtRatio_%SYS%",
      "name of the output pT ratio decoration"};
    SysWriteDecorHandle<float> m_massRatio {
      this, "massRatioDecorName", "bjrMassRatio_%SYS%",
      "name of the output mass ratio decoration"};

    /// @brief write the ratios but leave the jet four-momentum alone
    Gaudi::Property<bool> m_onlyDecorate {
      this, "onlyDecorate", false, "only decorate the ratios, do not modify the jet"};

    /// set in initialize() from whether regressedMassName is configured
    bool m_doMass{false};

    /// set in initialize() from whether a mass bound is configured
    bool m_gateOnMass{false};
  };

}

#endif
