/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef HIT_DECORATOR_ALG_HH
#define HIT_DECORATOR_ALG_HH

// FrameWork includes
#include "AthenaBaseComps/AthReentrantAlgorithm.h"

// Containers
#include "xAODEventInfo/EventInfo.h"
#include "xAODTracking/VertexContainer.h"
#include "xAODTracking/TrackMeasurementValidationContainer.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"

// Read and write handle keys
#include "StoreGate/WriteDecorHandleKey.h"
#include "StoreGate/ReadHandleKey.h"

#include <Math/Vector3D.h>


namespace FlavorTagDiscriminants {

  // Use a template for the pixel or SCT hit container type, so the same logic
  // can be used for both xAOD::TrackMeasurementValidation and xAOD::SpacePoint.
  template <class HitCont_t>
  class HitDecoratorBaseAlg: public AthReentrantAlgorithm {
    /** @name HitDecoratorAlg
     *  @brief Decorate hits with their position w.r.t. beamspot (if the 
     *         EventInfo is provided; not for the HLT/EF!), the 
     *         event primary vertex (if the vertices collection is provided),
     *         or the origin (original hit coordiantes).
     */
    
    public:
      HitDecoratorBaseAlg(const std::string& name,
                            ISvcLocator* pSvcLocator );

      virtual StatusCode initialize() override;
      virtual StatusCode execute(const EventContext& ctx) const override;


    private:
      // Read and write handle keys for hits
      SG::ReadHandleKey<HitCont_t> m_HitContainerKey {
        this, "hitContainer", "PixelClusters", "Key for hits"};


      SG::WriteDecorHandleKey< HitCont_t > m_OutputHitXKey {
        this, "hitsXRelToBeamspotDecorator", m_HitContainerKey, "HitsXRelToBeamspot", "Key for output hits x coordinate relative to beamspot"};

      SG::WriteDecorHandleKey< HitCont_t > m_OutputHitYKey {
        this, "hitsYRelToBeamspotDecorator", m_HitContainerKey, "HitsYRelToBeamspot", "Key for output hits y coordinate relative to beamspot"};

      SG::WriteDecorHandleKey< HitCont_t > m_OutputHitZKey {
        this, "hitsZRelToBeamspotDecorator", m_HitContainerKey, "HitsZRelToBeamspot", "Key for output hits z coordinate relative to beamspot"};

      SG::ReadHandleKey<xAOD::VertexContainer> m_verticesKey {
        this, "vertices", "", "Key for Vertices collection, if using a wedge selection w.r.t. the primary vertex"};

      SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoKey {
        this, "eventInfo", "EventInfo", "Key for EventInfo"};

      StatusCode getEventVertex(const EventContext& ctx, ROOT::Math::XYZVector& vtx) const;
  };

  // Concrete classes for the two hit containers
  class HitDecoratorAlg
    : public HitDecoratorBaseAlg<xAOD::TrackMeasurementValidationContainer> {
    public:
      using HitDecoratorBaseAlg::HitDecoratorBaseAlg;
  };

  class ACTSHitDecoratorAlg
    : public HitDecoratorBaseAlg<xAOD::SpacePointContainer> {
    public:
      using HitDecoratorBaseAlg::HitDecoratorBaseAlg;
  };
}

#endif
