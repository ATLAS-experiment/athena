/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef PIXELATHCLUSTERMONTOOL_H
#define PIXELATHCLUSTERMONTOOL_H

#include "PixelAthMonitoringBase.h"


#include "TrkToolInterfaces/ITrackHoleSearchTool.h"
#include "InDetTrackSelectionTool/IInDetTrackSelectionTool.h"

#include "InDetPrepRawData/PixelClusterContainer.h"
#include "TrkTrack/TrackCollection.h"
#include "InDetRecToolInterfaces/IInDetTestPixelLayerTool.h"


//------------------------------

class PixelID;
class AtlasDetectorID;

namespace InDet {
  class PixelCluster;
  class IInDetTrackSelectionTool;
}
namespace Trk {
  class ITrackHoleSearchTool;
}


class PixelAthClusterMonAlg: public PixelAthMonitoringBase {
public:
  PixelAthClusterMonAlg(const std::string& name, ISvcLocator* pSvcLocator);
  virtual ~PixelAthClusterMonAlg();
  virtual StatusCode initialize() override;
  virtual StatusCode fillHistograms(const EventContext& ctx) const override;
  std::string findComponentString(int bec, int ld) const;
private:

  ToolHandle<Trk::ITrackHoleSearchTool> m_holeSearchTool{this, "HoleSearchTool", "InDet::InDetTrackHoleSearchTool/InDetHoleSearchTool"};
  ToolHandle<InDet::IInDetTrackSelectionTool> m_trackSelTool{this, "TrackSelectionTool", "InDet::InDetTrackSelectionTool/TrackSelectionTool"};

  const AtlasDetectorID* m_atlasid {};

  SG::ReadHandleKey<InDet::PixelClusterContainer> m_clustersKey {
    this, "ClusterName", "PixelClusters", "pixel cluster data key"
  };
  SG::ReadHandleKey<TrackCollection> m_tracksKey {
    this, "TrackName", "CombinedInDetTracks", "track data key"
  };

  /**tool to calculate expected hit information in innermost layers*/
  ToolHandle<InDet::IInDetTestPixelLayerTool> m_testPixelLayerTool{ this,"TestPixelLayerTool","","" };

  BooleanProperty m_doOnline{this, "doOnline", false};
  BooleanProperty m_doLumiBlock{this, "doLumiBlock", false};
  BooleanProperty m_doLowOccupancy{this, "doLowOccupancy", false};
  BooleanProperty m_doHighOccupancy{this, "doHighOccupancy", true};
  BooleanProperty m_doHeavyIonMon{this, "doHeavyIonMon", false};
  BooleanProperty m_doFEPlots{this, "doFEPlots", false};
};
#endif
