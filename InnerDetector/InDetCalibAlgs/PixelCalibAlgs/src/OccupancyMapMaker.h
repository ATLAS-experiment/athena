/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef PIXELCONDITIONSALGS_OCCUPANCYMAPMAKER_H
#define PIXELCONDITIONSALGS_OCCUPANCYMAPMAKER_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"

#include "InDetConditionsSummaryService/IInDetConditionsTool.h"

#include <string>
#include <sstream>
#include <vector>
#include <fstream>
#include <utility> // pair
#include <limits>

class ITHistSvc;
class PixelID;
class TH2D;
class TH2C;
class TH1D;

class OccupancyMapMaker: public AthAlgorithm{
  public:
    using AthAlgorithm::AthAlgorithm;

    StatusCode initialize();
    StatusCode execute(const EventContext& ctx);
    StatusCode finalize();

  private:
    std::string getDCSIDFromPosition(int bec, int layer, int modPhi, int modEta);

    std::vector<std::string> &splitter(const std::string &str, char delim, std::vector<std::string> &elems);

    std::vector<std::string> splitter(const std::string &str, char delim); 
    StatusCode registerHistograms();

    const std::string histoSuffix(const int bec, const int layer);

  private:
    ServiceHandle <ITHistSvc> m_tHistSvc{this, "THistSvc", "THistSvc", "THistSvc"};

    ToolHandle<IInDetConditionsTool> m_pixelConditionsTool
    {this, "PixelConditionsSummaryTool", "PixelConditionsSummaryTool", "Tool to retrieve Pixel Conditions summary"};

    const PixelID *m_pixelID{nullptr};

    // vector of modulename and vector(barrel/endcap, layer, phi, eta)
    std::vector< std::pair< std::string, std::vector<int> > > m_pixelMapping;

    StringProperty m_pixelRDOKey{this, "PixelRDOKey", "PixelRDOs", "StoreGate key of pixel RDOs"};
    std::vector<int> m_moduleHashList;

    double m_nEvents{0.};
    //  double m_occupancyCut;

    TH1D* m_nEventsHist{nullptr};
    TH1D* m_nEventsLBHist{nullptr};
    std::vector<TH2D*> m_hitMaps;
    std::vector<TH2C*> m_noiseMaps;
    std::vector<TH1D*> m_LBdependence;
    std::vector<TH1D*> m_BCIDdependence;
    std::vector<TH1D*> m_TOTdistributions;

    TH1D *m_disabledModules{nullptr};
    TH2D *m_overlayedPixelNoiseMap{nullptr};
    TH2D *m_overlayedIBLDCNoiseMap{nullptr}; // Planar Double Chip
    TH2D *m_overlayedIBLSCNoiseMap{nullptr}; // 3D Single Chip
    //TH2D* m_overlayedDBMNoiseMap; // DBM

    // cuts ....
    DoubleProperty m_disk1ACut{this, "Disk1ACut", 1.e-3, "Occupancy cut for Disk1A pixels"}; // disk-1, A-side
    DoubleProperty m_disk2ACut{this, "Disk2ACut", 1.e-3, "Occupancy cut for Disk2A pixels"}; // disk-2, A-side
    DoubleProperty m_disk3ACut{this, "Disk3ACut", 1.e-3, "Occupancy cut for Disk3A pixels"}; // disk-3, A-side
    DoubleProperty m_disk1CCut{this, "Disk1CCut", 1.e-3, "Occupancy cut for Disk1C pixels"}; // disk-1, C-side
    DoubleProperty m_disk2CCut{this, "Disk2CCut", 1.e-3, "Occupancy cut for Disk2C pixels"}; // disk-2, C-side
    DoubleProperty m_disk3CCut{this, "Disk3CCut", 1.e-3, "Occupancy cut for Disk3C pixels"}; // disk-3, C-side
    double m_iblCut{1.e-3};    // IBL
    DoubleProperty m_bLayerCut{this, "BLayerCut", 1.e-3, "Occupancy cut for BLayer pixels"}; // B-Layer
    DoubleProperty m_layer1Cut{this, "Layer1Cut", 1.e-3, "Occupancy cut for Layer1 pixels"}; // Layer 1
    DoubleProperty m_layer2Cut{this, "Layer2Cut", 1.e-3, "Occupancy cut for Layer2 pixels"}; // Layer 2
    DoubleProperty m_dbmCut{this, "IBLCut", 1.e-3, "Occupancy cut for DBM pixels"};    // DBM

    IntegerProperty m_hist_lbMax{this, "nLBmax", 3001, "Maximum number of LB (for histograms binning)"};   // max number of LB 

    DoubleProperty m_longPixelMultiplier{this, "LongPixelMultiplier", 1.5, "Multiplier for long pixels"};
    DoubleProperty m_gangedPixelMultiplier{this, "GangedPixelMultiplier", 2., "Multiplier for ganged pixels"};

    //  int m_maxLVL1A;

    BooleanProperty m_occupancyPerBC{this, "OccupancyPerBC", true, "Calculate occupancy per BC or per event"};

    UnsignedIntegerProperty m_nBCReadout{this, "NBCReadout", 2, "Number of bunch crossings read out"};

    UnsignedIntegerProperty m_evt_lbMin{this, "LBMin", 0, "First lumi block to consider"}; // lower limit for LB to be taken into account
    UnsignedIntegerProperty m_evt_lbMax{this, "LBMax", std::numeric_limits<unsigned int>::max(), "Last lumi block to consider"}; // upper limit for LB to be taken into account

    BooleanProperty m_calculateNoiseMaps{this, "CalculateNoiseMaps", false, "If false only build hit maps"};

    StringProperty m_mapFile{this, "InputPixelMap", "PixelMapping_Run2.dat"};
};

#endif  // PIXELCONDITIONSALGS_OCCUPANCYMAPMAKERH_
