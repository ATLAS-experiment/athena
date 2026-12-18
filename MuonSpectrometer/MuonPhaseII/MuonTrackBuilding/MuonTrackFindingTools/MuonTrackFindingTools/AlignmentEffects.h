/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGTOOLS_AlignmentEffects_H
#define MUONTRACKFINDINGTOOLS_AlignmentEffects_H

#include "Acts/Definitions/Algebra.hpp"
#include "Acts/Definitions/Common.hpp"
#include "Acts/Utilities/Logger.hpp"
#include "Acts/Utilities/Result.hpp"
#include "Acts/Utilities/Delegate.hpp"
#include "Acts/EventData/TrackStateProxyConcept.hpp"
#include "Acts/Geometry/TrackingVolume.hpp"

#include <span>
#include <tuple>

namespace Acts{
    class TrackingGeometry;
}

namespace MuonExperimental {
    using namespace Acts;
    /// Returns the highest alignable parent volume. If no volume in the chain is alignable
    /// the a nullptr is returned
    /// @param trackingVolume: The volume of interest 
    /// @return The pointer to the volume itself, the last alignable parent or a nullptr
    const TrackingVolume* highestAlignable(const TrackingVolume* trackingVolume);
    /// Returns whether the surface is held by the tracking volume or one of its daughters
    bool isHeldByVolume(const TrackingVolume& volume, const Surface& surface);

    /// Auxiliary struct to utilize the Alignment Effects On Track (AEOT) in a global chi2 fit. The AEOT
    /// are extra terms in the chi2 which allow for a common floating of an ensemble of measurements according
    /// to the uncertainties on the real-time alignment of the sensors. It is assumed that surfaces aligned by 
    /// the same correction parameters are embedded in the same envelope. The envelope itself may have several 
    /// subvolumes but each subvolume is expected to be subject to the same alignment corrections. 
    ///
    /// Each AEOT object adds two extra nusiance terms to the constructed chi2 
    ///                                 delta_{translation}^{2}         delta_{rotation}^{2}
    ///         chi^{2}_{AEOT} =       ----------------------------  + ----------------------
    ///                                   sigma_{translation}^{2}        sigma_{rotation}^{2}
    /// where delta_{translation, rotation} are the translation and auxiliary degree of freedom
    /// representing the common floating of the measurements
    ///
    ///
    struct Gx2AlignmentEffects {

        /// Delegate to dynmaically update the surface position in a dedicated 
        /// geometry context which is just created for the fit. The user is expected
        /// to write a new surface transform into the context which is
        ///         surface.localToGlobalTransform(tgContext) * alignTrf
        /// @param tgContext: The nominal geometry context
        /// @param surface: The surface to be aligned 
        /// @param alignTrf: The additional alignment corrections to be applied
        /// @param alignContext: The context into which the updated transforms are written
        using AlignmentUpdator = Delegate<Result<void>(const GeometryContext& tgContext,
                                                       const Surface& surface,
                                                       const Transform3& alignTrf,
                                                       GeometryContext& alignContext,
                                                       const Logger& logger)>;
        /// Default constructor
        Gx2AlignmentEffects() = default;
        /// Construct a new alignment effect on track object. The  
        /// @param sigmaTrans: Allowed movement from the alignment 
        /// @param sigmaRot: Aligned rotation from the alignment 
        /// @param volume: Pointer to the volume to which the alignment effect are associated
        explicit Gx2AlignmentEffects(const double sigmaTrans,
                                     const double sigmaRot,
                                     const TrackingVolume* volume):
            m_volume{highestAlignable(volume)}, 
            m_sigmaTrans{sigmaTrans}, 
            m_sigmaRot{sigmaRot} {}
        /// The uncertainty from the alignment on the position
        /// @return Alignment uncertainty on the volume position
        constexpr double sigmaTranslation() const { return m_sigmaTrans; }
        /// The uncertainty from the alignment on the rotation
        /// @return Alignment uncertainty on the volume rotation
        constexpr double sigmaRotation() const { return m_sigmaRot; }
        /// The volume enclosing an ensemble of commonly moving surfaces
        /// @return Pointer to the associated volume
        constexpr const TrackingVolume* volume() const { return m_volume; }
        /// The index of the alignment effects on track within the Gx2 A-matrix 
        /// @return A-matrix system index
        constexpr std::size_t gx2fSystemIndex() const { return m_index; }
        /// Return the normal vector of the alignment rotation
        constexpr Vector3 rotationAxis() const { return m_rotAxis; }
        /// Return the translation axis vecgtor of the alignment
        constexpr Vector3 translationAxis() const { return m_transAxis; }

