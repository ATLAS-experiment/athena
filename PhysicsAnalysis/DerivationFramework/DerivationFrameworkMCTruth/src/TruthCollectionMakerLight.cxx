/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/////////////////////////////////////////////////////////////////
// TruthCollectionMakerLight.cxx
// Create truth collection of the outgoing light partons (u/d/s/c quarks and
// gluons) of the hard process, keeping their first (beforeFSR) and last
// (afterFSR) copies

// Class header file
#include "DerivationFrameworkMCTruth/TruthCollectionMakerLight.h"
#include "TruthUtils/HepMCHelpers.h"
#include "xAODTruth/TruthVertex.h"

namespace {
bool isLightParton(const xAOD::TruthParticle* p) {
  return (MC::isSMQuark(p) && !MC::isBottom(p) && !MC::isTop(p)) || MC::isGluon(p);
}

bool isNonQCD(const xAOD::TruthParticle* p) {
  return MC::isTop(p) || MC::isLepton(p) || MC::isW(p) || MC::isZ(p) || MC::isHiggs(p);
}

// Particle without production vertex that is not a beam particle: Herwig7
// records leave the outgoing particles of the hard process in this state.
bool isOrphan(const xAOD::TruthParticle* p) {
  return !p->hasProdVtx() && !MC::isBeam(p);
}

// Outgoing light parton of a 2 -> n vertex with two incoming partons along the
// beam axis and at least one top, lepton or massive boson among the outgoing
// particles. This rejects shower branchings (including 2 -> 3 antenna
// branchings), resonance decays (one incoming particle) and pure-QCD
// multi-parton interactions.
bool isHardVertexLightParton(const xAOD::TruthParticle* p) {
  const xAOD::TruthVertex* vtx = p->prodVtx();
  if (!vtx || vtx->nIncomingParticles() != 2) return false;
  for (size_t i = 0; i < 2; ++i) {
    const xAOD::TruthParticle* in = vtx->incomingParticle(i);
    if (!in || !(MC::isSMQuark(in) || MC::isGluon(in)) || in->pt() > 1e-3) return false;
  }
  for (size_t i = 0; i < vtx->nOutgoingParticles(); ++i) {
    const xAOD::TruthParticle* out = vtx->outgoingParticle(i);
    if (out && isNonQCD(out)) return true;
  }
  return false;
}

// Follow the chain of children with the same PDG ID down to the last copy,
// taking the most energetic one when there are several (g -> gg).
const xAOD::TruthParticle* findAfterFSR(const xAOD::TruthParticle* p, size_t maxSteps) {
  for (size_t step = 0; step < maxSteps; ++step) {
    const xAOD::TruthParticle* next = nullptr;
    for (size_t i = 0; i < p->nChildren(); ++i) {
      const xAOD::TruthParticle* child = p->child(i);
      if (child && child->pdgId() == p->pdgId() && (!next || child->e() > next->e())) next = child;
    }
    if (!next) break;
    p = next;
  }
  return p;
}
}  // namespace

std::vector<int> DerivationFramework::TruthCollectionMakerLight::updateMask(const xAOD::TruthParticleContainer* truthParticles) const {
  std::vector<int> entries(truthParticles->size(), 0);
  if (!m_fillCollection) return entries;

  // Records without a connected hard-process vertex (Herwig7): use the orphan
  // particles instead, if they include a top, lepton or massive boson.
  bool orphanHardProcess = false;
  for (const xAOD::TruthParticle* truthParticle : *truthParticles) {
    if (truthParticle && isOrphan(truthParticle) && isNonQCD(truthParticle)) {
      orphanHardProcess = true;
      break;
    }
  }

  for (const xAOD::TruthParticle* truthParticle : *truthParticles) {
    if (!truthParticle || !isLightParton(truthParticle)) continue;
    if (!isHardVertexLightParton(truthParticle) && !(orphanHardProcess && isOrphan(truthParticle))) continue;
    entries[truthParticle->index()] = 1;
    const xAOD::TruthParticle* afterFSR = findAfterFSR(truthParticle, truthParticles->size());
    if (afterFSR->container() == truthParticles) entries[afterFSR->index()] = 1;
  }
  return entries;
}
