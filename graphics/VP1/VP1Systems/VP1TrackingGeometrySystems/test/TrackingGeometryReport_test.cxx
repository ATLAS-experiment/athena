// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#include "TrackingGeometryReport.h"
#include "TrkGeometry/TrackingVolume.h"
#include "TrkVolumes/CylinderVolumeBounds.h"
#include <memory>
int main()
{
  VP1TrackingGeometry::RetrievalVolumeReport report;
  auto bounds = std::make_shared<Trk::CylinderVolumeBounds>(10.,20.,30.);
  Trk::TrackingVolume first(nullptr, bounds), second(nullptr, bounds);
  report.record(nullptr, "Inner Detector", "invalid");
  report.record(&first, "Inner Detector", "same-name | centre=(0,0,0) mm");
  // The second traversal must not count or reclassify the same object.
  report.record(&first, "Muon Spectrometer", "duplicate");
  report.record(&second, "Muon Spectrometer", "same-name | centre=(0,0,100) mm");
  if (report.visited.size() != 2 || report.inventory.size() != 2) return 1;
  if (report.counts["Inner Detector"] != 1 || report.counts["Muon Spectrometer"] != 1) return 2;
  if (report.counts["Calorimeter"] != 0) return 3;
  // Keep the compact counts separate so callers can place all summaries and
  // warnings before a potentially very long inventory.
  if (report.summaryText().contains("same-name")) return 8;
  const QString snapshot = report.summaryText() + "\n\n" + report.inventoryText();
  if (!snapshot.contains("Unique tracking volumes: 2") || snapshot.contains("duplicate")) return 4;
  if (snapshot.count("same-name") != 2 || !snapshot.contains("Calorimeter: 0")) return 5;
  // Resetting the collector must not change a retained export snapshot.
  report = {};
  if (!report.visited.empty()) return 6;
  if (!snapshot.contains("centre=(0,0,100) mm")) return 7;
  return 0;
}
