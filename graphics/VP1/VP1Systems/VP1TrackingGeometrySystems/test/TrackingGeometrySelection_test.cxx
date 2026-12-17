// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#include "TrackingGeometrySelection.h"
#include <Inventor/SoDB.h>
#include <Inventor/SoInteraction.h>
#include <Inventor/SoPickedPoint.h>
#include <Inventor/actions/SoRayPickAction.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSelection.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/nodes/SoPickStyle.h>
#include <iostream>
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Failed at line " << __LINE__ << '\n'; return 1; } } while (false)
int main()
{
  SoDB::init();
  SoInteraction::init();
  VP1TrackingGeometry::SelectionRegistry registry;
  auto* root = new SoSelection;
  root->ref();
  auto* pickStyle = new SoPickStyle;
  root->addChild(pickStyle);
  auto* category = new SoSwitch;
  category->whichChild = SO_SWITCH_ALL;
  root->addChild(category);
  auto* shared = new SoCube;
  auto* first = static_cast<SoSwitch*>(registry.add(shared, "first instance: cylinder bounds"));
  auto* second = static_cast<SoSwitch*>(registry.add(shared, "second instance: cylinder bounds"));
  category->addChild(first);
  auto* translated = new SoSeparator;
  auto* translation = new SoTranslation;
  translation->translation.setValue(4.f,0.f,0.f);
  translated->addChild(translation);
  translated->addChild(second);
  category->addChild(translated);
  auto pick = [&](float x) {
    SoRayPickAction action(SbViewportRegion(100,100));
    action.setRay(SbVec3f(x,0,10), SbVec3f(0,0,-1));
    action.apply(root);
    return registry.find(action.getPickedPoint() ? action.getPickedPoint()->getPath() : nullptr);
  };
  CHECK(registry.add(nullptr, "unsupported") == nullptr);
  CHECK(!registry.find(nullptr).node);
  CHECK(pick(0).node == first);
  CHECK(pick(4).node == second);
  CHECK(pick(0).details.startsWith("first instance"));
  // Match the production callback: relocate the highlight to the complete
  // instance instead of selecting just the clicked shape below it.
  root->addSelectionCallback([](void* data, SoPath* path) {
    auto* selections = static_cast<VP1TrackingGeometry::SelectionRegistry*>(data);
    const auto object = selections->find(path);
    if (object.node) path->truncate(object.pathIndex+1);
  }, &registry);
  {
    SoRayPickAction action(SbViewportRegion(100,100));
    action.setRay(SbVec3f(4,0,10), SbVec3f(0,0,-1));
    action.apply(root);
    CHECK(action.getPickedPoint());
    root->select(action.getPickedPoint()->getPath());
    CHECK(root->getNumSelected() == 1);
    CHECK(root->getPath(0)->getTail() == second);
    CHECK(registry.find(root->getPath(0)).node == second);
    root->deselectAll();
  }
  first->whichChild = SO_SWITCH_NONE;
  CHECK(registry.hiddenCount() == 1);
  CHECK(!pick(0).node);
  CHECK(pick(4).node == second);
  registry.restore();
  CHECK(registry.hiddenCount() == 0);
  CHECK(pick(0).node == first);
  // Restoring per-object switches must not enable a disabled category.
  category->whichChild = SO_SWITCH_NONE;
  registry.restore();
  CHECK(category->whichChild.getValue() == SO_SWITCH_NONE);
  CHECK(!pick(0).node);
  category->whichChild = SO_SWITCH_ALL;
  pickStyle->style = SoPickStyle::UNPICKABLE;
  CHECK(!pick(4).node);
  pickStyle->style = SoPickStyle::SHAPE;
  CHECK(pick(4).node == second);
  // Paths into other systems must not resolve to TrkGeo objects.
  auto* unrelated = new SoPath(root);
  unrelated->ref();
  CHECK(!registry.find(unrelated).node);
  unrelated->unref();
  registry.clear();
  CHECK(!pick(0).node);
  CHECK(registry.hiddenCount() == 0);
  root->unref();
  return 0;
}
