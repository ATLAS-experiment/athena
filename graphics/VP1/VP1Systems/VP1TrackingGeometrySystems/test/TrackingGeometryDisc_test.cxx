// Copyright (C) 2026 CERN for the benefit of the ATLAS collaboration
#include "GeoPrimitives/GeoPrimitives.h"
#include "TrackingGeometryDisc.h"
#include <Inventor/SoDB.h>
#include <Inventor/SoPickedPoint.h>
#include <Inventor/actions/SoRayPickAction.h>
#include <cmath>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>

bool hit(SoNode* node, float x, float y, bool back, bool expected)
{
  SoRayPickAction pick{SbViewportRegion(100, 100)};
  pick.setRay(SbVec3f(x, y, back ? 0.f : 200.f), SbVec3f(0.f, 0.f, back ? 1.f : -1.f));
  pick.apply(node);
  const auto* point = pick.getPickedPoint();
  if (bool(point) != expected) return false;
  return !point || std::abs(point->getPoint()[2] - 100.f) < 0.001f;
}

int main()
{
  SoDB::init();
  for (bool sector : {false, true}) {
    const double averagePhi = sector ? 1.0 : 0.0;
    const double halfPhi = sector ? 0.3 : M_PI;
    Trk::DiscSurface surface(Amg::Transform3D(Amg::Translation3D(0., 0., 100.)),
      std::make_shared<Trk::DiscBounds>(10., 20., averagePhi, halfPhi));
    SoSFInt32 outlines;
    outlines = SO_SWITCH_ALL;
    SoSeparator* node = VP1TrackingGeometry::discLayer(surface, &outlines);
    node->ref();
    for (bool back : {false, true}) {
      if (!hit(node, 15*std::cos(averagePhi), 15*std::sin(averagePhi), back, true)) return 1;
      if (!hit(node, 0.f, 0.f, back, false)) return 2; // central hole
      if (!hit(node, 30.f, 0.f, back, false)) return 3;
      if (sector && !hit(node, 15.f, 0.f, back, false)) return 4;
    }
    SoSearchAction search;
    search.setType(SoSwitch::getClassTypeId());
    search.apply(node);
    if (!search.getPath()) return 5;
    auto* outline = static_cast<SoSwitch*>(search.getPath()->getTail());
    if (outline->whichChild.getValue() != SO_SWITCH_ALL) return 6;
    outlines = SO_SWITCH_NONE;
    if (outline->whichChild.getValue() != SO_SWITCH_NONE) return 7;
    if (!hit(node, 15*std::cos(averagePhi), 15*std::sin(averagePhi), false, true)) return 8;
    search.reset();
    node->unref();
  }
  for (bool trapezoid : {false, true}) {
    std::shared_ptr<const Trk::SurfaceBounds> bounds;
    if (trapezoid) bounds = std::make_shared<Trk::TrapezoidBounds>(5., 10., 15.);
    else bounds = std::make_shared<Trk::RectangleBounds>(10., 15.);
    Trk::PlaneSurface surface(Amg::Transform3D(Amg::Translation3D(0., 0., 100.)), bounds);
    SoSeparator* node = VP1TrackingGeometry::planeSurface(surface);
    if (!node) return 9;
    node->ref();
    for (bool back : {false, true}) {
      if (!hit(node, 0.f, 0.f, back, true)) return 10;
      if (!hit(node, 30.f, 0.f, back, false)) return 11;
    }
    node->unref();
  }
  for (bool sector : {false, true}) {
    Trk::CylinderSurface surface(Amg::Transform3D::Identity(), 10., sector ? 0.4 : M_PI, 20.);
    SoSFInt32 outlines;
    outlines = SO_SWITCH_ALL;
    SoSFEnum lighting;
    lighting = SoLightModel::BASE_COLOR;
    SoSeparator* node = VP1TrackingGeometry::cylinderSurface(surface, &outlines, SbColor(1.f,1.f,1.f), &lighting);
    node->ref();
    // The fill must use inherited material colour without angle-dependent
    // headlight shading, and the axial silhouette must not be painted black.
    SoSearchAction lights;
    lights.setType(SoLightModel::getClassTypeId());
    lights.setInterest(SoSearchAction::ALL);
    lights.apply(node);
    if (lights.getPaths().getLength() != 2) return 22;
    for (int i = 0; i < lights.getPaths().getLength(); ++i) {
      auto* light = static_cast<SoLightModel*>(lights.getPaths()[i]->getTail());
      if (light->model.getValue() != SoLightModel::BASE_COLOR) return 23;
    }
    auto* fillLighting = static_cast<SoLightModel*>(lights.getPaths()[0]->getTail());
    auto* outlineLighting = static_cast<SoLightModel*>(lights.getPaths()[1]->getTail());
    lighting = SoLightModel::PHONG;
    if (fillLighting->model.getValue() != SoLightModel::PHONG ||
        outlineLighting->model.getValue() != SoLightModel::BASE_COLOR) return 28;
    lighting = SoLightModel::BASE_COLOR;
    if (fillLighting->model.getValue() != SoLightModel::BASE_COLOR) return 29;
    lights.reset();
    SoSearchAction colour;
    colour.setType(SoBaseColor::getClassTypeId());
    colour.apply(node);
    if (!colour.getPath()) return 24;
    const auto rgb = static_cast<SoBaseColor*>(colour.getPath()->getTail())->rgb[0];
    if (rgb[0] < 0.8f || rgb[1] < 0.8f || rgb[2] < 0.8f) return 25;
    colour.reset();

    for (bool inside : {false, true}) {
      SoRayPickAction pick{SbViewportRegion(100, 100)};
      pick.setRay(SbVec3f(inside ? 0.f : 100.f, 0.f, 0.f),
                  SbVec3f(inside ? 1.f : -1.f, 0.f, 0.f));
      pick.apply(node);
      const auto* point = pick.getPickedPoint();
      if (!point || std::abs(point->getPoint()[0] - 10.f) > 0.001f) return 12;
    }
    SoRayPickAction axial{SbViewportRegion(100, 100)};
    axial.setRay(SbVec3f(0.f, 0.f, 100.f), SbVec3f(0.f, 0.f, -1.f));
    axial.apply(node);
    if (axial.getPickedPoint()) return 13; // no artificial end caps
    outlines = SO_SWITCH_NONE;
    node->unref();
  }
  // Actual layer thickness must determine extent, independently of the
  // reference surface and its outline setting.
  Trk::DiscSurface disc(Amg::Transform3D(Amg::Translation3D(0.,0.,100.)), 10., 20.);
  Trk::CylinderSurface cylinder(Amg::Transform3D::Identity(), 10., 20.);
  Trk::PlaneSurface plane(Amg::Transform3D(Amg::Translation3D(0.,0.,100.)), 10., 15.);
  for (const Trk::Surface* surface : {static_cast<const Trk::Surface*>(&disc),
                                    static_cast<const Trk::Surface*>(&cylinder),
                                    static_cast<const Trk::Surface*>(&plane)}) {
    if (VP1TrackingGeometry::thicknessEnvelope(*surface, 0.)) return 14;
    if (VP1TrackingGeometry::thicknessEnvelope(*surface, -1.)) return 15;
    SoSFInt32 visibility;
    visibility = SO_SWITCH_NONE;
    SoSeparator* extent = VP1TrackingGeometry::thicknessEnvelope(*surface, 4., &visibility);
    if (!extent) return 16;
    extent->ref();
    SoGetBoundingBoxAction bounds{SbViewportRegion(100,100)};
    bounds.apply(extent);
    if (!bounds.getBoundingBox().isEmpty()) return 17;
    visibility = SO_SWITCH_ALL;
    bounds.apply(extent);
    const auto& box = bounds.getBoundingBox();
    if (surface == &cylinder) {
      if (std::abs(box.getMin()[0]+12.f)>0.001f || std::abs(box.getMax()[0]-12.f)>0.001f) return 18;
      if (std::abs(box.getMax()[2]-20.f)>0.001f) return 19;
    } else if (std::abs(box.getMin()[2]-98.f)>0.001f || std::abs(box.getMax()[2]-102.f)>0.001f) return 20;
    // Filled envelopes must be pickable on a cap, unlike the reference
    // cylinder (which has no cap) and the former wireframe extent.
    SoRayPickAction cap{SbViewportRegion(100,100)};
    cap.setRay(SbVec3f(surface == &plane ? 0.f : 11.f, 0.f, 200.f), SbVec3f(0,0,-1));
    cap.apply(extent);
    if (!cap.getPickedPoint()) return 42;
    const float expectedZ = surface == &cylinder ? 20.f : 102.f;
    if (std::abs(cap.getPickedPoint()->getPoint()[2]-expectedZ)>0.001f) return 43;
    visibility = SO_SWITCH_NONE;
    bounds.apply(extent);
    if (!bounds.getBoundingBox().isEmpty()) return 21;
    extent->unref();
  }
  // The outline colour must follow the actual material hue for every
  // standard tracking-surface mesh, rather than a fixed grey/white palette.
  for (const Trk::Surface* surface : {static_cast<const Trk::Surface*>(&disc),
                                    static_cast<const Trk::Surface*>(&cylinder),
                                    static_cast<const Trk::Surface*>(&plane)}) {
    SoSFInt32 outlines;
    outlines = SO_SWITCH_ALL;
    VP1TrackingGeometry::OutlineColourOverride overrideColour;
    if (overrideColour.mode.getValue() != 0) return 30;
    SoSeparator* node = VP1TrackingGeometry::trackingSurface(*surface, &outlines, SbColor(0.f, 0.5f, 1.f), nullptr, &overrideColour);
    node->ref();
    SoSearchAction colours;
    colours.setType(SoBaseColor::getClassTypeId());
    colours.apply(node);
    if (!colours.getPath()) return 26;
    const auto colour = static_cast<SoBaseColor*>(colours.getPath()->getTail())->rgb[0];
    if (std::abs(colour[0]-0.4f)>0.0001f || std::abs(colour[1]-0.7f)>0.0001f || std::abs(colour[2]-1.f)>0.0001f) return 27;
    colours.reset();
    overrideColour.mode = 1;
    colours.setType(SoBaseColor::getClassTypeId());
    colours.apply(node);
    if (!colours.getPath()) return 34;
    auto custom = static_cast<SoBaseColor*>(colours.getPath()->getTail())->rgb[0];
    if (std::abs(custom[0]-0.9f)>0.0001f || std::abs(custom[1]-0.9f)>0.0001f || std::abs(custom[2]-0.9f)>0.0001f) return 31;
    overrideColour.colour.setValue(0.2f, 0.3f, 0.4f);
    custom = static_cast<SoBaseColor*>(colours.getPath()->getTail())->rgb[0];
    if (std::abs(custom[0]-0.2f)>0.0001f || std::abs(custom[1]-0.3f)>0.0001f || std::abs(custom[2]-0.4f)>0.0001f) return 32;
    colours.reset();
    overrideColour.mode = 0;
    colours.setType(SoBaseColor::getClassTypeId());
    colours.apply(node);
    if (!colours.getPath()) return 35;
    const auto restored = static_cast<SoBaseColor*>(colours.getPath()->getTail())->rgb[0];
    if (std::abs(restored[0]-0.4f)>0.0001f || std::abs(restored[1]-0.7f)>0.0001f || std::abs(restored[2]-1.f)>0.0001f) return 33;
    colours.reset();
    node->unref();
  }
  return 0;
}
