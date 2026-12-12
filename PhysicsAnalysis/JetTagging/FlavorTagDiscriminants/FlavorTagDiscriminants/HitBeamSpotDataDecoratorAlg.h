/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef HIT_BEAMSPOT_DATA_DECORATOR_ALG_HH
#define HIT_BEAMSPOT_DATA_DECORATOR_ALG_HH

// FrameWork includes
#include "AthenaBaseComps/AthReentrantAlgorithm.h"

// Containers
#include "xAODTracking/TrackMeasurementValidationContainer.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"

// Online beamspot access in the HLT/EF
#include "BeamSpotConditionsData/BeamSpotData.h"
#include "StoreGate/ReadCondHandleKey.h"

// Read and write handle keys
#include "StoreGate/WriteDecorHandleKey.h"
#include "StoreGate/ReadDecorHandleKey.h"

#include "GeoPrimitives/GeoPrimitives.h"


namespace FlavorTagDiscriminants {

// Designed for both xAOD::TrackMeasurementValidation and xAOD::SpacePoint.
template <class HitCont_t>
class HitBeamSpotDataDecoratorBaseAlg : public AthReentrantAlgorithm {
/** @name HitBeamSpotDataDecoratorBaseAlg
 *  @brief Decorate hits with their position w.r.t. beamspot using BeamSpotData 
 *         conditions.
 */

public:
    HitBeamSpotDataDecoratorBaseAlg(const std::string& name,
                                ISvcLocator* pSvcLocator);

    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;


private:
    // Read and write handle keys for hits
    SG::ReadHandleKey<HitCont_t> m_HitContainerKey {
        this, "hitContainer", "PixelClusters", "Key for hits"};

    SG::WriteDecorHandleKey<HitCont_t> m_OutputHitXKey {
        this, "hitsXRelToBeamspotDecorator", m_HitContainerKey, "HitsXRelToBeamspot", "Key for output hits x coordinate relative to the vertex"};

    SG::WriteDecorHandleKey<HitCont_t> m_OutputHitYKey {
        this, "hitsYRelToBeamspotDecorator", m_HitContainerKey, "HitsYRelToBeamspot", "Key for output hits y coordinate relative to the vertex"};

    SG::WriteDecorHandleKey<HitCont_t> m_OutputHitZKey {
        this, "hitsZRelToBeamspotDecorator", m_HitContainerKey, "HitsZRelToBeamspot", "Key for output hits z coordinate relative to the vertex"};


    SG::ReadCondHandleKey<InDet::BeamSpotData> m_beamSpotKey{
        this, "beamSpotKey", "", "Key for BeamSpot confition data"};

    StatusCode getEventVertex(const EventContext& ctx, Amg::Vector3D& vtx) const;

    using HitElem_t = typename HitCont_t::base_value_type;
};

// Concrete classes for the two hit containers
class HitBeamSpotDataDecoratorAlg : public HitBeamSpotDataDecoratorBaseAlg<xAOD::TrackMeasurementValidationContainer> {
public:
    using HitBeamSpotDataDecoratorBaseAlg::HitBeamSpotDataDecoratorBaseAlg;
};

class ACTSHitBeamSpotDataDecoratorAlg : public HitBeamSpotDataDecoratorBaseAlg<xAOD::SpacePointContainer> {
public:
    using HitBeamSpotDataDecoratorBaseAlg::HitBeamSpotDataDecoratorBaseAlg;
};

}

#endif
