/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Haorui Zhang <haorui.zhang@cern.ch>

#include "TruthParticleLevelAnalysisAlgorithms/ParticleLevelTauDecayModeAlg.h"

#include <AsgDataHandles/ReadHandle.h>
#include <AsgDataHandles/WriteDecorHandle.h>
#include <TauAnalysisTools/HelperFunctions.h>

namespace CP {

StatusCode ParticleLevelTauDecayModeAlg::initialize() {

  ANA_CHECK(m_particlesKey.initialize());
  ANA_CHECK(m_decDecayModeKey.initialize());

  return StatusCode::SUCCESS;
}

StatusCode ParticleLevelTauDecayModeAlg::execute(const EventContext &ctx) const {

  SG::ReadHandle<xAOD::TruthParticleContainer> particles(m_particlesKey, ctx);

  // decorators
  SG::WriteDecorHandle<xAOD::TruthParticleContainer, int> dec_decayMode(m_decDecayModeKey, ctx);

  for (const auto* particle : *particles) {

    // same function as used for the truth decoration of the reco taus (TauTruthDecorationsAlg)
    dec_decayMode(*particle) = TauAnalysisTools::getTruthDecayMode(*particle);
  }
  return StatusCode::SUCCESS;
}

}  // namespace CP
