/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUONPRDSELECTORALG_H
#define MUONPRDSELECTORALG_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"

#include "MuonPrepRawData/MdtPrepDataContainer.h"
#include "MuonPrepRawData/RpcPrepDataContainer.h"
#include "MuonPrepRawData/TgcPrepDataContainer.h"
#include "MuonPrepRawData/CscPrepDataContainer.h"
#include "MuonPrepRawData/CscStripPrepDataContainer.h"
#include "MuonPrdSelector/IMuonIdCutTool.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"

#include <utility>
#include <vector>
#include <string>

/*
   class MuonPrdSelectorAlg
   class to cut out hits from Muon PRDCollections
   cuts, based on Identifier, are defined by MuonIdCutTool
   base functionality of class authored by Zdenko.van.Kesteren@cern.ch

   author: Andrew Meade ameade@physics.umass.edu

 */

class MuonPrdSelectorAlg : public AthAlgorithm  {
 public:
  using AthAlgorithm::AthAlgorithm;

  // Basic algorithm methods:
  virtual StatusCode initialize();   //!< Algorithm initialization: retrieves StoreGate/DetectorStore/MuonIdHelpers/MuonPrepDataContainers
  virtual StatusCode execute(const EventContext& ctx);      //!< Retrieves and records containers, performs selection

 private:
  void print();                      //!< method for DEBUG purposes: prints the content of input and output MuonPrepDataContainer
  
  StatusCode retrieveContainers() ;  //!< retrieves input MuonPrepDataContainers from StoreGate
  StatusCode recordContainers() ;    //!< records output MuonPrepDataContainers to StoreGate
  StatusCode performSelection() ;    //!< checks if each hit in each collection passes a set of cuts
                                     //!< these hits are written to new collections
  
  StatusCode selectMDTs() ; //!< selects the hits from MDTcollections
  StatusCode selectRPCs() ; //!< selects the hits from RPCcollections
  StatusCode selectTGCs() ; //!< selects the hits from TGCcollections
  StatusCode selectCSCs() ; //!< selects the hits from CSCcollections

  ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc {this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

  ToolHandle<IMuonIdCutTool> m_muonIdCutTool{this,"MuonIdCutTool","MuonIdCutTool/MuonIdCutTool","defines the cuts"};

  Gaudi::Property<std::string> m_inputContainer_mdt{this, "MDT_PRDinputContainer", "MDT_DriftCircles_unfiltered"}; //container names
  Gaudi::Property<std::string> m_inputContainer_rpc{this, "RPC_PRDinputContainer", "RPC_Measurements_unfiltered"};
  Gaudi::Property<std::string> m_inputContainer_tgc{this, "TGC_PRDinputContainer", "TGC_Measurements_unfiltered"};
  Gaudi::Property<std::string> m_inputContainer_csc{this, "CSC_PRDinputContainer", "CSC_Measurements_unfiltered"};
  
  Gaudi::Property<std::string> m_outputContainer_mdt{this, "MDT_PRDoutputContainer", "MDT_DriftCircles"};
  Gaudi::Property<std::string> m_outputContainer_rpc{this, "RPC_PRDoutputContainer", "RPC_Measurements"};
  Gaudi::Property<std::string> m_outputContainer_tgc{this, "TGC_PRDoutputContainer", "TGC_Measurements"};
  Gaudi::Property<std::string> m_outputContainer_csc{this, "CSC_PRDoutputContainer", "CSC_Measurements"};
  
  const Muon::MdtPrepDataContainer* m_mdtPRDs_in{nullptr};
  const Muon::RpcPrepDataContainer* m_rpcPRDs_in{nullptr};
  const Muon::TgcPrepDataContainer* m_tgcPRDs_in{nullptr};
  const Muon::CscStripPrepDataContainer* m_cscPRDs_in{nullptr};

  Muon::MdtPrepDataContainer* m_mdtPRDs_out{nullptr};
  Muon::RpcPrepDataContainer* m_rpcPRDs_out{nullptr};
  Muon::TgcPrepDataContainer* m_tgcPRDs_out{nullptr};
  Muon::CscStripPrepDataContainer* m_cscPRDs_out{nullptr};
};


#endif //MUONPRDSELECTORALG_H
