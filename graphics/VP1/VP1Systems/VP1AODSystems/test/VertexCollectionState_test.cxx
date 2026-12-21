/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#undef NDEBUG
#include <cassert>
#include <cmath>

#include "../src/AODSysCommonData.h"
#include "../src/VertexCollHandle.h"
#include "../src/VertexCollectionSettingsButton.h"
#include "VP1AODSystems/AODSystemController.h"
#include "VP1Base/VP1CollectionWidget.h"
#include "VP1Base/VP1Serialise.h"

#include <Inventor/SoInteraction.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoMaterial.h>
#include <QApplication>
#include <QSlider>
#include <QTreeWidget>

namespace {
class VertexCollection : public VertexCollHandle
{
public:
  explicit VertexCollection(AODSysCommonData* common)
    : VertexCollHandle(common, QStringLiteral("PrimaryVertices"), xAOD::Type::Vertex)
  {
    init();
  }

  int sizeAtLoad = 0;
  SbColor colourAtLoad;

protected:
  bool load() override
  {
    sizeAtLoad = collSettingsButton().vertexSize();
    colourAtLoad = material()->diffuseColor[0];
    return true;
  }
};

void checkColour(const SbColor& actual, const SbColor& expected)
{
  // VP1's material serializer quantizes colours to 8-bit channels.
  for (int channel = 0; channel < 3; ++channel)
    assert(std::abs(actual[channel] - expected[channel]) <= 1.f / 255.f);
}

QSlider* vertexSizeSlider()
{
  for (auto* window : QApplication::topLevelWidgets()) {
    if (window->windowTitle() == QStringLiteral("PrimaryVertices"))
      return window->findChild<QSlider*>(QStringLiteral("horizontalSlider_vertexSize"));
  }
  return nullptr;
}
}

int main(int argc, char** argv)
{
  QApplication app(argc, argv);
  // Register SoSelection before VP1 initializes SoCooperativeSelection.
  SoInteraction::init();

  VP1AODSystem system;
  AODSystemController controller(&system);
  AODSysCommonData common(&system, &controller);
  VP1CollectionWidget widget;

  auto* first = new VertexCollection(&common);
  widget.setCollections(QList<VP1Collection*>{first});
  first->setVisible(true);
  const int defaultSize = first->collSettingsButton().vertexSize();
  auto* slider = vertexSizeSlider();
  assert(slider);
  const int chosenSize = defaultSize == slider->maximum() ? slider->minimum() : slider->maximum();
  slider->setValue(chosenSize);
  const SbColor chosenColour(0.15f, 0.75f, 0.35f);
  first->material()->diffuseColor.setValue(chosenColour);

  // The collection widget saves the old event's state and restores it on the new handle.
  widget.clear();
  controller.objBrowser()->clear();
  auto* next = new VertexCollection(&common);
  assert(next->collSettingsButton().vertexSize() == defaultSize);
  widget.setCollections(QList<VP1Collection*>{next});
  assert(next->visible());
  assert(next->collSettingsButton().vertexSize() == chosenSize);
  assert(next->sizeAtLoad == chosenSize);
  checkColour(next->material()->diffuseColor[0], chosenColour);
  checkColour(next->colourAtLoad, chosenColour);
  assert(next->collSettingsButton().vertexLightModel()->model.getValue() == SoLightModel::PHONG);

  // Old .vp1 collection records still restore visibility.
  for (int version : {0, 1}) {
    VP1Serialise legacy(version);
    legacy.disableUnsavedChecks();
    legacy.save(false);
    legacy.save(QByteArray());
    next->setState(legacy.result());
    assert(!next->visible());
    assert(next->collSettingsButton().vertexSize() == chosenSize);
    checkColour(next->material()->diffuseColor[0], chosenColour);
    next->setVisible(true);
  }

  widget.clear();
  controller.objBrowser()->clear();
}
