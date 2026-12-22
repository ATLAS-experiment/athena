/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <memory>

#include "../src/AODSysCommonData.h"
#include "../src/IParticleCollHandle_TrackParticle.h"
#include "../src/IParticleHandle_TrackParticle.h"
#include "VP1AODSystems/AODSystemController.h"
#include "VP1Base/VP1CustomTourEditor.h"
#include "xAODTracking/TrackParticle.h"

#include <Inventor/SoInteraction.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/nodes/SoLineSet.h>
#include <Inventor/nodes/SoVertexProperty.h>
#include <QApplication>

namespace {
void testTourEditorLifetime()
{
  auto first = std::make_unique<VP1CustomTourEditor>(nullptr);
  VP1Controller::setCustomTourEditor(first.get());

  auto second = std::make_unique<VP1CustomTourEditor>(nullptr);
  VP1Controller::setCustomTourEditor(second.get());
  first.reset();
  assert(VP1Controller::customTourEditor() == second.get());

  second.reset();
  assert(VP1Controller::customTourEditor() == nullptr);
}

void checkTrackLine(IParticleCollHandle_TrackParticle& collection,
                    const xAOD::TrackParticle& track, float expectedX)
{
  IParticleHandle_TrackParticle handle(&collection, &track);
  SoSearchAction search;
  search.setType(SoLineSet::getClassTypeId());
  search.apply(handle.nodes());
  assert(search.getPath());
  auto* line = static_cast<SoLineSet*>(search.getPath()->getTail());
  auto* vertices = static_cast<SoVertexProperty*>(line->vertexProperty.getValue());
  assert(line->numVertices[0] == vertices->vertex.getNum());
  assert(vertices->vertex.getNum() >= 2);
  assert(vertices->vertex[0].length() < 0.001f);
  assert(std::abs(vertices->vertex[vertices->vertex.getNum() - 1][0] - expectedX) < 0.001f);
}

void testAnalysisTracks()
{
  VP1AODSystem system;
  AODSystemController controller(&system);
  AODSysCommonData common(&system, &controller);
  IParticleCollHandle_TrackParticle collection(&common, QStringLiteral("InDetTrackParticles"),
                                               xAOD::Type::TrackParticle, false);
  collection.init();

  // This is the Run 4 ESD case: no Analysis extrapolation engine or stored parameters.
  xAOD::TrackParticle track;
  track.makePrivateStore();
  track.setParametersOrigin(0, 0, 0);
  track.setDefiningParameters(0, 0, 0, std::acos(0.f), 0.001f);
  track.setDefiningParametersCovMatrix(xAOD::ParametersCovMatrix_t::Identity());
  checkTrackLine(collection, track, 100);

  std::vector<std::vector<float>> parameters{{250, 0, 0, 1000, 0, 0}};
  track.setTrackParameters(parameters);
  track.setParameterPosition(0, xAOD::FirstMeasurement);
  checkTrackLine(collection, track, 250);
}
}

int main(int argc, char** argv)
{
  QApplication app(argc, argv);
  // Register SoSelection before VP1 initializes SoCooperativeSelection.
  SoInteraction::init();
  testTourEditorLifetime();
  testAnalysisTracks();
}
