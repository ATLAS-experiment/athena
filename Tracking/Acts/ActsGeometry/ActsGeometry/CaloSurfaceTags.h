/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSGEOMETRY_CALOSURFACETAGS_H
#define ACTSGEOMETRY_CALOSURFACETAGS_H

#include "Acts/Definitions/Algebra.hpp"
#include "Acts/Geometry/GeometryContext.hpp"
#include "Acts/Geometry/GeometryIdentifier.hpp"
#include "CaloGeoHelpers/CaloSampling.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace Acts {
    class BoundTrackParameters;
    class Portal;
    class Surface;
    class TrackingGeometry;
    class TrackingVolume;
}

/** @brief Names of the portals of the calorimeter sampling volumes built by the CaloBlueprintNodeBuilder.
 *         There is one volume per sampling and side, except in the barrel, where one volume per sampling spans
 *         both sides. A particle coming from the interaction point enters a volume through one of the two faces
 *         looking at it, its inner cylinder (CylinderEntry) or its disc facing z = 0 (DiscEntry), and leaves it
 *         through one of the two other faces, its outer cylinder (CylinderExit) or its other disc (DiscExit).
 *         The name says which face it is, whatever the sampling: the entry depth of a sampling is its
 *         CylinderEntry for the samplings crossed along r (PreSamplerB, EMB1-3, TileBar0-2, TileGap1-2,
 *         TileExt0-2) and its DiscEntry for those crossed along |z| (PreSamplerE, EME1-3, HEC0-3, FCAL0-2,
 *         TileGap3). The face at the exit depth is named only when the particle does not always enter the next
 *         sampling there (otherwise the entry of the next sampling marks the exit); the other faces are always
 *         named. The barrel volumes, which span both sides, have no DiscEntry and two DiscExits, the discs at
 *         their two ends. The names read <part>.<sampling>.<position>, e.g.
 *         CaloBarrel.EMB2.CylinderEntry or CaloEndcapA.HEC1.CylinderExit, with the part CaloBarrel (cylinders of
 *         the barrel samplings), CaloBarrelA or CaloBarrelC (discs of the barrel samplings, on that side),
 *         CaloEndcapA or CaloEndcapC.
 *         The entry of the calorimeter is the boundary between the volume of the inner detectors (ITk and
 *         HGTD) and the calorimeter: CaloBarrel.Entry on its outer cylinder, CaloEndcapA.Entry and
 *         CaloEndcapC.Entry on its discs (see caloEntryTag).
 *         The portals carry their name as tag (Acts::TrackingGeometry::findPortal). Portals merged or fused with
 *         others carry the names of all of them and are larger than each named face: onSamplingFace() tells
 *         whether a crossing lies on the face the name belongs to.
 *         The CrossingFinder tells where a particle enters and leaves the sampling volumes along its path: at
 *         every portal it crosses, the volumes on the two sides say which sampling volume it leaves and which it
 *         enters, also at the exits that carry no name. */
namespace ActsTrk::CaloSurfaceTags {
    /** @brief Named portal of a sampling volume: inner cylinder, disc facing z = 0, outer cylinder, other disc */
    enum class Position : std::uint8_t { CylinderEntry, DiscEntry, CylinderExit, DiscExit };

    /** @brief Name of a portal of a sampling volume. Throws std::invalid_argument for a portal that does not
     *         exist: a barrel disc exit needs the side of its disc, the barrel cylinders side 0, the endcap
     *         portals the side of the endcap; a barrel volume has no disc entry.
     *  @param volumeId: Volume ID of the calorimeter part (barrel, endcap A or C)
     *  @param side: +1 / -1 for the positive / negative side, 0 for the cylinders of the barrel volumes
     *  @param sample: The calorimeter sampling
     *  @param position: Cylinder entry, disc entry, cylinder exit or disc exit */
    std::string tag(const Acts::GeometryIdentifier::Value volumeId,
                    const int side,
                    const CaloSampling::CaloSample sample,
                    const Position position);

    /** @brief Name of the entry of the calorimeter: CaloBarrel.Entry (the outer cylinder of the inner detector
     *         volume), CaloEndcapA.Entry / CaloEndcapC.Entry (its disc on the positive / negative side)
     *  @param side: 0 for the cylinder, +1 / -1 for the disc on the positive / negative side */
    std::string caloEntryTag(const int side);

