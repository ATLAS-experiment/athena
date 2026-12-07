/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Haorui Zhang <haorui.zhang@cern.ch>

#ifndef TRUTH__PARTICLELEVEL_TAUDECAYMODE__ALG_H
#define TRUTH__PARTICLELEVEL_TAUDECAYMODE__ALG_H

// Algorithm includes
#include <AnaAlgorithm/AnaReentrantAlgorithm.h>
#include <AsgDataHandles/ReadHandleKey.h>
#include <AsgDataHandles/WriteDecorHandleKey.h>
#include <AsgTools/PropertyWrapper.h>

// Framework includes
#include <xAODTruth/TruthParticleContainer.h>

namespace CP {
class ParticleLevelTauDecayModeAlg : public EL::AnaReentrantAlgorithm {
 public:
  using EL::AnaReentrantAlgorithm::AnaReentrantAlgorithm;
  virtual StatusCode initialize() final;
  virtual StatusCode execute(const EventContext &ctx) const final;

 private:
  SG::ReadHandleKey<xAOD::TruthParticleContainer> m_particlesKey{
      this, "particles", "", "the name of the input truth particles container"};
  SG::WriteDecorHandleKey<xAOD::TruthParticleContainer> m_decDecayModeKey{
      this, "decayModeDecoration", m_particlesKey, "truthDecayMode", "the truth decay mode decoration"};
};

}  // namespace CP

#endif
