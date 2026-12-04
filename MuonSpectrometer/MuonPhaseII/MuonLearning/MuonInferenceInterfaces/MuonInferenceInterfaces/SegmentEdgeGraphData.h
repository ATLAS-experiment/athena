/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONINFERENCEINTERFACES_SEGMENTEDGEGRAPHDATA_H
#define MUONINFERENCEINTERFACES_SEGMENTEDGEGRAPHDATA_H

#include "AthenaKernel/CLASS_DEF.h"
#include "MuonInferenceInterfaces/SegmentEdgeData.h"

#include <string>
#include <vector>

namespace MuonML {

  /**
   * @brief The segment graph of the edge classifier together with its ONNX scores, recorded
   *        by SegmentEdgeInferenceAlg (GraphOutputKey) so that later consumers, e.g. the track
   *        regressor in MlMsTrackSeeder or a track-candidate dumper, reuse the same node and
   *        edge features instead of rebuilding them.
   *
   * The segment pointers of `graph` point into the alg's input segment container.
   */
  struct SegmentEdgeGraphData {
    SegmentEdgeGraph graph{};
    /// Symmetrised edge probability of every directed edge of `graph` (same order as
    /// graph.edgeIndex): the max over both directions, as used by the component building.
    std::vector<float> edgeProbability{};
    /// Order of the node features in graph.nodeFeatures (edge classifier model metadata).
    std::vector<std::string> nodeFeatureNames{};
    /// Names of the edge features the edge classifier model consumed (model metadata): the layout
    /// of graph.modelEdgeFeatures, or of graph.edgeFeatures if the model uses the v1 set.
    std::vector<std::string> edgeFeatureNames{};
  };

}  // namespace MuonML

CLASS_DEF(MuonML::SegmentEdgeGraphData, 52040190, 1)

#endif
