

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonTrackFindingTools/AlignmentEffects.h"

#include "Acts/Geometry/TrackingGeometry.hpp"
#include "Acts/Surfaces/CylinderSurface.hpp"
#include "Acts/Utilities/UnitVectors.hpp"
#include "Acts/Utilities/StringHelpers.hpp"
#include "Acts/Utilities/TransformHelpers.hpp"
#include "Acts/Surfaces/detail/AlignmentHelper.hpp"

#include "MuonTrackFindingTools/Chi2FitterError.h"


namespace MuonExperimental {
    const TrackingVolume* highestAlignable(const TrackingVolume* trackingVolume) {
        if (!trackingVolume->isAlignable()) {
            return nullptr;
        }
        const TrackingVolume* parent{trackingVolume->motherVolume()};
        return parent == nullptr || !parent->isAlignable() ? trackingVolume : highestAlignable(parent); 
    }
    bool isHeldByVolume(const TrackingVolume& volume, const Surface& surface) {
        for  (const Surface& inVolume : volume.surfaces()) {
            if (&inVolume == &surface || inVolume.geometryId() == surface.geometryId()) {
                return true;
            }
        }
        for (const TrackingVolume& daughter : volume.volumes()) {
            if (isHeldByVolume(daughter, surface)) {
                return true;
            }
        }
        return false;
    }

    Result<Vector2> Gx2AlignmentEffects::aeotPosition(const GeometryContext& tgContext,
                                                      const Surface& surface,
                                                      const Vector2& unAlignedPos,
                                                      const Vector3& direction,
                                                      const AlignmentUpdator& updator,
                                                      GeometryContext& alignmentContext,
                                                      const Logger& logger) const {



                                                        
#ifndef NDEBUG
         if (!isHeldByVolume(*volume(), surface)) {
            ACTS_WARNING(__func__<<"() The surface "<<surface.toString(tgContext)
                    <<" is not contained in volume "<<volume()->volumeName());
            return Result<Vector2>::failure(GlobalChiSquareFitterError::InvalidConfiguration);
        }
#endif
         /// Calculate the effective alignment shift to be applied on the local surface parameters
        const Transform3 alignShift{alignSurface(tgContext, surface, logger)};
    
        ACTS_VERBOSE(__func__<<"() "<<__LINE__<<" - Update the alignment transform "
                              <<toString(alignShift));
        
        /// Write the updated alignment parameters
        if (auto alignResult = updator(tgContext, surface, 
                                        alignShift, alignmentContext, logger); !alignResult.ok()) {
            ACTS_WARNING(__func__<<"() "<<__LINE__<<" - Failed to update the surface alignment for "
                                        <<surface.toString(tgContext));
            return Result<Vector2>::failure(alignResult.error());
        }
        const Vector3 globPos = surface.localToGlobal(tgContext, unAlignedPos, direction);
        
        /// The AEOT may move the position outwards the closest approach. Reintersect 
        /// @todo Do we need a proper proagation here?
        const Intersection3D shiftedIsect = surface.intersect(alignmentContext, globPos, direction).closest();
        ///
        if (!shiftedIsect.isValid()) {
            ACTS_WARNING(__func__<<"() "<<__LINE__<<" - Adjustment of position "<<toString(globPos)
                <<" on the AEOT surface "<<toString(alignShift)<<" failed.");
            return Result<Vector2>::failure(std::make_error_code(std::errc::result_out_of_range));
        }
        ACTS_DEBUG(__func__<<"() "<<__LINE__<<" - Intersection before "<<toString(globPos)<<", after AEOT "
                    <<toString(shiftedIsect.position()));

        Result<Vector2> alignedPos =  surface.globalToLocal(alignmentContext, shiftedIsect.position(), direction);
        if (!alignedPos.ok()) {
            ACTS_WARNING(__func__<<"() "<<__LINE__<<" - Cannot express "<<toString(shiftedIsect.position())
                         <<" on "<<surface.toString(alignmentContext));
            return alignedPos;
        }
        ACTS_DEBUG(__func__<<"() "<<__LINE__<<" - "<<surface.type()
                    <<" local position (no AEOT): "<<toString(unAlignedPos)
                    <<", position (with AEOT): "<<toString(*alignedPos)
                    <<" --> delta: "<<toString(unAlignedPos - *alignedPos));
  
        return alignedPos;

    }

    Transform3 Gx2AlignmentEffects::alignSurface(const GeometryContext& tgContext,
                                                 const Surface& surface,
                                                 const Logger& logger) const {

        const Transform3 aeotTrf {makeTransform3(AngleAxis3{rotationAngle(), rotationAxis()}.matrix(),
                                                            displacement() * translationAxis())};
        const Transform3 toVolume{(volume()->globalToLocalTransform(tgContext) *
                                   surface.localToGlobalTransform(tgContext))};
        ACTS_VERBOSE(__func__<<"() "<<__LINE__<<" - Constructed AEOT: "<<toString(aeotTrf)
                                <<" surface -> volume: "<<toString(toVolume));
        
        /// Calculate the effective alignment shift to be applied on the local surface parameters
        Transform3 alignTrf{toVolume.inverse() * aeotTrf * toVolume};
        ACTS_DEBUG(__func__<<"() "<<__LINE__<<" - Update the alignment transform "
                              <<" "<<toString(alignTrf));
        return alignTrf;
    }

