// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#include "VP1HEPVis/nodes/SoTubs.h"
#include <Inventor/SoDB.h>
#include <Inventor/SoPrimitiveVertex.h>
#include <Inventor/actions/SoCallbackAction.h>
#include <cmath>
#include <iostream>
namespace {
struct Audit { unsigned triangles = 0, wrong = 0; double volume = 0.; };
void triangle(void* data, SoCallbackAction*, const SoPrimitiveVertex* a,
              const SoPrimitiveVertex* b, const SoPrimitiveVertex* c)
{
  auto& audit = *static_cast<Audit*>(data);
  const SbVec3f edge1 = b->getPoint()-a->getPoint();
  const SbVec3f edge2 = c->getPoint()-a->getPoint();
  const SbVec3f cross = edge1.cross(edge2);
  const SbVec3f normal = a->getNormal()+b->getNormal()+c->getNormal();
  ++audit.triangles;
  // Test geometric orientation against the supplied lighting normals, for
  // every triangle rather than only one triangle from each strip.
  if (cross.length() < 1.e-5f || cross.dot(normal) <= 0.f) ++audit.wrong;
  audit.volume += double(a->getPoint().dot(b->getPoint().cross(c->getPoint())))/6.;
}
bool check(float inner, float outer, float halfZ, float start, float angle)
{
  constexpr int divisions = 24;
  auto* tube = new SoTubs;
  tube->ref();
  tube->pRMin = inner; tube->pRMax = outer; tube->pDz = halfZ;
  tube->pSPhi = start; tube->pDPhi = angle; tube->pOverrideNPhi = divisions;
  Audit audit;
  SoCallbackAction callback;
  callback.addTriangleCallback(SoTubs::getClassTypeId(), triangle, &audit);
  callback.apply(tube);
  const bool full = std::abs(angle-2.*M_PI) < .01;
  const unsigned expected = (inner == 0.f ? 4 : 8)*divisions + (full ? 0 : 4);
  // The signed volume of this polygonal tube is known independently of
  // vertex order. It also checks that fixing winding preserves its shape.
  const double expectedVolume = double(outer*outer-inner*inner)*halfZ*
    divisions*std::sin(double(angle)/divisions);
  const bool valid = audit.wrong == 0 && audit.triangles == expected &&
    std::abs(audit.volume-expectedVolume) < expectedVolume*1.e-4;
  if (!valid) std::cerr << "rMin=" << inner << " halfZ=" << halfZ
    << " phi=" << start << '+' << angle << ": wrong=" << audit.wrong
    << "/" << audit.triangles << ", volume=" << audit.volume
    << " expected=" << expectedVolume << '\n';
  tube->unref();
  return valid;
}
}
int main()
{
  SoDB::init(); SoTubs::initClass();
  bool passed = true;
  // Both reported barrel-toroid envelopes, plus solid and sector cases.
  for (float halfZ : {1752.28f, 11727.28f})
    passed = check(535.f,550.f,halfZ,-M_PI,2.*M_PI) && passed;
  for (float inner : {0.f, 2.f})
    for (float start : {0.f, .73f})
      for (float angle : {float(M_PI/2.), float(1.5*M_PI), float(2.*M_PI)})
        passed = check(inner,5.f,7.f,start,angle) && passed;
  return passed ? 0 : 1;
}
