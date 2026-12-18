/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "src/detail/PixelClusterCalibrationToolBase.h"

#include "ActsGeometry/ActsDetectorElement.h"
#include "Acts/Surfaces/PlaneSurface.hpp"

#include <limits>
#include <stdexcept>

namespace ActsTrk::detail {

const InDetDD::SiDetectorElement&
PixelClusterCalibratorCommon::getDetectorElement(const Acts::Surface &surface) const {
    const auto* detElem = getActsDetectorElement(surface);
    const InDetDD::SiDetectorElement *
       siDetElement = detElem ? dynamic_cast<const InDetDD::SiDetectorElement *>(detElem->upstreamDetectorElement())
                              : nullptr;
    if (!siDetElement) {
        throw std::runtime_error("SiDetectorElement is NULL");
    }
    return *siDetElement;
}

std::pair<float, float>
PixelClusterCalibratorCommon::tanAnglesOfIncidence(const EventContext &ctx,
                                                  const Acts::GeometryContext& gctx,
                                                  const Acts::Surface &surface,
                                                  const InDetDD::SiDetectorElement& element,
                                                  const Acts::Vector3& direction) const
{
    // to ensure that referenceFrame can be called with dummy direction and position
    assert(dynamic_cast<const Acts::PlaneSurface *>(&surface) != nullptr);
    static const Acts::Vector3 dummy=Acts::Vector3::Zero();
    Acts::Vector3 projection = surface.referenceFrame(gctx, dummy,dummy).transpose() * direction;
#ifndef NDEBUG
    float projPhi = direction.dot(element.phiAxis());
    float projEta = direction.dot(element.etaAxis());
    float projNorm = direction.dot(element.normal());
    assert( std::abs(projection[0] - projPhi)   < std::abs(projPhi)  * std::numeric_limits<float>::epsilon() *2.);
    assert( std::abs(projection[1] - projEta)   < std::abs(projEta)  * std::numeric_limits<float>::epsilon() *2.);
    assert( std::abs(projection[2] - projNorm)  < std::abs(projNorm) * std::numeric_limits<float>::epsilon() *2.);
#endif

    double inv_proj_norm = 1./projection[2];
    double tan_phi   = projection[0]*inv_proj_norm;
    double tan_theta = projection[1]*inv_proj_norm;

    // Subtract the Lorentz angle effect
    double angleShift = m_baseOptions.m_lorentzAngleTool->getTanLorentzAngle(element.identifyHash(), ctx);
    tan_phi -=  element.design().readoutSide() * angleShift;

    return std::make_pair(static_cast<float>(tan_phi), static_cast<float>(tan_theta));
}

StatusCode PixelClusterCalibrationToolBase::initialize()
{
    ATH_CHECK(m_lorentzAngleTool.retrieve());
    ATH_CHECK(detStore()->retrieve(m_pixelID, "PixelID"));

    return StatusCode::SUCCESS;
}

} // namespace ActsTrk::detail
