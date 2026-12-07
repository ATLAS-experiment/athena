/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////////////
// Package : MdtVsRpcRawDataMonitoring
// Author:   N. Benekos(Illinois) - G. Chiodini(INFN-Lecce)
// Sept. 2007
//
// DESCRIPTION:
// Subject: MDTvsRPC-->Offline Muon Data Quality
///////////////////////////////////////////////////////////////////////////

#ifndef MdtVsRpcRawDataValAlg_H
#define MdtVsRpcRawDataValAlg_H

#include <string.h>

#include <map>
#include <sstream>
#include <vector>

#include "AthenaMonitoring/ManagedMonitorToolBase.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonDQAUtils/MuonDQAHistMap.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonPrepRawData/RpcPrepDataContainer.h"
#include "MuonReadoutGeometry/MuonDetectorManager.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/ReadHandleKey.h"

class TH1;
class TH2;

/////////////////////////////////////////////////////////////////////////////

class MdtVsRpcRawDataValAlg : public ManagedMonitorToolBase {
   public:
    using ManagedMonitorToolBase::ManagedMonitorToolBase;

    virtual ~MdtVsRpcRawDataValAlg() = default;
    StatusCode initialize();
    virtual StatusCode bookHistogramsRecurrent();
    virtual StatusCode fillHistograms(const EventContext& ctx);

   private:
    // Private function to add the clusters to the ntuple
    StatusCode addClusters(std::string clusterContainerName);

    // m_chambersIdmdt;
    int m_mdt_eventstotal = 0;

    Gaudi::Property<int> m_sector{this, "Sector", 0};
    Gaudi::Property<int> m_side{this, "Side", 0};
    std::vector<std::string> m_layer_name_list;
    std::vector<std::string> m_layerSector_name_list;
    int m_rpc_eventstotal = 0;

    // MuonDetectorManager from the conditions store
    SG::ReadCondHandleKey<MuonGM::MuonDetectorManager> m_DetectorManagerKey{
        this, "DetectorManagerKey", "MuonDetectorManager",
        "Key of input MuonDetectorManager condition data"};

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{
        this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

    void bookMDTvsRPCHistograms(const std::string& m_hardware_name,
                                const std::string& m_layer_name, int binz,
                                int binminz, int binmaxz, int binx, int binminx,
                                int binmaxx);
    void bookMDTvsRPCsectorHistograms(const std::string& m_sector_name,
                                      const std::string& m_layer_name,
                                      float stripzmin, float stripzmax,
                                      float wirezmin, float wirezmax);

    MuonDQAHistMap m_stationHists;

    Gaudi::Property<bool> m_doClusters{this, "Clusters", false};
    Gaudi::Property<std::string> m_clusterContainerName{this, "ClusterContainer", "rpcClusters"};
    bool m_checkCabling = false;
    Gaudi::Property<bool> m_mdtvsrpcchamberhist{this, "MdtvsRpcChamberHist", false};
    Gaudi::Property<bool> m_mdtvsrpcsectorhist{this, "MdtvsRpcSectorHist", false};

    Gaudi::Property<int> m_mdtvsrpcreducerpcnbins{this, "MdtvsRpcReduceRpcNbins", 8};
    Gaudi::Property<int> m_mdtvsrpcreducemdtnbins{this, "MdtvsRpcReduceMdtNbins", 8};
    Gaudi::Property<int> m_mdtvsrpcreducemdttdcnbins{this, "MdtvsRpcReduceMdtTDCNbins", 10};

    Gaudi::Property<bool> m_doMdtvsRpcESD{this, "DoMdtvsRpcEsd", true};

    Gaudi::Property<std::string> m_chamberName{this, "ChamberName", "XXX"};
    Gaudi::Property<std::string> m_StationSize{this, "StationSize", "XXX"};
    SG::ReadHandleKey<Muon::RpcPrepDataContainer> m_key_rpc{
        this, "RpcPrepDataContainer", "RPC_Measurements", "RPC PRDs"};
    SG::ReadHandleKey<Muon::MdtPrepDataContainer> m_key_mdt{
        this, "MdtPrepDataContainer", "MDT_DriftCircles", "MDT PRDs"};
    Gaudi::Property<int> m_StationEta{this, "StationEta", -100};
    Gaudi::Property<int> m_StationPhi{this, "StationPhi", -100};
    Gaudi::Property<int> m_lastEvent{this, "LastEvent", 0};
    Gaudi::Property<int> m_cosmicStation{this, "CosmicStation", 0};

    /// BME have special treatment in the code
    ///
    int m_BMEid{-1};
    int m_BISid{-1};
    int m_BMLid{-1};
    int m_BOLid{-1};
    int m_BMFid{-1};

    TH1* m_MdtRpcZdiff = nullptr;
    TH2* m_MdtNHitsvsRpcNHits = nullptr;
};

#endif
