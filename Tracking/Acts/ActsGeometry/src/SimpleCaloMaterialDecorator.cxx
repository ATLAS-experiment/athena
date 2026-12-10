/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "SimpleCaloMaterialDecorator.h"
#include "GeoModelUtilities/GeoModelExperiment.h"
#include "GeoModelValidation/GeoMaterialHelper.h"

#include "ActsGeometryInterfaces/GeometryDefs.h"

#include "GeoModelKernel/GeoPcon.h"
#include "GeoModelKernel/GeoPhysVol.h"
#include "GeoModelKernel/GeoUnidentifiedShape.h"
#include "GeoModelHelpers/defineWorld.h"

#include "Acts/Utilities/Helpers.hpp"
#include "Acts/Geometry/TrackingVolume.hpp"
#include "Acts/Geometry/CylinderVolumeBounds.hpp"
#include "Acts/ActsPlugins/GeoModel/GeoModelMaterialConverter.hpp"
#include "Acts/Material/Material.hpp"
#include "Acts/Material/MaterialSlab.hpp"
#include "Acts/Material/HomogeneousSurfaceMaterial.hpp"
#include "Acts/Surfaces/CylinderBounds.hpp"

/** Fetch the material which has the smallest radiation length ->
 *  the material effects become strongest for the muon system */
GeoIntrusivePtr<const GeoMaterial> mostDenseMaterial(const PVConstLink volume) {
    GeoIntrusivePtr<const GeoMaterial> mat{volume->getLogVol()->getMaterial()};
    for (unsigned c = 0; c < volume->getNChildVols(); ++c) {
        const PVConstLink chVol = volume->getChildVol(c);
        const GeoIntrusivePtr<const GeoMaterial> chMat{mostDenseMaterial(chVol)};
        if (chMat->getRadLength() < mat->getRadLength()) {
            mat = chMat;
        }
    }
    return mat;
}
/** @brief Simplify the volume structure by modelling it as a 
 *         solid block made up out of the material with the highest
 *         absorbing power. Of course, this introduces a material bias
 *         towards higher material effects but it circumvents the problems
 *         by applying a material blending which may take up to 30 seconds
 *         or the crashes due to the custom solid in the LArEndcaps. */
PVLink simplifyShape(PVConstLink volume) {
    const auto* logVol = volume->getLogVol();
    auto copyLogVol = make_intrusive<GeoLogVol>(logVol->getName(), logVol->getShape(), mostDenseMaterial(volume));
    return make_intrusive<GeoPhysVol>(copyLogVol);
}



namespace ActsTrk{
    void SimpleCaloMaterialDecorator::visitVolume(Acts::TrackingVolume& volume) {
        using namespace ActsTrk::detail::GeoVolIds;
        static constexpr std::array<std::size_t, 4> s_caloIds{
            s_caloEnvelopeID, s_caloBarrelId, s_caloEndcapAId, s_caloEndcapCId
        };
        if (volume.geometryId().layer() != 0 ||
            !Acts::rangeContainsValue(s_caloIds, volume.geometryId().volume())) {
            return;
        }
        const auto& bounds = static_cast<const Acts::CylinderVolumeBounds&>(volume.volumeBounds());
        using enum Acts::CylinderVolumeBounds::BoundValues;
        const double dR = bounds.get(eMaxR) - bounds.get(eMinR);
        const double dZ = bounds.get(eHalfLengthZ);
     
        ATH_MSG_DEBUG(" -- Calo envelope "<<volume.geometryId()<<", "<<bounds);
        auto materialSlab = ActsPlugins::GeoModel::geoMaterialConverter(*m_blendedMat);
        for (auto& portal : volume.portals()) {
            if (portal.surface().geometryId().withBoundary(0) != volume.geometryId()){
                continue;
            }
            const auto pType = portal.surface().type();
            using enum Acts::Surface::SurfaceType;
            if (pType == Cylinder &&
                 std::abs(static_cast<const Acts::CylinderBounds&>(portal.surface().bounds()).get(Acts::CylinderBounds::eR)
                        - bounds.get(eMinR)) < Acts::s_epsilon) {
                continue;
            } 
            ATH_MSG_DEBUG(" -- "<<portal.surface().geometryId()<<", "<<portal.surface().bounds());
            portal.surface().assignSurfaceMaterial(std::make_shared<Acts::HomogeneousSurfaceMaterial>(
                Acts::MaterialSlab{materialSlab, 2.f*static_cast<float>(pType == Disc ? dR : dZ)}));
        }
    }
    StatusCode SimpleCaloMaterialDecorator::initialize() {
        const GeoModelExperiment* theExp{};
        ATH_CHECK(detStore()->retrieve(theExp));
        PVConstLink theWorld{theExp->getPhysVol()};
        auto caloWorld = createGeoWorld();
        for (unsigned chVol = 0; chVol < theWorld->getNChildVols(); ++chVol) {
            const std::string & volName = theWorld->getNameOfChildVol(chVol);
            ATH_MSG_DEBUG("Top node: '"<<volName<<"'");
            if (!Acts::rangeContainsValue(m_caloEnvelopes.value(), volName)) {
                continue;
            }
            caloWorld->add(simplifyShape(theWorld->getChildVol(chVol)));
        }
        m_blendedMat = GeoModelTools::GeoMaterialHelper{}.collectMaterial(caloWorld).first;
        return StatusCode::SUCCESS;
    }
        
}

