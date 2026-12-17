// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef VP1_TRACKINGGEOMETRYREPORT_H
#define VP1_TRACKINGGEOMETRYREPORT_H
#include <QString>
#include <QStringList>
#include <QMap>
#include <set>
namespace Trk { class TrackingVolume; }
namespace VP1TrackingGeometry {
// A volume can be visited by both the static and muon traversals. Count each
// object once; different objects with the same name remain separate entries.
struct RetrievalVolumeReport {
  std::set<const Trk::TrackingVolume*> visited;
  QMap<QString, unsigned int> counts{{"Inner Detector",0}, {"Calorimeter",0},
                                    {"Muon Spectrometer",0}, {"Other / containers",0}};
  QStringList inventory;
  void record(const Trk::TrackingVolume* volume, const QString& subsystem,
              const QString& details) {
    if (!volume || !visited.insert(volume).second) return;
    ++counts[subsystem];
    inventory << subsystem + " | " + details;
  }
  QString summary() const {
    QStringList lines;
    for (auto it=counts.cbegin(); it!=counts.cend(); ++it)
      lines << QString("%1: %2").arg(it.key()).arg(it.value());
    return lines.join("\n");
  }
  QString summaryText() const {
    return QString("Unique tracking volumes: %1\n").arg(visited.size()) + summary() +
      "\nCounts include container, gap and detector volumes; they are not counts of physical detector components.\n"
      "Repeated traversal visits are counted once. Equal names do not imply equal objects.";
  }
  QString inventoryText() const {
    return "Volume inventory (subsystem | name, centre in mm, bounds, builder colour code)\n" + inventory.join("\n");
  }
};
}
#endif