    /** @brief Name of the volume of a sampling, e.g. CaloBarrelEMB2, CaloTileGapATileGap1, CaloEndcapCHEC1.
     *         The Tile gap samplings carry the name of the Tile gap part and the volume ID of the endcap.
     *  @param volumeId: Volume ID of the calorimeter part (barrel, endcap A or C)
     *  @param side: +1 / -1 for the positive / negative side; any for the barrel, whose volumes span both
     *  @param sample: The calorimeter sampling */
    std::string volumeName(const Acts::GeometryIdentifier::Value volumeId,
                           const int side,
                           const CaloSampling::CaloSample sample);

    /** @brief Surface of a named portal of a sampling volume in the tracking geometry, nullptr if there is
     *         none (e.g. the exit of a sampling that ends where the next one starts)
     *  @param trackingGeometry: The tracking geometry
     *  @param volumeId: Volume ID of the calorimeter part (barrel, endcap A or C)
     *  @param side: +1 / -1 for the positive / negative side, 0 for the cylinders of the barrel volumes
     *  @param sample: The calorimeter sampling
     *  @param position: Cylinder entry, disc entry, cylinder exit or disc exit */
    const Acts::Surface* findSurface(const Acts::TrackingGeometry& trackingGeometry,
                                     const Acts::GeometryIdentifier::Value volumeId,
                                     const int side,
                                     const CaloSampling::CaloSample sample,
                                     const Position position);

    /** @brief Surface of the portal with the given name in the tracking geometry, nullptr if there is none
     *         or the name is not a valid portal name
     *  @param trackingGeometry: The tracking geometry
     *  @param name: Name of the portal, e.g. CaloBarrel.EMB2.CylinderEntry or CaloEndcapA.Entry */
    const Acts::Surface* findSurface(const Acts::TrackingGeometry& trackingGeometry,
                                     std::string_view name);

    /** @brief Whether a crossing of the named portal lies on the face the name belongs to: the particle enters
     *         the sampling volume there (cylinder or disc entry) or leaves it (cylinder or disc exit); for the
     *         entry of the calorimeter, it leaves a volume outside the calorimeter for a calorimeter volume. False
     *         if the name is not a valid portal name, no portal carries it, or the crossing lies on the part of a
     *         merged or fused portal that belongs to another volume.
     *  @param gctx: The geometry context
     *  @param trackingGeometry: The tracking geometry
     *  @param name: Name of the portal, e.g. CaloEndcapA.TileExt2.CylinderExit or CaloBarrel.Entry
     *  @param position: Global position of the crossing, on the portal surface
     *  @param direction: Direction of the particle at the crossing */
    bool onSamplingFace(const Acts::GeometryContext& gctx,
                        const Acts::TrackingGeometry& trackingGeometry,
                        std::string_view name,
                        const Acts::Vector3& position,
                        const Acts::Vector3& direction);

    /** @brief What a particle does in the calorimeter where it crosses a portal */
    struct Crossing {
        /** @brief Sampling whose volume the particle leaves */
        std::optional<CaloSampling::CaloSample> left{};
        /** @brief Sampling whose volume the particle enters */
        std::optional<CaloSampling::CaloSample> entered{};
        /** @brief Whether the particle enters the calorimeter: it leaves a volume outside the calorimeter (the
         *         inner detectors) for a calorimeter volume */
        bool caloEntry{false};
    };

    /** @brief Finds what a particle does in the calorimeter where it crosses a portal of the tracking geometry,
     *         from the volumes on the two sides of the portal: the volume of a sampling is the one named after it
     *         (volumeName), a calorimeter volume one with a calorimeter volume ID. */
    class CrossingFinder {
    public:
        /** @param trackingGeometry: The tracking geometry, which must outlive the finder */
        explicit CrossingFinder(const Acts::TrackingGeometry& trackingGeometry);

        /** @brief What the particle does where it crosses the surface of its parameters: nothing if the surface
         *         is not a portal
         *  @param gctx: The geometry context
         *  @param parameters: Parameters of the particle on the surface */
        Crossing crossing(const Acts::GeometryContext& gctx, const Acts::BoundTrackParameters& parameters) const;

    private:
        /** @brief Portals by the geometry identifier of their surface */
        std::unordered_map<Acts::GeometryIdentifier, const Acts::Portal*> m_portals{};
        /** @brief Sampling of each sampling volume */
        std::unordered_map<const Acts::TrackingVolume*, CaloSampling::CaloSample> m_samples{};
    };
}
#endif