        /// The current alignment shift evaluated by the fit
        /// @return The amount of the alignment shift along the translation axis
        constexpr double displacement() const { return m_translation; }
        /// The current alignment rotation evaluated by the fit
        /// @return The alignment rotation angle along the rotation axis
        constexpr double rotationAngle() const { return m_rotation; }
        /// Set the displacement of the alignment effects (for testing only)
        /// @param translation The amount of translation to be put
        void setDisplacement(double translation) { m_translation = translation; }
        /// Set the rotation of the alignment effects (for testing only)
        /// @param angle: The rotation angle around the alignment axis
        void setRotation(double angle) { m_rotation = angle; }
        /// Set the index of the AEOT parameters within the Gx2f equation 
        /// system
        /// @param idx: The index within the A matrix 
        void setGx2fSystemIndex(const std::size_t idx) { m_index = idx; }

        /// Define the Jacobian w.r.t the two AEOT parameters
        using AeotJacobian_t = Matrix<2, 2>;
        
        /// Result type of the alignment effects is a tuple of
        ///      1.) Local position on surface with AEOT applied
        ///      2.) The Jacobian matrix of the local position w.r.t 
        ///          AEOT translation,  AEOT angle
        ///      3.) The Jacobian transport from unaligned -> AEOT
        using Result_t = Result<std::tuple<Vector2, AeotJacobian_t, BoundMatrix>>;

        /// Calculate the alignment effect on track for the surface. 
        /// @param tgContext: The geometry context to align the surface in space 
        /// @param referenceSurface: The surface for which the alignment effect on track shall be applied
        /// @param localParameters: The current local track parameters 
        /// @param localCovariance: The current covariance on the local
        template <ConstTrackStateProxyConcept proxy_t>
        Result_t alignmentShift(const GeometryContext& tgContext,
                                const proxy_t trackState,
                                const AlignmentUpdator& updator,
                                GeometryContext& alignmentContext,
                                const Logger& logger) const;

        /// Construct the transform to align the surface according to the
        /// alignment effects on track
        /// @param tgContext: Geometry context to fetch the aligned transform 
        /// @param surface: The surface to be aligned 
        /// @return: AEOT correction for the measurement surface 
        Transform3 alignSurface(const GeometryContext& tgContext,
                                const Surface& surface,
                                const Logger& logger) const;

        /// Calculate the local position of the track when the AEOT
        /// is appled to the surface. An error code is returned if 
        /// the ad-ho alignment or other steps fail
        /// @param tgContext: The event-level geometry context to fetch the 
        ///                    pre AEOT transform from the surface
        /// @param surface: The surface for which the update local position 
        ///                 shall be calculated
        /// @param unalignedPars: The local track parameters before the AEOT 
        /// @param updator: Delegate to pass the alignment shift to the alignment
        ///                 context
        /// @param alignmentContext: Temporary fit geometry context that stores the
        ///                          surface transforms with AEOTs applied 
        /// @param logger: The logging object 
        /// @return The track's local position with applied AEOT
        Result<Vector2> aeotPosition(const GeometryContext& tgContext,
                                     const Surface& surface,
                                     const Vector2& unAlignedPos,
                                     const Vector3& direction,
                                     const AlignmentUpdator& updator,
                                     GeometryContext& alignmentContext,
                                     const Logger& logger) const;
        /// Calculate the Jacobian of the displacement of the local track parameters
        /// w.r.t. the rotationAngle and the displacement
        /// @param tgContext: The event-level geometry context to fetch the 
        ///                    pre AEOT transform from the surface
        /// @param surface: The surface that is shifted by the AEOT 
        /// @param alignedPos: Local position after the AEOT corrections 
        ///                    are applied 
        /// @param direction: The track direction (global frame) 
        /// @param alignmentContext: The temporary fit alignment context 
        ///                          carrying the AEOT corrected surface transform 
        /// @param logger: The logging object 
        /// @return: 2x2 Jacobian matrix
        AeotJacobian_t aeotJacobian(const GeometryContext& tgContext,
                                    const Surface& surface,
                                    const Vector2& alignedPos,
                                    const Vector3& direction,
                                    const GeometryContext& alignmentContext,
                                    const Logger& logger) const;
        
