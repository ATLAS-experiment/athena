/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//
// includes
//

#include <JetAnalysisAlgorithms/BJetRegressionAlg.h>

#include <cmath>

//
// method implementations
//

namespace CP
{

  StatusCode BJetRegressionAlg ::
  initialize ()
  {
    if (m_regPt.empty())
    {
      ATH_MSG_ERROR ("regressedPtName is not set; it must name the decoration "
                     "holding the absolute regressed pT, e.g. bJR4v01_pt");
      return StatusCode::FAILURE;
    }
    ANA_CHECK (m_jetHandle.initialize (m_systematicsList));
    // A configured name that is absent from the input fails loudly on the first
    // read rather than being discovered jet by jet.
    ANA_CHECK (m_regPt.initialize (m_systematicsList, m_jetHandle));
    ANA_CHECK (m_regMass.initialize (m_systematicsList, m_jetHandle, SG::AllowEmpty));
    m_doMass = !m_regMass.empty();
    ANA_CHECK (m_refPt.initialize (m_systematicsList, m_jetHandle));
    ANA_CHECK (m_refMass.initialize (m_systematicsList, m_jetHandle, SG::AllowEmpty));
    if (m_doMass && m_refMass.empty())
    {
      ATH_MSG_ERROR ("regressedMassName is set, so refMassDecoration must name the "
                     "reference mass written by BJetRegressionReferenceAlg");
      return StatusCode::FAILURE;
    }
    m_gateOnMass = (m_gateMinMass > 0 || m_gateMaxMass > 0);
    if (m_gateOnMass && m_refMass.empty())
    {
      ATH_MSG_ERROR ("a mass gate is configured, so refMassDecoration must name the "
                     "reference mass written by BJetRegressionReferenceAlg");
      return StatusCode::FAILURE;
    }
    ANA_CHECK (m_jetPreselection.initialize
               (m_systematicsList, m_jetHandle, SG::AllowEmpty));
    ANA_CHECK (m_ptRatio.initialize (m_systematicsList, m_jetHandle));
    if (m_doMass && m_massRatio.empty())
    {
      ATH_MSG_ERROR ("regressedMassName is set, so massRatioDecorName must name the "
                     "output mass ratio decoration");
      return StatusCode::FAILURE;
    }
    ANA_CHECK (m_massRatio.initialize (m_systematicsList, m_jetHandle, SG::AllowEmpty));

    ANA_CHECK (m_systematicsList.initialize());

    ATH_MSG_INFO ("Folding the b-jet regression into the jet four-momentum");
    ATH_MSG_INFO ("  regressed pT decoration:   " << m_regPt.getName (CP::SystematicSet())
                  << " (absolute, MeV)");
    if (m_doMass)
      ATH_MSG_INFO ("  regressed mass decoration: " << m_regMass.getName (CP::SystematicSet())
                    << " (absolute, MeV)");
    else
      ATH_MSG_INFO ("  the model predicts pT only; the jet mass is left untouched");
    ATH_MSG_INFO ("  corrected jets: reference pT >= " << m_gateMinPt.value()
                  << " MeV and |eta| < " << m_gateMaxAbsEta.value());
    if (m_gateMinMass > 0)
      ATH_MSG_INFO ("                  reference mass >= " << m_gateMinMass.value() << " MeV");
    if (m_gateMaxMass > 0)
      ATH_MSG_INFO ("                  reference mass <  " << m_gateMaxMass.value() << " MeV");
    if (m_onlyDecorate)
      ATH_MSG_INFO ("  onlyDecorate is set: writing the ratios but not modifying the jet");

    return StatusCode::SUCCESS;
  }



  StatusCode BJetRegressionAlg ::
  execute (const EventContext& ctx)
  {
    for (const auto& sys : m_systematicsList.systematicsVector())
    {
      xAOD::JetContainer *jets = nullptr;
      ANA_CHECK (m_jetHandle.getCopy (jets, sys, ctx));
      // Warnings about the inputs are the same for every variation, so print
      // them in the nominal pass only.
      const bool warn = sys.empty();

      for (xAOD::Jet *jet : *jets)
      {
        m_ptRatio.set (*jet, 1.f, sys);
        if (m_doMass)
          m_massRatio.set (*jet, 1.f, sys);

        if (!m_jetPreselection.getBool (*jet, sys))
          continue;

        // The gate uses only quantities that are the same in every variation.
        const float refPt = m_refPt.get (*jet, sys);
        if (!(refPt >= m_gateMinPt) || !(std::abs (jet->eta()) < m_gateMaxAbsEta))
          continue;
        const float refMass = m_refMass.empty() ? 0.f : m_refMass.get (*jet, sys);
        if (m_gateOnMass &&
            ((m_gateMinMass > 0 && !(refMass >= m_gateMinMass)) ||
             (m_gateMaxMass > 0 && !(refMass < m_gateMaxMass))))
          continue;

        const float regPt = m_regPt.get (*jet, sys);
        // Validity only. There is deliberately no window on the size of the
        // correction: a cut there would put an unphysical discontinuity in the
        // middle of a smooth distribution.
        if (!std::isfinite (regPt) || regPt <= 0.f || !(refPt > 0.f))
        {
          if (warn)
            ATH_MSG_WARNING ("Regressed pT " << regPt << " against reference pT "
                             << refPt << " is not usable; leaving this jet uncorrected");
          continue;
        }

        float regMass = 0.f;
        if (m_doMass)
        {
          regMass = m_regMass.get (*jet, sys);
          // A regressed mass of exactly zero is physical for a jet the model
          // thinks has no mass, so only negative and non-finite values are rejected.
          if (!std::isfinite (regMass) || regMass < 0.f)
          {
            if (warn)
              ATH_MSG_WARNING ("Regressed mass " << regMass
                               << " is not usable; leaving this jet uncorrected");
            continue;
          }
          // A reference mass of zero cannot be scaled to a non-zero one, so the
          // mass is left alone in that case rather than given an infinite ratio.
          m_massRatio.set (*jet, (refMass > 0.f) ? regMass / double (refMass) : 1.f, sys);
        }
        m_ptRatio.set (*jet, regPt / double (refPt), sys);

        if (m_onlyDecorate)
          continue;

        // pT and mass are scaled independently; eta and phi are untouched because
        // the models do not predict them.
        //
        // Written as prediction x shift, where shift is this variation's change
        // relative to the reference. In the nominal pass the shift is identically
        // one, so the jet comes out as exactly the prediction rather than the
        // prediction round-tripped through a float32 ratio.
        const double newPt = regPt * (jet->pt() / refPt);
        const double newMass = (m_doMass && refMass > 0.f)
          ? regMass * (jet->m() / refMass)
          : jet->m();
        jet->setJetP4 (xAOD::JetFourMom_t (newPt, jet->eta(), jet->phi(), newMass));
      }
    }

    return StatusCode::SUCCESS;
  }

}
