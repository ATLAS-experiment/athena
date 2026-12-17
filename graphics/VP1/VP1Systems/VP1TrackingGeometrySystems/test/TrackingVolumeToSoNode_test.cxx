// Copyright (C) 2026 CERN for the benefit of the ATLAS collaboration
#include "GeoPrimitives/GeoPrimitives.h"
#include "VP1TrackingGeometrySystems/TrackingVolumeToSoNode.h"
#include "TrkGeometry/TrackingVolume.h"
#include "TrkVolumes/PrismVolumeBounds.h"
#include "TrkVolumes/DoubleTrapezoidVolumeBounds.h"
#include "TrkVolumes/CuboidVolumeBounds.h"
#include "TrkVolumes/SubtractedVolumeBounds.h"
#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoNode.h>
#include <memory>
#include <vector>

int main()
{
  SoDB::init();
  TrackingVolumeToSoNode converter;
  const std::vector<std::pair<double, double>> vertices{{0., 0.}, {20., 0.}, {0., 20.}};
  for (bool prism : {false, true}) {
    std::shared_ptr<Trk::VolumeBounds> bounds;
    if (prism) bounds = std::make_shared<Trk::PrismVolumeBounds>(vertices, 10.);
    else bounds = std::make_shared<Trk::DoubleTrapezoidVolumeBounds>(5., 10., 7., 8., 6., 10.);
    auto outer = std::make_unique<Trk::Volume>(nullptr, bounds);
    auto inner = std::make_unique<Trk::Volume>(nullptr,
      std::make_shared<Trk::CuboidVolumeBounds>(1., 1., 20.));
    auto subtraction = std::make_shared<Trk::SubtractedVolumeBounds>(std::move(outer), std::move(inner));
    Trk::TrackingVolume volume(nullptr, subtraction);
    SoNode* node = converter.translateTrackingVolume(volume);
    if (!node) return 1;
    node->ref();
    node->unref();
  }
  return 0;
}
