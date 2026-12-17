/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#undef NDEBUG
#include <cassert>

#include "VP1GeometrySystems/PhiSectorManager.h"
#include "VP1Base/PhiSectionWidget.h"
#include "VP1Base/VP1Deserialise.h"
#include "VP1Base/VP1Serialise.h"
#include "VP1HEPVis/nodes/SoGenericBox.h"
#include "VP1HEPVis/nodes/SoPolyhedron.h"
#include "VP1HEPVis/SbPolyhedron.h"

#include <Inventor/SoDB.h>
#include <Inventor/SbLinear.h>
#include <Inventor/actions/SoRayPickAction.h>
#include <Inventor/nodes/SoMatrixTransform.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSwitch.h>
#include <QApplication>

namespace {
bool picks(SoNode* root, float x, float y)
{
  SoRayPickAction action(SbViewportRegion(100, 100));
  action.setRay(SbVec3f(x, y, 20), SbVec3f(0, 0, -1));
  action.apply(root);
  return action.getPickedPoint() != nullptr;
}

void testPhiClipping(SoNode* shape, VP1GeoFlags::SubSystemFlag subsystem, const QString& name)
{
  auto* root = new SoSeparator;
  root->ref();

  {
    PhiSectionWidget widget(nullptr);
    PhiSectorManager manager(&widget, nullptr);
    widget.setNumberOfSectors(4, true);
    manager.registerSubSystemSeparator(subsystem, root);

    auto* volume = new SoSeparator;
    root->addChild(volume);
    auto* placement = new SoMatrixTransform;
    SbMatrix transform;
    transform.setRotate(SbRotation(SbVec3f(0, 0, 1), 0.4f));
    SbMatrix translation;
    translation.setTranslate(SbVec3f(0.1f, -0.1f, 0));
    transform.multRight(translation);
    placement->matrix.setValue(transform);
    volume->addChild(placement);

    auto* sw = new SoSwitch;
    sw->addChild(shape);
    auto* slices = new SoSeparator;
    sw->addChild(slices);
    volume->addChild(sw);

    assert(manager.getVolumeType(transform, shape, name) == -2);
    SbMatrix offAxis;
    offAxis.setTranslate(SbVec3f(20, 0, 0));
    assert(manager.getVolumeType(offAxis, shape, name) >= 0);
    manager.registerVolumeAroundZAxis(subsystem, sw, transform);
    manager.updateRepresentationsOfVolsAroundZAxis();

    assert(sw->whichChild.getValue() == 0);
    assert(picks(root, 1, 1) && picks(root, -1, -1));

    // One quadrant, using global coordinates despite the local transform.
    for (int sector : {1, 2, 3})
      widget.setSectorStatus(sector, false);
    assert(sw->whichChild.getValue() == 1);
    assert(slices->getNumChildren() == 1);
    assert(picks(root, 1, 1));
    assert(!picks(root, -1, 1) && !picks(root, 1, -1));
    assert(!picks(root, -0.05f, 1) && picks(root, 0.05f, 1));

    VP1Serialise serialise(0);
    serialise.save(&widget);
    serialise.disableUnsavedChecks();
    const auto savedState = serialise.result();

    // Across 0/2pi, then a contiguous selection wider than pi.
    widget.setSectorStatus(3, true);
    assert(picks(root, 1, 1) && picks(root, 1, -1));
    assert(!picks(root, -1, 1) && !picks(root, -1, -1));
    widget.setSectorStatus(1, true);
    assert(slices->getNumChildren() == 2);
    assert(picks(root, -1, 1) && picks(root, 1, -1));
    assert(!picks(root, -1, -1));

    for (int sector : {0, 1, 3})
      widget.setSectorStatus(sector, false);
    assert(sw->whichChild.getValue() == SO_SWITCH_NONE);
    assert(!picks(root, 1, 1));

    for (int sector : {0, 1, 2, 3})
      widget.setSectorStatus(sector, true);
    assert(sw->whichChild.getValue() == 0);
    assert(picks(root, 1, 1) && picks(root, -1, -1));

    // Reproduce the signal-blocked widget restore used by .vp1 geometry settings.
    VP1Deserialise deserialise(savedState);
    deserialise.restore(&widget);
    deserialise.disableUnrestoredChecks();
    manager.enabledPhiSectorsChanged();
    assert(sw->whichChild.getValue() == 1);
    assert(picks(root, 1, 1));
    assert(!picks(root, -1, 1) && !picks(root, 1, -1));
  }

  root->unref();
}
}

int main(int argc, char** argv)
{
  QApplication app(argc, argv);
  SoDB::init();
  SoGenericBox::initClass();
  SoPolyhedron::initClass();

  auto* box = new SoGenericBox;
  box->setParametersForBox(5, 4, 2);
  testPhiClipping(box, VP1GeoFlags::ITkPixel, QStringLiteral("TestBox"));
  testPhiClipping(new SoPolyhedron(SbPolyhedronTube(0.25, 5, 2)),
                  VP1GeoFlags::ITkStrip, QStringLiteral("TestPolyhedron"));
}
