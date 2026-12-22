/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef DERIVATIONFRAMEWORK_TRUTHCOLLECTIONMAKERLIGHT_H
#define DERIVATIONFRAMEWORK_TRUTHCOLLECTIONMAKERLIGHT_H

// Base class
#include "DerivationFrameworkMCTruth/TruthCollectionMakerBase.h"

namespace DerivationFramework {

  class TruthCollectionMakerLight : public TruthCollectionMakerBase {
  public:

    using TruthCollectionMakerBase::TruthCollectionMakerBase;

  private:
    virtual std::vector<int> updateMask(const xAOD::TruthParticleContainer*) const override final;
    Gaudi::Property<bool> m_fillCollection{this, "FillCollection", false, "Fill the light parton collection (otherwise it is recorded empty)"};
  };
}

#endif // DERIVATIONFRAMEWORK_TRUTHCOLLECTIONMAKERLIGHT_H
