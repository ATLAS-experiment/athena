/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "BeamSpotPreparatorAlg.h"


#include "GeoPrimitives/GeoPrimitivesHelpers.h"
#include "Acts/Surfaces/PerigeeSurface.hpp"
#include "Acts/Surfaces/StrawSurface.hpp"
#include "Acts/Definitions/Units.hpp"
#include "Acts/Utilities/MathHelpers.hpp"

using namespace Acts::UnitLiterals;



namespace MuonCombinedR4 {
    StatusCode BeamSpotPreparatorAlg::initialize()  {
        ATH_CHECK(m_beamSpotHandle.initialize(m_writeKey));
        ATH_CHECK(m_vertexKey.initialize(!m_useBeamSpot));
        ATH_CHECK(m_beamSpotKey.initialize(m_useBeamSpot));
        ATH_CHECK(m_ctxProvider.initialize());
        return StatusCode::SUCCESS;
    }
    StatusCode BeamSpotPreparatorAlg::execute(const EventContext& ctx) const {
        const InDet::BeamSpotData* beamSpotData{nullptr};
        ATH_CHECK(SG::get(beamSpotData, m_beamSpotKey, ctx));
        const xAOD::VertexContainer* vtxContainer{nullptr};
        ATH_CHECK(SG::get(vtxContainer, m_vertexKey, ctx));

        const Acts::GeometryContext gctx = m_ctxProvider.getGeometryContext(ctx);
        auto measCreator = m_beamSpotHandle.makeHandle(ctx, gctx);
        if (!measCreator.ok()) {
            ATH_MSG_ERROR("Cannot create the auxilary measurement container");
            return StatusCode::FAILURE;
        }
        using ProjectorType = xAOD::AuxiliaryMeasurement::ProjectorType;
        // d0 direction depends on the track azimuth which we don't know yet, d0 variance is taken as the azimuthal average of the transverse variance
        auto makeCovariance = [this](const AmgSymMatrix(3)& posCov) {
            AmgSymMatrix(2) cov{AmgSymMatrix(2)::Zero()};
            cov(0,0) = Acts::square(m_sigmaScaleR.value()) * 0.5 * (posCov(0,0) + posCov(1,1));
            cov(1,1) = Acts::square(m_sigmaScaleZ.value()) * posCov(2,2);
            return cov;
        };
        if (vtxContainer) {
            for (const xAOD::Vertex* vertex : *vtxContainer) {
                if (vertex->vertexType() != xAOD::VxType::PriVtx ) {
                    continue;
                }
                Acts::Transform3 surfaceTrf{Amg::getTranslate3D(vertex->position())};
                const AmgSymMatrix(2) cov = makeCovariance(vertex->covariancePosition());

                auto surface = Acts::Surface::makeShared<Acts::PerigeeSurface>(surfaceTrf);
                measCreator->newMeasurement<2>(surface, ProjectorType::e2DimNoTime, cov);
            }
        } else if (beamSpotData) {
            Acts::Transform3 beamSpotTrf = Amg::getTranslate3D(beamSpotData->beamPos()) *
                                           Amg::getRotateY3D(beamSpotData->beamTilt(0)) *
                                           Amg::getRotateX3D(beamSpotData->beamTilt(1));
            // beamSigma(i) are the widths (mm), covariance needs to be squared
            AmgSymMatrix(3) beamCov{AmgSymMatrix(3)::Zero()};
            beamCov(0,0) = Acts::square(beamSpotData->beamSigma(0));
            beamCov(1,1) = Acts::square(beamSpotData->beamSigma(1));
            beamCov(2,2) = Acts::square(beamSpotData->beamSigma(2));
            const AmgSymMatrix(2) cov = makeCovariance(beamCov);
            ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Covariance \n"<<cov);

            auto surface = Acts::Surface::makeShared<Acts::PerigeeSurface>(beamSpotTrf);
            measCreator->newMeasurement<2>(surface, ProjectorType::e2DimNoTime, cov);
        }
        return StatusCode::SUCCESS;
    }
}