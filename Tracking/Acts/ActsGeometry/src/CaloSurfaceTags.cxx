/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "ActsGeometry/CaloSurfaceTags.h"

#include "ActsGeometryInterfaces/GeometryDefs.h"

#include "Acts/EventData/BoundTrackParameters.hpp"
#include "Acts/Geometry/Portal.hpp"
#include "Acts/Geometry/TrackingGeometry.hpp"
#include "Acts/Geometry/TrackingGeometryVisitor.hpp"
#include "Acts/Geometry/TrackingVolume.hpp"
#include "Acts/Surfaces/Surface.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {
    using Value_t = Acts::GeometryIdentifier::Value;
    using Position = ActsTrk::CaloSurfaceTags::Position;
    using namespace ActsTrk::detail::GeoVolIds;

    /** Calorimeter part in the portal names: name, volume ID and side (0: the cylinders of the barrel volumes,
     *  which span both sides; +1 / -1: the discs at their ends, and the endcaps) */
    struct Part {
        std::string_view name;
        Value_t volumeId;
        int side{};
    };
    constexpr std::array<Part, 5> s_parts{{{"CaloBarrel", s_caloBarrelId, 0},
                                           {"CaloBarrelA", s_caloBarrelId, 1},
                                           {"CaloBarrelC", s_caloBarrelId, -1},
                                           {"CaloEndcapA", s_caloEndcapAId, 1},
                                           {"CaloEndcapC", s_caloEndcapCId, -1}}};
    /** Portals of a sampling volume: inner cylinder, disc facing z = 0, outer cylinder, other disc */
    constexpr std::array<std::pair<std::string_view, Position>, 4> s_positions{
        {{"CylinderEntry", Position::CylinderEntry},
         {"DiscEntry", Position::DiscEntry},
         {"CylinderExit", Position::CylinderExit},
         {"DiscExit", Position::DiscExit}}};
    /** Names of the entry of the calorimeter: the outer cylinder (side 0) and the discs of the inner detector volume */
    constexpr std::array<std::pair<std::string_view, int>, 3> s_caloEntries{{{"CaloBarrel.Entry", 0},
                                                                            {"CaloEndcapA.Entry", 1},
                                                                            {"CaloEndcapC.Entry", -1}}};
    bool isCaloEntry(std::string_view name) {
        return std::ranges::find(s_caloEntries, name, &std::pair<std::string_view, int>::first) != s_caloEntries.end();
    }
    /** Whether a volume belongs to the calorimeter (envelope, barrel, endcaps) */
    bool isCalo(const Acts::TrackingVolume& volume) {
        const Value_t id = volume.geometryId().volume();
        return id == s_caloEnvelopeID || id == s_caloBarrelId || id == s_caloEndcapAId || id == s_caloEndcapCId;
    }
    /** Volume on the side of a portal the direction points to, nullptr if there is none */
    const Acts::TrackingVolume* volumeTowards(const Acts::GeometryContext& gctx,
                                              const Acts::Portal& portal,
                                              const Acts::Vector3& position,
                                              const Acts::Vector3& direction) {
        const Acts::Result<const Acts::TrackingVolume*> volume = portal.resolveVolume(gctx, position, direction);
        return volume.ok() ? *volume : nullptr;
    }
    /** Whether a particle going from one volume into the other enters the calorimeter: from a volume outside it
     *  (the inner detectors) into a calorimeter volume */
    bool entersCalorimeter(const Acts::TrackingVolume* from, const Acts::TrackingVolume* to) {
        return from != nullptr && to != nullptr && !isCalo(*from) && isCalo(*to);
    }

    /** Whether a portal of a barrel volume exists: its cylinders on both sides (side 0), its disc exits on the
     *  side of their disc, no disc entry */
    bool barrelPortal(const int side, const Position position) {
        return position != Position::DiscEntry && (side == 0) == (position != Position::DiscExit);
    }

    int sign(const int side) {
        return (side > 0) - (side < 0);
    }
    const Part& partOf(const Value_t volumeId, const int side, std::string_view caller) {
        const auto part = std::ranges::find_if(s_parts, [&](const Part& known) {
            return known.volumeId == volumeId && known.side == sign(side);
        });
        if (part == s_parts.end()) {
            throw std::invalid_argument(std::format(
                "CaloSurfaceTags::{:}() - {:} on side {:} is not a calorimeter part", caller, volumeId, side));
        }
        return *part;
    }
    std::optional<Part> partOf(std::string_view name) {
        const auto found = std::ranges::find(s_parts, name, &Part::name);
        return found != s_parts.end() ? std::optional<Part>{*found} : std::nullopt;
    }
    std::optional<Position> positionOf(std::string_view position) {
        const auto found = std::ranges::find(s_positions, position, &std::pair<std::string_view, Position>::first);
        return found != s_positions.end() ? std::optional<Position>{found->second} : std::nullopt;
    }
    std::optional<CaloSampling::CaloSample> sampleOf(std::string_view sampling) {
        for (unsigned int sample = 0; sample < CaloSampling::getNumberOfSamplings(); ++sample) {
            if (CaloSampling::getSamplingName(sample) == sampling) {
                return static_cast<CaloSampling::CaloSample>(sample);
            }
        }
        return std::nullopt;
    }

    /** A portal name split into its part, sampling and position */
    struct PortalName {
        Part part{};
        CaloSampling::CaloSample sample;
        Position position{};
    };
    std::optional<PortalName> parse(std::string_view name) {
        const std::size_t first = name.find('.');
        const std::size_t last = name.rfind('.');
        if (first == std::string_view::npos || first == last) {
            return std::nullopt;
        }
        const std::optional<Part> part = partOf(name.substr(0, first));
        const std::optional<CaloSampling::CaloSample> sample = sampleOf(name.substr(first + 1, last - first - 1));
        const std::optional<Position> position = positionOf(name.substr(last + 1));
        /** The barrel parts of one side only name the discs at the ends of the barrel volumes, the disc exits */
        if (!part || !sample || !position ||
            (part->volumeId == s_caloBarrelId && !barrelPortal(part->side, *position))) {
            return std::nullopt;
        }
        return PortalName{*part, *sample, *position};
    }
}

