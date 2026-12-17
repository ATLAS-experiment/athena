// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef VP1_TRACKINGGEOMETRYCATEGORIES_H
#define VP1_TRACKINGGEOMETRYCATEGORIES_H
#include <string_view>
#include "TrkGeometry/Layer.h"
#include "TrkDetDescrUtils/GeometrySignature.h"
#include "TrkSurfaces/DiscSurface.h"
#include "TrkSurfaces/CylinderSurface.h"
#include <cmath>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/nodes/SoShape.h>
namespace VP1TrackingGeometry {
enum CaloCategory { LArBarrel, LArEndcap, HEC, FCAL, TileBarrel,
                    TileExtended, OtherCalo, CaloContainers, CaloCategoryCount };
inline int caloCategory(std::string_view name, bool caloSignature = false)
{
  auto has = [name](std::string_view part) { return name.find(part) != std::string_view::npos; };
  // Calorimeter containers can enclose the ID; retain them separately from
  // detector volumes, so users can select them explicitly when inspecting gaps.
  if (!(name.substr(0,6) == "Calo::")) return caloSignature ? OtherCalo : -1;
  if (has("Container")) return CaloContainers;
  if (has("Calo::Detectors::LAr::")) {
    if (has("HecFcalCover")) return OtherCalo;
    if (has("Hec")) return HEC;
    if (has("Fcal")) return FCAL;
    if (has("Barrel")) return LArBarrel;
    if (has("Endcap") || has("ECPresampler")) return LArEndcap;
  }
  if (has("Calo::Detectors::Tile::")) {
    if (has("ExtendedBarrel")) return TileExtended;
    if (has("Barrel")) return TileBarrel;
  }
  return OtherCalo;
}
// Names emitted by MuonStationBuilderImpl for detached small-wheel stations.
enum class SmallWheelTechnology { None, CSC, MM, STGC };
inline SmallWheelTechnology smallWheelTechnology(std::string_view name)
{
  if (name.starts_with("sTGC")) return SmallWheelTechnology::STGC;
  if (name.starts_with("MM")) return SmallWheelTechnology::MM;
  if (name.starts_with("CS")) return SmallWheelTechnology::CSC;
  return SmallWheelTechnology::None;
}
inline bool isNSW(SmallWheelTechnology technology)
{
  return technology == SmallWheelTechnology::MM || technology == SmallWheelTechnology::STGC;
}
inline bool useNSW(bool configured, bool found)
{
  // Retrieved NSW stations override incomplete job metadata.
  return configured || found;
}
// Static partitions emitted by MuonTrackingGeometryBuilderImpl. Some retain
// BeamPipe/ID signatures, and current station partitions omit the Muon prefix.
inline bool isMuonFrameVolume(std::string_view name, Trk::GeometrySignature signature)
{
  if (name.starts_with("InDet::") || name.starts_with("ITk::") || name.starts_with("Calo::"))
    return false;
  return name.starts_with("Muon::") || name.starts_with("Muons::") ||
         name.starts_with("Detectors::") || signature == Trk::MS;
}
inline bool isInnerDetectorVolume(std::string_view name, Trk::GeometrySignature signature)
{
  return !isMuonFrameVolume(name, signature) &&
    (name.starts_with("InDet::") || name.starts_with("ITk::") ||
     signature == Trk::ID || signature == Trk::BeamPipe);
}
enum class MuonFrameRegion { Barrel, EndcapA, EndcapC };
inline MuonFrameRegion muonFrameRegion(std::string_view name, double z)
{
  // Explicit builder names distinguish barrel partitions and endcap transition
  // volumes. Fall back to the historical barrel extent for unnamed MS volumes.
  if (name.find("Barrel") != std::string_view::npos) return MuonFrameRegion::Barrel;
  const bool endcap = name.find("Positive") != std::string_view::npos ||
                      name.find("Negative") != std::string_view::npos;
  if (!endcap && std::abs(z) <= 6750.) return MuonFrameRegion::Barrel;
  return z > 0. ? MuonFrameRegion::EndcapA : MuonFrameRegion::EndcapC;
}
inline unsigned int muonFrameColour(unsigned int colour)
{
  // Zero is an unset builder visualization hint, not absent geometry.
  return colour ? colour : 13;
}
inline bool isMuonShielding(std::string_view name)
{
  // Retain legacy detached names and recognize current GeoModel shielding
  // families. Do not classify Jacks or JOINING_BAR supports as shielding.
  return name.starts_with("ForwardSh") || name.starts_with("ToroidSh") ||
         name.starts_with("DiskSh") || name.starts_with("JF") ||
         name.starts_with("JNS") || name.starts_with("JTS") ||
         name.starts_with("JTC") || name.starts_with("JD_");
}
// Classify detached volumes after the named barrel, endcap and small-wheel stations.
enum class MuonGroup { Feet, Rails, Shielding, BarrelToroid, EndcapToroid, TGC, Other };
inline MuonGroup muonGroup(std::string_view name)
{
  // Geo selects the Feet parent. MuonInertMaterialBuilderImpl translates its
  // leaves individually, so even a plate or girder can lack "Feet" in its name.
  if (name.starts_with("Feet") || name.starts_with("StdFe") ||
      name.starts_with("ExtrFe") || name.starts_with("ConnFe") ||
      name.starts_with("Standard_") || name.starts_with("Extremity_") ||
      name.starts_with("Extremiy_Feet")) // spelling in the Run 3 geometry
    return MuonGroup::Feet;
  if (name.starts_with("Rail") || name.starts_with("MDTRail") ||
      name.starts_with("SADL") || name.starts_with("TBWH") ||
      name.starts_with("MBAP") || name.starts_with("MBWH") || name.starts_with("PP2"))
    return MuonGroup::Rails;
  if (isMuonShielding(name)) return MuonGroup::Shielding;
  if (name.starts_with("ECT")) return MuonGroup::EndcapToroid;
  if (name.starts_with("BT") || name.starts_with("EdgeBT") ||
      name.starts_with("HeadBT") || name.starts_with("BAR"))
    return MuonGroup::BarrelToroid;
  // MuonStationBuilderImpl uses T1F, T1E, ... . A leading T alone
  // also matches passive supports and services.
  if (name.starts_with("TGC") ||
      (name.size() >= 3 && name[0] == 'T' && name[1] >= '1' && name[1] <= '4' &&
       (name[2] == 'F' || name[2] == 'E')))
    return MuonGroup::TGC;
  return MuonGroup::Other;
}
enum class PassiveRegion { None, Barrel, EndcapA, EndcapC };
inline PassiveRegion passiveLayerRegion(const Trk::Layer& layer,
                                         bool unclassifiedVolume = false)
{
  // Explicit passive metadata takes precedence over detector volume names.
  // Some older builders leave material-only layers marked active. Accept
  // those only in otherwise unclassified volumes, preserving detector groups
  // such as the TRT's intentionally simplified active layers.
  if (layer.layerType() != Trk::passive &&
      !(unclassifiedVolume && layer.layerMaterialProperties() && !layer.surfaceArray()))
    return PassiveRegion::None;
  const Trk::Surface& surface = layer.surfaceRepresentation();
  // These controls describe surfaces aligned with the ATLAS beam axis.
  if (std::abs(surface.transform().linear()(2,2)) < 1.-1.e-6)
    return PassiveRegion::None;
  if (dynamic_cast<const Trk::CylinderSurface*>(&surface)) return PassiveRegion::Barrel;
  if (dynamic_cast<const Trk::DiscSurface*>(&surface)) {
    const double z = surface.center().z();
    if (z > 0.) return PassiveRegion::EndcapA;
    if (z < 0.) return PassiveRegion::EndcapC;
  }
  return PassiveRegion::None;
}
inline bool hasDisplayableShape(SoNode* node)
{
  if (!node) return false;
  SoSearchAction search;
  search.setType(SoShape::getClassTypeId());
  search.setInterest(SoSearchAction::FIRST);
  search.setSearchingAll(true);
  search.apply(node);
  return search.getPath() != nullptr;
}
enum class Availability { Available, NotConfigured, NoObjects };
inline Availability availability(bool configured, bool found)
{
  // The retrieved scene is authoritative if job metadata is incomplete.
  if (found) return Availability::Available;
  return configured ? Availability::NoObjects : Availability::NotConfigured;
}
inline Availability smallWheelAvailability(bool nswCategory, bool cscConfigured,
                                          bool nswConfigured, bool foundNSW,
                                          bool foundObjects)
{
  // Only the selected generation is exposed. In particular, never enable
  // legacy CSC controls when inspecting a NSW geometry.
  if (nswCategory != useNSW(nswConfigured, foundNSW))
    return Availability::NotConfigured;
  return availability(nswCategory ? (nswConfigured || foundNSW) : cscConfigured, foundObjects);
}
}
#endif
