/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CLEAN_HIT_DECORATOR_ALG_HH
#define CLEAN_HIT_DECORATOR_ALG_HH

// FrameWork includes
#include "AthenaBaseComps/AthReentrantAlgorithm.h"

// Containers
#include "xAODTracking/TrackMeasurementValidationContainer.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"
#include "xAODTracking/VertexContainer.h"

// Read and write handle keys
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/ReadDecorHandleKey.h"
#include "StoreGate/WriteDecorHandleKey.h"

namespace FlavorTagDiscriminants {

  // Use a template for the pixel or SCT hit container type, so the same logic
  // can be used for both xAOD::TrackMeasurementValidation and xAOD::SpacePoint.
  template <class HitCont_t>
  class CleanHitDecoratorBaseAlg : public AthReentrantAlgorithm {
    /** @name CleanHitDecoratorAlg
     *  @brief Flag each measurement in a TrackMeasurementValidationContainer as
     *         "clean" (isCleanHit). A hit is clean if it passes the per-hit
     *         goodness checks (not fake, no bytestream error, good DCS state)
     *         and, optionally, if it is not tagged as a module overlap.
     */

    public:
      CleanHitDecoratorBaseAlg(const std::string& name, ISvcLocator* svcLoc);

      virtual StatusCode initialize() override;
      virtual StatusCode execute(const EventContext& ctx) const override;

    private:
      // Input hits
      SG::ReadHandleKey<HitCont_t> m_hitContainer{
        this, "hitContainer", "PixelClusters", "Input measurement container"};

      // Primary vertex, the overlap removal orders the hits by |z| relative to it
      SG::ReadHandleKey<xAOD::VertexContainer> m_vertex{
        this, "Vertex", "PrimaryVertices", "Vertex"};

      // Per-hit decorations read to decide the clean flag
      SG::ReadDecorHandleKey<HitCont_t> m_becKey{
        this, "BECKey", m_hitContainer, "bec", "bec decoration"};

      SG::ReadDecorHandleKey<HitCont_t> m_isFakeKey{
        this, "IsFakeKey", m_hitContainer, "isFake", "isFake decoration"};

      SG::ReadDecorHandleKey<HitCont_t> m_hasBSErrKey{
        this, "HasBSErr", m_hitContainer, "hasBSError", "has BS error decoration"};

      SG::ReadDecorHandleKey<HitCont_t> m_DCSStateKey{
        this, "DCSState", m_hitContainer, "DCSState", "DCS state decoration"};

      SG::ReadDecorHandleKey<HitCont_t> m_deidKey{
        this, "deidKey", m_hitContainer, "detectorElementID", "detector element ID decoration"};

      SG::ReadDecorHandleKey<HitCont_t> m_layerKey{
        this, "layerKey", m_hitContainer, "layer", "layer decoration key"};

      // Output decoration
      SG::WriteDecorHandleKey<HitCont_t> m_cleanHitKey{
        this, "CleanHitKey", m_hitContainer, "isCleanHit", "clean hit decoration"};

      // Configurable behaviour
      Gaudi::Property<bool> m_isSCT{
        this, "isSCT", false, "hits are from the SCT"};

      Gaudi::Property<bool> m_doOverlapRemoval{
        this, "DoOverlapRemoval", true, "Apply module-overlap tagging"};
  };

  // Concrete classes for the two hit containers
  class CleanHitDecoratorAlg
    : public CleanHitDecoratorBaseAlg<xAOD::TrackMeasurementValidationContainer> {
    public:
      using CleanHitDecoratorBaseAlg::CleanHitDecoratorBaseAlg;
  };

  class ACTSCleanHitDecoratorAlg
    : public CleanHitDecoratorBaseAlg<xAOD::SpacePointContainer> {
    public:
      using CleanHitDecoratorBaseAlg::CleanHitDecoratorBaseAlg;
  };

}

#endif
