/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <JetAnalysisAlgorithms/BJetRegressionReferenceAlg.h>

namespace CP
{

  StatusCode BJetRegressionReferenceAlg ::
  initialize ()
  {
    ANA_CHECK (m_jetHandle.initialize (m_systematicsList));
    ANA_CHECK (m_refPt.initialize (m_systematicsList, m_jetHandle));
    ANA_CHECK (m_refMass.initialize (m_systematicsList, m_jetHandle, SG::AllowEmpty));
    ANA_CHECK (m_systematicsList.initialize());
    return StatusCode::SUCCESS;
  }

  StatusCode BJetRegressionReferenceAlg ::
  execute (const EventContext& ctx)
  {
    // Only the nominal jets are decorated. If a systematic variation already
    // existed at this point it would be a separate copy that does not see the
    // decoration, and BJetRegressionAlg would then fail on reading it -- which
    // is the right outcome, since the reference would not be the calibrated jet.
    const CP::SystematicSet nominal;
    const xAOD::JetContainer *jets = nullptr;
    ANA_CHECK (m_jetHandle.retrieve (jets, nominal, ctx));
    for (const xAOD::Jet *jet : *jets)
    {
      m_refPt.set (*jet, jet->pt(), nominal);
      if (!m_refMass.empty())
        m_refMass.set (*jet, jet->m(), nominal);
    }
    return StatusCode::SUCCESS;
  }

}
