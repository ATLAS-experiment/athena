/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Header file
#include "FlavorTagDiscriminants/HitBeamSpotDataDecoratorAlg.h"

// Read and write handles
#include "StoreGate/WriteDecorHandle.h"
#include "StoreGate/ReadDecorHandle.h"

#include "StoreGate/ReadCondHandle.h"



namespace FlavorTagDiscriminants {

template <class HitCont_t>
HitBeamSpotDataDecoratorBaseAlg<HitCont_t>::HitBeamSpotDataDecoratorBaseAlg(const std::string& name, ISvcLocator* loc)
    : AthReentrantAlgorithm(name, loc) {}


template <class HitCont_t>
StatusCode HitBeamSpotDataDecoratorBaseAlg<HitCont_t>::initialize() {
    ATH_MSG_INFO("Initializing " << name());

    // BS conditions key
    ATH_CHECK(m_beamSpotKey.initialize());

    // Initialize hit keys
    ATH_CHECK(m_HitContainerKey.initialize());
    ATH_CHECK(m_OutputHitXKey.initialize());
    ATH_CHECK(m_OutputHitYKey.initialize());
    ATH_CHECK(m_OutputHitZKey.initialize());

    return StatusCode::SUCCESS;
}


template <class HitCont_t>
StatusCode HitBeamSpotDataDecoratorBaseAlg<HitCont_t>::execute(const EventContext& ctx) const {
    ATH_MSG_DEBUG("Executing " << name());

    // Get event vertex
    Amg::Vector3D vtx;
    ATH_CHECK(getEventVertex(ctx, vtx));

    // Read out hits
    SG::ReadHandle<HitCont_t> hits (m_HitContainerKey, ctx);
    if(!hits.isValid()) {
        ATH_MSG_ERROR("Failed to retrieve hit container with key " << m_HitContainerKey.key());
        return StatusCode::FAILURE;
    }

    // Set up hit decorators
    SG::WriteDecorHandle<HitCont_t, float> correctedHitX (m_OutputHitXKey, ctx);
    SG::WriteDecorHandle<HitCont_t, float> correctedHitY (m_OutputHitYKey, ctx);
    SG::WriteDecorHandle<HitCont_t, float> correctedHitZ (m_OutputHitZKey, ctx);

    // Calculate relative hit position to the vertex and decorate it to hits container
    for(const HitElem_t* hit : *hits) {
        const Amg::Vector3D corrected_pos = hit->globalPosition().template cast<double>() - vtx;

        correctedHitX(*hit) = corrected_pos.x();
        correctedHitY(*hit) = corrected_pos.y();
        correctedHitZ(*hit) = corrected_pos.z();
    }

    return StatusCode::SUCCESS;
}

  
template <class HitCont_t>
StatusCode HitBeamSpotDataDecoratorBaseAlg<HitCont_t>::getEventVertex(const EventContext& ctx, Amg::Vector3D& vtx) const {
    // Read out beamspot from conditions
    SG::ReadCondHandle<InDet::BeamSpotData> beamSpotHandle(m_beamSpotKey, ctx);
    if(!beamSpotHandle.isValid()) {
        ATH_MSG_ERROR("Failed to retrieve BeamSpot conditions data with key " << m_beamSpotKey.key());
        return StatusCode::FAILURE;
    }
    const InDet::BeamSpotData* beamSpot = *beamSpotHandle;

    vtx = beamSpot->beamPos();

    return StatusCode::SUCCESS;
}

// Explicit instantiation for the two hit container types
template class HitBeamSpotDataDecoratorBaseAlg<xAOD::TrackMeasurementValidationContainer>;
template class HitBeamSpotDataDecoratorBaseAlg<xAOD::SpacePointContainer>;

}