namespace ActsTrk::CaloSurfaceTags {

std::string tag(const Value_t volumeId,
                const int side,
                const CaloSampling::CaloSample sample,
                const Position position) {
    const Part& part = partOf(volumeId, side, "tag");
    if (volumeId == s_caloBarrelId && !barrelPortal(side, position)) {
        throw std::invalid_argument(std::format("CaloSurfaceTags::tag() - a barrel volume has no disc entry, its disc "
                                                "exits on side A and C and its cylinders on both sides: side {:}",
                                                side));
    }
    const auto pos = std::ranges::find(s_positions, position, &std::pair<std::string_view, Position>::second);
    return std::format("{:}.{:}.{:}", part.name, CaloSampling::getSamplingName(sample), pos->first);
}

std::string caloEntryTag(const int side) {
    const auto entry = std::ranges::find_if(s_caloEntries, [side](const auto& known) {
        return known.second == sign(side);
    });
    return std::string{entry->first};
}

std::string volumeName(const Value_t volumeId, const int side, const CaloSampling::CaloSample sample) {
    /** The barrel volumes span both sides */
    const Part& part = partOf(volumeId, volumeId == s_caloBarrelId ? 0 : side, "volumeName");
    const bool tileGap = sample == CaloSampling::TileGap1 || sample == CaloSampling::TileGap2 ||
                         sample == CaloSampling::TileGap3;
    const std::string_view prefix = tileGap ? (side > 0 ? "CaloTileGapA" : "CaloTileGapC") : part.name;
    return std::format("{:}{:}", prefix, CaloSampling::getSamplingName(sample));
}

const Acts::Surface* findSurface(const Acts::TrackingGeometry& trackingGeometry,
                                 const Value_t volumeId,
                                 const int side,
                                 const CaloSampling::CaloSample sample,
                                 const Position position) {
    const Acts::Portal* portal = trackingGeometry.findPortal(tag(volumeId, side, sample, position));
    return portal ? &portal->surface() : nullptr;
}

const Acts::Surface* findSurface(const Acts::TrackingGeometry& trackingGeometry, std::string_view name) {
    const Acts::Portal* portal = parse(name) || isCaloEntry(name) ? trackingGeometry.findPortal(name) : nullptr;
    return portal ? &portal->surface() : nullptr;
}

bool onSamplingFace(const Acts::GeometryContext& gctx,
                    const Acts::TrackingGeometry& trackingGeometry,
                    std::string_view name,
                    const Acts::Vector3& position,
                    const Acts::Vector3& direction) {
    const std::optional<PortalName> parsed = parse(name);
    const bool caloEntry = isCaloEntry(name);
    const Acts::Portal* portal = parsed || caloEntry ? trackingGeometry.findPortal(name) : nullptr;
    if (!portal) {
        return false;
    }
    if (caloEntry) {
        return entersCalorimeter(volumeTowards(gctx, *portal, position, -direction),
                                 volumeTowards(gctx, *portal, position, direction));
    }
    /** The volume the particle enters through a cylinder or disc entry, or leaves through a cylinder or disc exit */
    const bool leaves = parsed->position == Position::CylinderExit || parsed->position == Position::DiscExit;
    const Acts::TrackingVolume* volume = volumeTowards(gctx, *portal, position, leaves ? -direction : direction);
    return volume != nullptr &&
           volume->volumeName() == volumeName(parsed->part.volumeId, parsed->part.side, parsed->sample);
}

CrossingFinder::CrossingFinder(const Acts::TrackingGeometry& trackingGeometry) {
    /** The portals by their surface, and the sampling volumes: the volumes of the calorimeter parts (barrel,
     *  endcaps) named after a sampling */
    struct Collector final : public Acts::TrackingGeometryVisitor {
        CrossingFinder& finder;
        explicit Collector(CrossingFinder& f) : finder{f} {}
        void visitPortal(const Acts::Portal& portal) override {
            finder.m_portals.try_emplace(portal.surface().geometryId(), &portal);
        }
        void visitVolume(const Acts::TrackingVolume& volume) override {
            const Value_t id = volume.geometryId().volume();
            if (id != s_caloBarrelId && id != s_caloEndcapAId && id != s_caloEndcapCId) {
                return;
            }
            const int side = id == s_caloEndcapAId ? 1 : (id == s_caloEndcapCId ? -1 : 0);
            for (unsigned int s = 0; s < CaloSampling::getNumberOfSamplings(); ++s) {
                const auto sample = static_cast<CaloSampling::CaloSample>(s);
                if (volume.volumeName() == volumeName(id, side, sample)) {
                    finder.m_samples.emplace(&volume, sample);
                    return;
                }
            }
        }
    } collector{*this};
    trackingGeometry.apply(collector);
}

Crossing CrossingFinder::crossing(const Acts::GeometryContext& gctx,
                                  const Acts::BoundTrackParameters& parameters) const {
    const auto portal = m_portals.find(parameters.referenceSurface().geometryId());
    if (portal == m_portals.end()) {
        return Crossing{};
    }
    const Acts::Vector3 position = parameters.position(gctx);
    const Acts::Vector3 direction = parameters.direction();
    const Acts::TrackingVolume* from = volumeTowards(gctx, *portal->second, position, -direction);
    const Acts::TrackingVolume* to = volumeTowards(gctx, *portal->second, position, direction);
    /** Sampling of a sampling volume, none for any other volume */
    auto sampleOf = [this](const Acts::TrackingVolume* volume) -> std::optional<CaloSampling::CaloSample> {
        const auto found = m_samples.find(volume);
        return found != m_samples.end() ? std::optional{found->second} : std::nullopt;
    };
    return Crossing{.left = sampleOf(from), .entered = sampleOf(to), .caloEntry = entersCalorimeter(from, to)};
}
}
