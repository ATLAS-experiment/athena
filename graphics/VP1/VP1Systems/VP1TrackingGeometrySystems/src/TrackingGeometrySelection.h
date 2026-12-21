// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef VP1_TRACKINGGEOMETRY_SELECTION_H
#define VP1_TRACKINGGEOMETRY_SELECTION_H
#include <Inventor/SoPath.h>
#include <Inventor/nodes/SoSwitch.h>
#include <QString>
#include <map>
namespace VP1TrackingGeometry {
// Each displayed instance has its own switch, even when source geometry is shared.
// Store text snapshots rather than retaining conditions-object pointers.
class SelectionRegistry {
public:
  struct Object { SoSwitch* node{}; QString details; int pathIndex{}; };
  SelectionRegistry() = default;
  SelectionRegistry(const SelectionRegistry&) = delete;
  SelectionRegistry& operator=(const SelectionRegistry&) = delete;
  ~SelectionRegistry() { clear(); }
  SoNode* add(SoNode* geometry, const QString& details) {
    if (!geometry) return nullptr;
    auto* instance = new SoSwitch;
    instance->ref();
    instance->whichChild = SO_SWITCH_ALL;
    instance->addChild(geometry);
    m_objects.emplace(instance, details);
    return instance;
  }
  Object find(const SoPath* path) const {
    if (path) for (int i = path->getLength()-1; i >= 0; --i) {
      if (!path->getNode(i)->isOfType(SoSwitch::getClassTypeId())) continue;
      const auto it = m_objects.find(static_cast<SoSwitch*>(path->getNode(i)));
      if (it != m_objects.end())
        return {static_cast<SoSwitch*>(it->first), it->second, i};
    }
    return {nullptr, {}, -1};
  }
  void restore() {
    for (const auto& entry : m_objects) entry.first->whichChild = SO_SWITCH_ALL;
  }
  unsigned int hiddenCount() const {
    unsigned int count = 0;
    for (const auto& entry : m_objects)
      if (entry.first->whichChild.getValue() == SO_SWITCH_NONE) ++count;
    return count;
  }
  void clear() {
    for (const auto& entry : m_objects) entry.first->unref();
    m_objects.clear();
  }
private:
  std::map<SoSwitch*, QString> m_objects;
};
}
#endif