    Gx2AlignmentEffects::AeotJacobian_t
        Gx2AlignmentEffects::aeotJacobian(const GeometryContext& tgContext,
                                          const Surface& surface,
                                          const Vector2& alignedPos,
                                          const Vector3& direction,
                                          const GeometryContext& alignmentContext,
                                          const Logger& logger) const {

        FreeVector pathDerivative{FreeVector::Zero()};
        pathDerivative.segment<3>(eFreePos0) = direction;
        
        const Vector3 globPos = surface.localToGlobal(alignmentContext, alignedPos, direction);
        const AlignmentToBoundMatrix surfToBound = 
            surface.alignmentToBoundDerivative(alignmentContext, globPos, 
                                               direction, pathDerivative);
        const Transform3 aeotTrf = makeTransform3(AngleAxis3{rotationAngle(), rotationAxis()}.matrix(),
                                                            displacement() * translationAxis());

        const AlignmentMatrix volToSurf = detail::compositeToComponentJacobian(
                                                    volume()->localToGlobalTransform(tgContext) * aeotTrf, 
                                                    surface.localToGlobalTransform(alignmentContext));

        Matrix<eAlignmentSize, 2> aeotToVol{Matrix<eAlignmentSize, 2>::Zero()};
        /// Translation axis of the inverse tranfsorm
        aeotToVol.block<3, 1>(eAlignmentCenter0, 0) = aeotTrf.inverse().translation().normalized();
        aeotToVol.block<3, 1>(eAlignmentRotation0, 1) = rotationAxis();

        /// Project only the top 2x2 block from the matrix below
        static const Matrix<2, eBoundSize> projector = [] {
                Matrix<2, eBoundSize> proj{Matrix<2, eBoundSize>::Zero()};
                proj(0, 0) = proj(1, 1) = 1.;
                return proj;
        }();
        
        SquareMatrix<2> boundToAeot = projector * surfToBound * volToSurf * aeotToVol;
        ACTS_DEBUG(__func__<<"() "<<__LINE__<<" - Jacobian "<<surface.type()<<"\n "<<toString(boundToAeot));

        return boundToAeot;
    }


    Gx2AlignmentEffectsContainer::Gx2AlignmentEffectsContainer(const TrackingGeometry& trackingGeometry,
                                                  const GeometryContext& tgContext,
                                                  const AlignmentUpdator& alignmentUpdator,
                                                  GeometryContext& alignContext):
        m_trackingGeometry{trackingGeometry},
        m_tgContext{tgContext}, 
        m_alignmentUpdator{alignmentUpdator},
        m_alignContext{alignContext}{}
    const Gx2AlignmentEffects* Gx2AlignmentEffectsContainer::get(const Surface& surface) const {
        /// Find the tracking volume which 
        const TrackingVolume* volume = m_trackingGeometry.findVolume(surface.geometryId().withSensitive(0).withBoundary(0));
        return volume ? get(*volume) : nullptr;
    }
    Gx2AlignmentEffects* Gx2AlignmentEffectsContainer::get(const Surface& surface) {
        /// Find the tracking volume which 
        const TrackingVolume* volume = m_trackingGeometry.findVolume(surface.geometryId().withSensitive(0).withBoundary(0));
        return volume ? get(*volume) : nullptr;
    }
            
    const Gx2AlignmentEffects* Gx2AlignmentEffectsContainer::get(const TrackingVolume& volume) const {
        const TrackingVolume* alignVol{highestAlignable(&volume)};
        auto itr = std::ranges::find_if(m_aeots, [&alignVol](const Gx2AlignmentEffects& aeot){
            return aeot.volume() == alignVol;
        });
        return itr != m_aeots.end() ? std::addressof(*itr) : nullptr;
    }
    Gx2AlignmentEffects* Gx2AlignmentEffectsContainer::get(const TrackingVolume& volume) {
        const TrackingVolume* alignVol{highestAlignable(&volume)};
        auto itr = std::ranges::find_if(m_aeots, [&alignVol](const Gx2AlignmentEffects& aeot){
            return aeot.volume() == alignVol;
        });
        return itr != m_aeots.end() ? std::addressof(*itr) : nullptr;
    }

    void Gx2AlignmentEffectsContainer::append(Gx2AlignmentEffects&& aeot) {
        auto itr = std::ranges::find_if(m_aeots, [&](const Gx2AlignmentEffects& known) {
            return known.volume() == aeot.volume();
        });
        if (itr == m_aeots.end()) {
            m_aeots.push_back(std::move(aeot));
        } else {
            (*itr) = std::move(aeot);
        }
    }

}