    private:
        /// The associated tracking volume
        const TrackingVolume* m_volume{nullptr};
        /// The assigned translation uncertainty
        double m_sigmaTrans{0.};
        /// The assigned rotational uncerainty
        double m_sigmaRot{0.};
        /// The AEOT translation axis (Local volume coordinate system)
        Vector3 m_transAxis{Vector3::UnitX()};
        /// The AEOT rotation axis (Local volume coordinate system)
        Vector3 m_rotAxis{Vector3::UnitZ()};
        
        /// The displacement alignemt parameter
        double m_translation{0.};
        /// The rotational parameter
        double m_rotation{0.};
        /// Index in the global chi2 system
        std::size_t m_index{0ul};
    };

    ///
    ///
    ///
    class Gx2AlignmentEffectsContainer {
        public:
            using AlignmentUpdator = Gx2AlignmentEffects::AlignmentUpdator;
            /// Constructor taking the tracking geometry
            /// @param trackingGeometry: Reference to the initialized tracking geometry  
            explicit Gx2AlignmentEffectsContainer(const TrackingGeometry& trackingGeometry,
                                                  const GeometryContext& tgContext,
                                                  const AlignmentUpdator& alignmentUpdator,
                                                  GeometryContext& alignContext);

            /// Returns the number of AEOTS held by the container
            std::size_t size() const { return m_aeots.size(); }

            /// Returns the mutable access to the underlying AEOT objects
            std::span<Gx2AlignmentEffects> data() { return m_aeots; }
            /// Returns the const access to the AEOT objects
            std::span<const Gx2AlignmentEffects> data() const { return m_aeots; }
            
            ///
            void append(Gx2AlignmentEffects&& aeot);

            /// Returns whether the alignment effect on track is connected to a 
            /// alignment updator object and the container contains alignment effects
            /// @return  
            bool isValid() const { return m_alignmentUpdator.connected() &&
                                            size() > 0ul; }

            /// Returns the unaligned tracking geometry context that is
            /// valid for the entire event
            /// @return Referecne to the event-level geometry context
            const GeometryContext& unalignedContext() const { return m_tgContext; }

            /// Returns the mutable alginable tracking geometry context that
            /// is dedicated to this particular fit
            GeometryContext& alignedContext() { return m_alignContext; }
            /// Returns the reference to the alignment updator delegate
            const AlignmentUpdator& alignmentUpdator() const { return m_alignmentUpdator; }

            /// @brief Returns the pointer to the alignment effects on track object
            ///        associated with the surface
            const Gx2AlignmentEffects* get(const Surface& surface) const;
            
            const Gx2AlignmentEffects* get(const TrackingVolume& volume) const;
            
            
            Gx2AlignmentEffects* get(const Surface& surface);
            Gx2AlignmentEffects* get(const TrackingVolume& volume);
            

        private:
            const TrackingGeometry& m_trackingGeometry;
            const GeometryContext& m_tgContext;
            const AlignmentUpdator& m_alignmentUpdator;
            GeometryContext& m_alignContext;

            std::vector<Gx2AlignmentEffects> m_aeots{};
    };
}

#include "MuonTrackFindingTools/AlignmentEffects.icc"
#endif