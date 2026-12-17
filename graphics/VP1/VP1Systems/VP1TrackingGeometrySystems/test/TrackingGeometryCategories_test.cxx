// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#include "TrackingGeometryCategories.h"
#include "TrkGeometry/CylinderLayer.h"
#include "TrkGeometry/DiscLayer.h"
#include "TrkSurfaces/DiscBounds.h"
#include "TrkSurfaces/CylinderBounds.h"
#include "TrkGeometry/HomogeneousLayerMaterial.h"
#include <memory>
#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSwitch.h>
#include <Inventor/nodes/SoCube.h>
#include <iostream>
#include <utility>
#include <vector>
int main()
{
  using namespace VP1TrackingGeometry;
  // Representative names from the current LAr/Tile builders, including
  // presamplers, mixed HEC/FCAL covers, gaps and ID-enclosing containers.
  const std::vector<std::pair<const char*, int>> cases{
    {"Calo::Detectors::LAr::BarrelPos", LArBarrel},
    {"Calo::Detectors::LAr::BarrelPresamplerNeg", LArBarrel},
    {"Calo::Detectors::LAr::PositiveEndcap", LArEndcap},
    {"Calo::Detectors::LAr::NegativeECPresampler", LArEndcap},
    {"Calo::Detectors::LAr::PositiveHec", HEC},
    {"Calo::Detectors::LAr::NegativeFcal", FCAL},
    {"Calo::Detectors::LAr::PositiveHecFcalCover", OtherCalo},
    {"Calo::Detectors::Tile::Barrel", TileBarrel},
    {"Calo::Detectors::Tile::NegativeExtendedBarrel", TileExtended},
    {"Calo::Detectors::Tile::ITCPlug1Pos", OtherCalo},
    {"Calo::GapVolumes::LAr::PositiveEndcapCover", OtherCalo},
    {"Calo::Container::EnclosedInnerDetector", CaloContainers},
    {"Calo::Containers::LAr::CentralSector", CaloContainers},
    {"InDet::Detectors::Pixel::Barrel", -1},
    {"MuonSpectrometerEntrance", -1},
    {"Muon::Containers::Barrel", -1}
  };
  for (const auto& [name, expected] : cases) {
    if (caloCategory(name) != expected) { std::cerr << name << '\n'; return 1; }
  }
  if (caloCategory("FutureCaloVolume", true) != OtherCalo) return 2;
  if (availability(false, false) != Availability::NotConfigured) return 3;
  if (availability(true, false) != Availability::NoObjects) return 4;
  if (availability(true, true) != Availability::Available) return 5;
  if (availability(false, true) != Availability::Available) return 6;
  // Actual NSW station names in the Run-3 tracking-geometry report, plus
  // legacy CSC and unrelated supports. NSW must not fall into feet/supports.
  for (const auto* name : {"MM_1-M1L1", "MM_1-M2L1"})
    if (smallWheelTechnology(name) != SmallWheelTechnology::MM) return 15;
  for (const auto* name : {"sTGC_1-QL1P", "sTGC_1-QL2C"})
    if (smallWheelTechnology(name) != SmallWheelTechnology::STGC) return 16;
  for (const auto* name : {"CSL1", "CSS2"})
    if (smallWheelTechnology(name) != SmallWheelTechnology::CSC) return 17;
  for (const auto* name : {"", "T1F", "BIL1", "NSW_Spacer", "MBWH_TransvBeamCSupLargeSect1"})
    if (smallWheelTechnology(name) != SmallWheelTechnology::None) return 18;
  if (!isNSW(SmallWheelTechnology::MM) || !isNSW(SmallWheelTechnology::STGC)
      || isNSW(SmallWheelTechnology::CSC) || isNSW(SmallWheelTechnology::None)) return 19;
  // Run-2 CSC controls stay; Run-3 NSW replaces them even if no objects
  // are found, so its genuine empty-category warning remains visible.
  if (useNSW(false, false) || !useNSW(true, false)
      || !useNSW(false, true) || !useNSW(true, true)) return 20;
  // Older CSC geometry remains usable. Unselected technologies stay disabled,
  // even when stale or mixed input contains shapes for that technology.
  if (smallWheelAvailability(false, true, false, false, true) != Availability::Available) return 21;
  if (smallWheelAvailability(true, true, false, false, true) != Availability::NotConfigured) return 22;
  if (smallWheelAvailability(false, true, true, true, true) != Availability::NotConfigured) return 23;
  if (smallWheelAvailability(true, false, true, true, true) != Availability::Available) return 24;
  // Absence of legacy CSC is expected in NSW geometry, whereas genuinely
  // missing NSW objects must still produce the configured-but-empty warning.
  if (smallWheelAvailability(false, false, true, true, false) != Availability::NotConfigured) return 25;
  if (smallWheelAvailability(true, false, true, false, false) != Availability::NoObjects) return 26;
  // Station evidence overrides incomplete job metadata, including for layers
  // when volumes were found but the layer conversion produced nothing.
  if (smallWheelAvailability(true, false, false, true, true) != Availability::Available) return 27;
  if (smallWheelAvailability(true, false, false, true, false) != Availability::NoObjects) return 28;
  // Current static muon partitions can have non-MS navigation signatures;
  // their explicit builder names take precedence. Unrelated geometry stays out.
  if (!isMuonFrameVolume("Muons::Detectors::NegativeOuterShield000000", Trk::ID)
      || !isMuonFrameVolume("Detectors::PositiveOuterWheel000000", Trk::Unsigned)
      || !isMuonFrameVolume("FutureMSPartition", Trk::MS)) return 29;
  if (isMuonFrameVolume("InDet::Detectors::Pixel::Barrel", Trk::ID)
      || isMuonFrameVolume("Calo::Detectors::LAr::PositiveEndcap", Trk::Calo)
      || isMuonFrameVolume("MM_1-M1L1", Trk::ID)) return 30;
  for (double z : {-24000., -7500., 7500., 24000.}) {
    const auto expected = z > 0. ? MuonFrameRegion::EndcapA : MuonFrameRegion::EndcapC;
    if (muonFrameRegion("Muon::Partition", z) != expected) return 31;
  }
  if (muonFrameRegion("Detectors::Barrel000001", -5000.) != MuonFrameRegion::Barrel
      || muonFrameRegion("Muons::Detectors::NegativeDiskShield", -6700.) != MuonFrameRegion::EndcapC
      || muonFrameRegion("Muons::Detectors::PositiveDiskShield", 6700.) != MuonFrameRegion::EndcapA
      || muonFrameRegion("Muon::Partition", 0.) != MuonFrameRegion::Barrel) return 32;
  if (muonFrameColour(0) == 0 || muonFrameColour(12) != 12) return 33;
  for (const auto* name : {"ForwardShield", "ToroidShield", "DiskShield", "JFSH_JFSOctogon_main_envelope",
                          "JNSH_tx1som_element1_envelope", "JTSH_Plugs_envelope", "JTC_JTCB_BottomBigTube_envelope", "JF06", "JD_PAD"})
    if (!isMuonShielding(name)) return 34;
  for (const auto* name : {"Jacks_4", "JOINING_BAR3", "Feet", "MM_1-M1L1", "sTGC_1-QL1P", "ECT", ""})
    if (isMuonShielding(name)) return 35;
  for (const auto* name : {"Feet", "Feet_1", "FeetStdFeet", "FeetConnFeet", "StdFeet", "ExtrFeet", "ConnFeet",
                           "Standard_Bottom_Plate_envelope", "Standard_Girder1_Plate2",
                           "Extremity_Rail_SupportUni1", "Extremity_Girder", "Extremiy_Feet"})
    if (muonGroup(name) != MuonGroup::Feet) return 38;
  for (const auto* name : {"RUN2_Services", "Jacks_4", "JOINING_BAR3", "NewSmallWheel",
                           "ServicesFeet", "TubeSupport", "Infrastructure_Feet_1", "Right_Feet", ""})
    if (muonGroup(name) != MuonGroup::Other) return 39;
  if (muonGroup("Rail") != MuonGroup::Rails || muonGroup("TBWH") != MuonGroup::Rails ||
      muonGroup("ToroidShield") != MuonGroup::Shielding || muonGroup("T1F") != MuonGroup::TGC ||
      muonGroup("BAR_Toroid") != MuonGroup::BarrelToroid ||
      muonGroup("ECT_Toroids") != MuonGroup::EndcapToroid) return 40;
  // Navigation signatures must not leak shield partitions into the ID display.
  if (isInnerDetectorVolume("Muons::Detectors::NegativeOuterShield000000", Trk::ID)
      || isInnerDetectorVolume("Detectors::PositiveOuterWheel000000", Trk::BeamPipe)
      || !isInnerDetectorVolume("InDet::BeamPipe", Trk::BeamPipe)) return 36;
  // Side selection follows actual position, not an inherited name.
  if (muonFrameRegion("Muons::Detectors::NegativeDiskShield", 6700.) != MuonFrameRegion::EndcapA) return 37;
  // Reproduce the current ID enclosure geometry without depending on names.
  Trk::HomogeneousLayerMaterial material;
  auto cylinderBounds = std::make_shared<Trk::CylinderBounds>(1100., 2800.);
  Trk::CylinderLayer barrel(cylinderBounds, material, 1., nullptr, Trk::passive);
  if (passiveLayerRegion(barrel) != PassiveRegion::Barrel) return 9;
  // An active simplified detector layer must retain its detector grouping.
  Trk::CylinderLayer active(cylinderBounds, material, 1.);
  if (passiveLayerRegion(active) != PassiveRegion::None) return 10;
  // Material-only layers with old active defaults can be used as fallback
  // only when no detector volume category matched.
  if (passiveLayerRegion(active, true) != PassiveRegion::Barrel) return 11;
  auto discBounds = std::make_shared<Trk::DiscBounds>(0., 1150.);
  for (double z : {-3450., -3000., 3000., 3450.}) {
    Trk::DiscLayer disc(Amg::Transform3D(Amg::Translation3D(0.,0.,z)),
      discBounds, material, 1., nullptr, Trk::passive);
    const auto expected = z > 0. ? PassiveRegion::EndcapA : PassiveRegion::EndcapC;
    if (passiveLayerRegion(disc) != expected) return 12;
  }
  Trk::DiscLayer central(Amg::Transform3D::Identity(), discBounds, material,
    1., nullptr, Trk::passive);
  if (passiveLayerRegion(central) != PassiveRegion::None) return 13;
  const Amg::Transform3D tilted(Amg::Translation3D(0.,0.,3000.) *
    Amg::AngleAxis3D(0.5*M_PI, Amg::Vector3D::UnitY()));
  Trk::DiscLayer tiltedDisc(tilted, discBounds, material, 1., nullptr, Trk::passive);
  if (passiveLayerRegion(tiltedDisc) != PassiveRegion::None) return 14;
  SoDB::init();
  auto* group = new SoSwitch;
  group->ref();
  group->whichChild = SO_SWITCH_NONE;
  group->addChild(new SoSeparator);
  if (hasDisplayableShape(group)) return 7;
  group->addChild(new SoCube);
  // Availability must work before the user enables a group, including when
  // its first child is an empty helper separator.
  if (!hasDisplayableShape(group)) return 8;
  group->unref();
  return 0;
}
