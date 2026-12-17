// Copyright (C) 2026 CERN for the benefit of the ATLAS collaboration
#ifndef VP1_TRACKINGGEOMETRYDISC_H
#define VP1_TRACKINGGEOMETRYDISC_H

#include "TrkSurfaces/DiscSurface.h"
#include "TrkSurfaces/DiscBounds.h"
#include "TrkSurfaces/PlaneSurface.h"
#include "TrkSurfaces/CylinderSurface.h"
#include "TrkSurfaces/CylinderBounds.h"
#include "TrkSurfaces/RectangleBounds.h"
#include "TrkSurfaces/TrapezoidBounds.h"
#include "VP1Utils/VP1LinAlgUtils.h"
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/nodes/SoShapeHints.h>
#include <Inventor/nodes/SoIndexedFaceSet.h>
#include <Inventor/nodes/SoVertexProperty.h>
#include <Inventor/nodes/SoIndexedLineSet.h>
#include <Inventor/nodes/SoPolygonOffset.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoPickStyle.h>
#include <Inventor/nodes/SoSwitch.h>
#include <Inventor/fields/SoSFInt32.h>
#include <Inventor/fields/SoMFColor.h>
#include <cmath>
#include <algorithm>
#include <utility>
#include <vector>

namespace VP1TrackingGeometry {
struct OutlineColourOverride {
  SoSFInt32 mode; // 0: lighter surface colour; 1: custom colour
  SoMFColor colour;
  OutlineColourOverride() { mode.setValue(0); colour.setValue(0.9f, 0.9f, 0.9f); }
};
// Keep the fill slightly behind its border in depth-buffer space. This
// preserves a single mathematical surface without moving detector geometry.
inline SoSeparator* outlinedSurface(const Trk::Surface& surface,
                                    SoIndexedFaceSet* faces,
                                    SoIndexedLineSet* lines,
                                    SoSFInt32* outlineVisibility,
                                    bool constantColour = false,
                                    const SbColor& baseColour = SbColor(1.f, 1.f, 1.f),
                                    SoSFEnum* cylinderLighting = nullptr,
                                    OutlineColourOverride* overrideColour = nullptr)
{
  auto* root = new SoSeparator;
  root->addChild(VP1LinAlgUtils::toSoTransform(surface.transform()));
  auto* hints = new SoShapeHints;
  hints->vertexOrdering = SoShapeHints::COUNTERCLOCKWISE;
  hints->shapeType = SoShapeHints::UNKNOWN_SHAPE_TYPE;
  hints->faceType = SoShapeHints::CONVEX;
  root->addChild(hints);
  auto* fill = new SoSeparator;
  if (constantColour) {
    // The headlight is perpendicular to radial normals in an axial view.
    // Preserve the tracking material colour instead of darkening the wall.
    auto* light = new SoLightModel;
    light->model = SoLightModel::BASE_COLOR;
    if (cylinderLighting) light->model.connectFrom(cylinderLighting);
    fill->addChild(light);
  }
  auto* offset = new SoPolygonOffset;
  offset->factor = 1.0f;
  offset->units = 1.0f;
  offset->styles = SoPolygonOffset::FILLED;
  fill->addChild(offset);
  fill->addChild(faces);
  root->addChild(fill);
  auto* outline = new SoSwitch;
  outline->whichChild = SO_SWITCH_ALL;
  if (outlineVisibility) outline->whichChild.connectFrom(outlineVisibility);
  auto* border = new SoSeparator;
  auto* light = new SoLightModel;
  light->model = SoLightModel::BASE_COLOR;
  border->addChild(light);
  // Light, unlit contours remain distinct from the surface fill and visible
  // against the background, including a cylinder's axial silhouette.
  auto* colour = new SoBaseColor;
  colour->rgb.setValue(0.6f*baseColour[0] + 0.4f,
                       0.6f*baseColour[1] + 0.4f,
                       0.6f*baseColour[2] + 0.4f);
  if (overrideColour) {
    auto* selectColour = new SoSwitch;
    selectColour->whichChild.connectFrom(&overrideColour->mode);
    selectColour->addChild(colour);
    auto* custom = new SoBaseColor;
    custom->rgb.connectFrom(&overrideColour->colour);
    selectColour->addChild(custom);
    border->addChild(selectColour);
  } else border->addChild(colour);
  auto* pick = new SoPickStyle;
  pick->style = SoPickStyle::UNPICKABLE;
  border->addChild(pick);
  border->addChild(lines);
  outline->addChild(border);
  root->addChild(outline);
  return root;
}

// A tracking layer is a mathematical surface, not a thin solid with two caps.
inline SoSeparator* discLayer(const Trk::DiscSurface& surface,
                              SoSFInt32* outlineVisibility = nullptr,
                              const SbColor& baseColour = SbColor(1.f, 1.f, 1.f),
                              OutlineColourOverride* overrideColour = nullptr)
{
  const auto* bounds = dynamic_cast<const Trk::DiscBounds*>(&surface.bounds());
  if (!bounds) return nullptr;
  constexpr int segments = 128;
  auto* vertices = new SoVertexProperty;
  const double halfPhi = bounds->halfPhiSector();
  for (int i = 0; i <= segments; ++i) {
    const double phi = bounds->averagePhi() - halfPhi + 2.0 * halfPhi * i / segments;
    vertices->vertex.set1Value(2*i, bounds->rMin()*std::cos(phi), bounds->rMin()*std::sin(phi), 0.0f);
    vertices->vertex.set1Value(2*i+1, bounds->rMax()*std::cos(phi), bounds->rMax()*std::sin(phi), 0.0f);
  }
  vertices->normal.set1Value(0, 0.0f, 0.0f, 1.0f);
  vertices->normalBinding = SoVertexProperty::OVERALL;
  auto* faces = new SoIndexedFaceSet;
  faces->vertexProperty = vertices;
  for (int i = 0; i < segments; ++i) {
    const int32_t indices[]{2*i, 2*i+1, 2*i+3, 2*i+2, -1};
    faces->coordIndex.setValues(5*i, 5, indices);
  }
  auto* lines = new SoIndexedLineSet;
  lines->vertexProperty = vertices;
  int next = 0;
  for (int radius = 0; radius < 2; ++radius) {
    if (radius == 0 && bounds->rMin() == 0.0) continue;
    for (int i = 0; i <= segments; ++i) lines->coordIndex.set1Value(next++, 2*i+radius);
    lines->coordIndex.set1Value(next++, -1);
  }
  if (halfPhi < M_PI) {
    const int32_t edges[]{0, 1, -1, 2*segments, 2*segments+1, -1};
    lines->coordIndex.setValues(next, 6, edges);
  }
  return outlinedSurface(surface, faces, lines, outlineVisibility, false, baseColour, nullptr, overrideColour);
}

// Pixel/SCT modules also need a single face: the old thin boxes suffer from
// depth competition and opposite front/back shading in distant views.
inline SoSeparator* planeSurface(const Trk::PlaneSurface& surface,
                                 SoSFInt32* outlineVisibility = nullptr,
                              const SbColor& baseColour = SbColor(1.f, 1.f, 1.f),
                              OutlineColourOverride* overrideColour = nullptr)
{
  double lowerX, upperX, halfY;
  if (const auto* rectangle = dynamic_cast<const Trk::RectangleBounds*>(&surface.bounds())) {
    lowerX = upperX = rectangle->halflengthPhi();
    halfY = rectangle->halflengthEta();
  } else if (const auto* trapezoid = dynamic_cast<const Trk::TrapezoidBounds*>(&surface.bounds())) {
    lowerX = trapezoid->minHalflengthPhi();
    upperX = trapezoid->maxHalflengthPhi();
    halfY = trapezoid->halflengthEta();
  } else return nullptr;
  auto* vertices = new SoVertexProperty;
  vertices->vertex.set1Value(0, -lowerX, -halfY, 0.f);
  vertices->vertex.set1Value(1, lowerX, -halfY, 0.f);
  vertices->vertex.set1Value(2, upperX, halfY, 0.f);
  vertices->vertex.set1Value(3, -upperX, halfY, 0.f);
  vertices->normal.set1Value(0, 0.f, 0.f, 1.f);
  vertices->normalBinding = SoVertexProperty::OVERALL;
  auto* faces = new SoIndexedFaceSet;
  faces->vertexProperty = vertices;
  const int32_t face[]{0, 1, 2, 3, -1};
  faces->coordIndex.setValues(0, 5, face);
  auto* lines = new SoIndexedLineSet;
  lines->vertexProperty = vertices;
  const int32_t border[]{0, 1, 2, 3, 0, -1};
  lines->coordIndex.setValues(0, 6, border);
  return outlinedSurface(surface, faces, lines, outlineVisibility, false, baseColour, nullptr, overrideColour);
}


// A barrel layer has one cylindrical wall at its tracking radius, with no
// second skin or artificial end caps to compete for depth-buffer precision.
inline SoSeparator* cylinderSurface(const Trk::CylinderSurface& surface,
                                    SoSFInt32* outlineVisibility = nullptr,
                              const SbColor& baseColour = SbColor(1.f, 1.f, 1.f),
                                     SoSFEnum* cylinderLighting = nullptr,
                                    OutlineColourOverride* overrideColour = nullptr)
{
  const auto& bounds = surface.bounds();
  constexpr int segments = 128;
  auto* vertices = new SoVertexProperty;
  for (int i = 0; i <= segments; ++i) {
    const double phi = bounds.averagePhi() - bounds.halfPhiSector()
                     + 2.0*bounds.halfPhiSector()*i/segments;
    const float x = std::cos(phi), y = std::sin(phi);
    for (int end = 0; end < 2; ++end) {
      vertices->vertex.set1Value(2*i+end, bounds.r()*x, bounds.r()*y,
                                (end ? 1 : -1)*bounds.halflengthZ());
      vertices->normal.set1Value(2*i+end, x, y, 0.f);
    }
  }
  vertices->normalBinding = SoVertexProperty::PER_VERTEX_INDEXED;
  auto* faces = new SoIndexedFaceSet;
  faces->vertexProperty = vertices;
  for (int i = 0; i < segments; ++i) {
    const int32_t face[]{2*i, 2*i+2, 2*i+3, 2*i+1, -1};
    faces->coordIndex.setValues(5*i, 5, face);
  }
  auto* lines = new SoIndexedLineSet;
  lines->vertexProperty = vertices;
  int next = 0;
  for (int end = 0; end < 2; ++end) {
    for (int i = 0; i <= segments; ++i) lines->coordIndex.set1Value(next++, 2*i+end);
    lines->coordIndex.set1Value(next++, -1);
  }
  if (bounds.halfPhiSector() < M_PI) {
    const int32_t edges[]{0, 1, -1, 2*segments, 2*segments+1, -1};
    lines->coordIndex.setValues(next, 6, edges);
  }
  return outlinedSurface(surface, faces, lines, outlineVisibility, true, baseColour, cylinderLighting, overrideColour);
}

inline SoSeparator* trackingSurface(const Trk::Surface& surface, SoSFInt32* outlineVisibility,
                                     const SbColor& baseColour = SbColor(1.f, 1.f, 1.f),
                                     SoSFEnum* cylinderLighting = nullptr,
                                    OutlineColourOverride* overrideColour = nullptr)
{
  if (const auto* disc = dynamic_cast<const Trk::DiscSurface*>(&surface))
    return discLayer(*disc, outlineVisibility, baseColour, overrideColour);
  if (const auto* cylinder = dynamic_cast<const Trk::CylinderSurface*>(&surface))
    return cylinderSurface(*cylinder, outlineVisibility, baseColour, cylinderLighting, overrideColour);
  if (const auto* plane = dynamic_cast<const Trk::PlaneSurface*>(&surface))
    return planeSurface(*plane, outlineVisibility, baseColour, overrideColour);
  return nullptr;
}


// Closed layer envelope using Athena's geometric layer thickness.
// The material-equivalent thickness is deliberately not used here.
inline SoSeparator* thicknessEnvelope(const Trk::Surface& surface, double thickness,
                                      SoSFInt32* visibility = nullptr,
                                      SoSFInt32* outlines = nullptr,
                                      const SbColor& colour = SbColor(1.f, 1.f, 1.f),
                                      OutlineColourOverride* overrideColour = nullptr)
{
  if (!(thickness > 0.) || !std::isfinite(thickness)) return nullptr;
  const double half = 0.5*thickness;
  std::vector<SbVec3f> points;
  std::vector<int32_t> indices, edges;
  auto quad = [&](int a, int b, int c, int d) {
    indices.insert(indices.end(), {a,b,c,d,-1});
  };
  constexpr int segments = 128;
  double inner = 0., outer = 0., lowZ = 0., highZ = 0., phi0 = 0., span = 0.;
  bool round = false;
  if (const auto* disc = dynamic_cast<const Trk::DiscSurface*>(&surface)) {
    const auto* b = dynamic_cast<const Trk::DiscBounds*>(&disc->bounds());
    if (!b) return nullptr;
    inner = b->rMin(); outer = b->rMax(); lowZ = -half; highZ = half;
    phi0 = b->averagePhi()-b->halfPhiSector(); span = 2.*b->halfPhiSector();
    round = true;
  } else if (const auto* cylinder = dynamic_cast<const Trk::CylinderSurface*>(&surface)) {
    const auto& b = cylinder->bounds();
    inner = std::max(0., b.r()-half); outer = b.r()+half;
    lowZ = -b.halflengthZ(); highZ = b.halflengthZ();
    phi0 = b.averagePhi()-b.halfPhiSector(); span = 2.*b.halfPhiSector();
    round = true;
  }
  if (round) {
    // Four vertices per azimuth: inner/outer at the lower/upper end.
    for (int i=0; i<=segments; ++i) {
      const double phi = phi0+span*i/segments;
      for (const auto& rz : {std::pair<double,double>{inner,lowZ}, {outer,lowZ},
                             {inner,highZ}, {outer,highZ}})
        points.emplace_back(rz.first*std::cos(phi), rz.first*std::sin(phi), rz.second);
      if (i == segments) continue;
      const int k=4*i, n=k+4;
      quad(k+1,n+1,n+3,k+3); // outer wall
      if (inner > 0.) quad(n,k,k+2,n+2); // inner wall
      quad(k,n,n+1,k+1); // lower annulus
      quad(k+2,k+3,n+3,n+2); // upper annulus
    }
    for (int corner=0; corner<4; ++corner) {
      if (inner == 0. && corner%2 == 0) continue;
      for (int i=0; i<=segments; ++i) edges.push_back(4*i+corner);
      edges.push_back(-1);
    }
    if (span < 2.*M_PI) {
      quad(0,1,3,2);
      const int k=4*segments;
      quad(k+1,k,k+2,k+3);
      for (int k : {0,4*segments})
        edges.insert(edges.end(), {k,k+1,k+3,k+2,k,-1});
    }
  } else if (const auto* plane = dynamic_cast<const Trk::PlaneSurface*>(&surface)) {
    double lowerX, upperX, halfY;
    if (const auto* b = dynamic_cast<const Trk::RectangleBounds*>(&plane->bounds())) {
      lowerX=upperX=b->halflengthPhi(); halfY=b->halflengthEta();
    } else if (const auto* b = dynamic_cast<const Trk::TrapezoidBounds*>(&plane->bounds())) {
      lowerX=b->minHalflengthPhi(); upperX=b->maxHalflengthPhi(); halfY=b->halflengthEta();
    } else return nullptr;
    for (double z : {-half, half}) {
      points.emplace_back(-lowerX,-halfY,z); points.emplace_back(lowerX,-halfY,z);
      points.emplace_back(upperX,halfY,z); points.emplace_back(-upperX,halfY,z);
    }
    quad(3,2,1,0); quad(4,5,6,7);
    for (int i=0; i<4; ++i) {
      const int j=(i+1)%4;
      quad(i,j,j+4,i+4);
      edges.insert(edges.end(), {i,j,-1,i+4,j+4,-1,i,i+4,-1});
    }
  } else return nullptr;
  auto* vertices = new SoVertexProperty;
  vertices->vertex.setValues(0, points.size(), points.data());
  auto* faces = new SoIndexedFaceSet;
  faces->vertexProperty = vertices;
  faces->coordIndex.setValues(0, indices.size(), indices.data());
  auto* lines = new SoIndexedLineSet;
  lines->vertexProperty = vertices;
  lines->coordIndex.setValues(0, edges.size(), edges.data());
  auto* root = new SoSeparator;
  auto* enabled = new SoSwitch;
  enabled->whichChild = SO_SWITCH_NONE;
  if (visibility) enabled->whichChild.connectFrom(visibility);
  // Unlit fill retains the layer material colour from every viewing angle.
  enabled->addChild(outlinedSurface(surface, faces, lines, outlines, true,
                                    colour, nullptr, overrideColour));
  root->addChild(enabled);
  return root;
}

}
#endif
