/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TESTTOOL_H
#define TESTTOOL_H

#include "MuonPrdSelector/IMuonIdCutTool.h"
#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"

#include "MuonCalibTools/IdToFixedIdTool.h"
#include "MuonCalibIdentifier/MuonFixedId.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"

#include <string>
#include <vector>
#include <set>

class MuonStationIntersectSvc;

  /** 
      Implementation of an IMuonIdCutTool. 

      For more details look at the mainpage of this package.
  */
class MuonIdCutTool :  virtual public IMuonIdCutTool, public AthAlgTool   {
  

  public:
    /** default AlgTool constructor */
    MuonIdCutTool(const std::string&, const std::string&, const IInterface*);
    
    /** destructor */
    virtual ~MuonIdCutTool()=default;
    
    /** initialize method, method taken from bass-class AlgTool */
    StatusCode initialize();
    
    virtual bool isCut(Identifier ID) const;
    virtual bool isCut(MuonCalib::MuonFixedId id) const;
    
    Gaudi::Property<bool> m_cutStationRegion{this, "CutStationRegion", false}; //0 inner, 1 extra(BEE), 2 middle, 3 outer
    Gaudi::Property<bool> m_cutStationName{this, "CutStationName", true}; //integer which maps to BIL etc.
    Gaudi::Property<bool> m_cutSubstation{this, "CutSubstation", false}; //do you want to cut on gas-gap or multilayer
    Gaudi::Property<bool> m_cutEE{this, "CutEE", false}; //cut all EES, leave some EEL
    Gaudi::Property<bool> m_cutEta{this, "CutEta", false};
    Gaudi::Property<bool> m_cutPhi{this, "CutPhi", false};

    Gaudi::Property<std::vector<std::string>> m_EELList{this, "EELList", {}}; //list of EEL chambers to keep
    Gaudi::Property<std::vector<int>> m_mdtRegionList{this, "CutMdtRegionList", {}};
    Gaudi::Property<std::vector<int>> m_cscRegionList{this, "CutCscRegionList", {}};
    Gaudi::Property<std::vector<int>> m_rpcRegionList{this, "CutRpcRegionList", {}};
    Gaudi::Property<std::vector<int>> m_tgcRegionList{this, "CutTgcRegionList", {}};

    Gaudi::Property<std::vector<int>> m_mdtStationNameList{this, "CutMdtStationNameList", {}}; //cut these station names
    Gaudi::Property<std::vector<int>> m_cscStationNameList{this, "CutCscStationNameList", {}};
    Gaudi::Property<std::vector<int>> m_rpcStationNameList{this, "CutRpcStationNameList", {}};
    Gaudi::Property<std::vector<int>> m_tgcStationNameList{this, "CutTgcStationNameList", {}};

    Gaudi::Property<std::vector<int>> m_mdtMultilayerList{this, "CutMdtMultilayerList", {}}; //entries in these lists are matched
    Gaudi::Property<std::vector<int>> m_rpcDoubletRList{this, "CutRpcDoubletRList", {}}; //to entries in the stationName list.
    Gaudi::Property<std::vector<int>> m_rpcGasGapList{this, "CutRpcGasGapList", {}}; //the size of each list should be the same
    Gaudi::Property<std::vector<int>> m_tgcGasGapList{this, "CutTgcGasGapList", {}};

    // the following properties are the eta/phi sectors to keep
    Gaudi::Property<std::vector<int>> m_mdtBarEtaList{this, "MdtBarrelEtaList", {}}; // -8 to 8, 0 would refer to eta = 0
    Gaudi::Property<std::vector<int>> m_mdtEndEtaList{this, "MdtEndcapEtaList", {}}; // -6 to 6, abs value increases with |R|
    Gaudi::Property<std::vector<int>> m_mdtSectorList{this, "MdtSectorList", {}}; // 1 to 8 for the whole detector, 1 points in +x
    Gaudi::Property<std::vector<int>> m_rpcEtaList{this, "RpcEtaList", {}}; // -8 to 8, 0 would refer to eta = 0
    Gaudi::Property<std::vector<int>> m_rpcSectorList{this, "RpcSectorList", {}}; // 1 to 8 for the whole detector, 1 points in +x
    Gaudi::Property<std::vector<int>> m_cscEtaList{this, "CscEtaList", {}}; // 1 is the only value
    Gaudi::Property<std::vector<int>> m_cscSectorList{this, "CscSectorList", {}}; // 1 to 8 for the whole detector, 1 points in +x

    // tgcs go by a different eta/phi numbering scheme and so must be cut separately
    Gaudi::Property<std::vector<int>> m_tgcEtaList{this, "TgcEtaList", {}}; // -5 to 5, [roughly] matches the endcap mdt naming scheme
    Gaudi::Property<std::vector<int>> m_tgcEndPhiList{this, "TgcEndcapPhiList", {}}; // 1 to 48 endcap
    Gaudi::Property<std::vector<int>> m_tgcForPhiList{this, "TgcForwardPhiList", {}}; // 1 to 24 forward

  private:
 
    static int FindSector(unsigned int staName, unsigned int staPhi) ;

    ToolHandle<MuonCalib::IIdToFixedIdTool> m_idToFixedIdTool{this,"IdToFixedIdTool","MuonCalib::IdToFixedIdTool","tool to assist with Identifiers"};

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc {this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

    std::vector<int> m_EELeta;
    std::vector<int> m_EELsector;


  };





#endif
