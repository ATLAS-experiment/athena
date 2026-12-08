/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCALIBSTREAMCNVSVCBASE_MUONCALIBSTREAMADDRESSPROVIDERSVC_H
#define MUONCALIBSTREAMCNVSVCBASE_MUONCALIBSTREAMADDRESSPROVIDERSVC_H



#include "AthenaBaseComps/AthService.h"
#include "AthenaKernel/IAddressProvider.h"
#include "GaudiKernel/ClassID.h"
#include "MuonCalibStreamCnvSvc/IMuonCalibStreamDataProviderSvc.h"
#include <map>
#include <set>
#include <vector>
#include <string>

class MuonCalibStreamAddressProviderSvc : public extends<AthService, IAddressProvider> {

public:
    using base_class::base_class;
    virtual ~MuonCalibStreamAddressProviderSvc();

    // Service initialize
    virtual StatusCode initialize();

    // IAddressProvider interface.
    // preload the address
    virtual StatusCode preLoadAddresses(StoreID::type id, tadList &tlist);

    /// update an existing transient Address
    virtual StatusCode updateAddress(StoreID::type tp, SG::TransientAddress *tad, const EventContext &);

private:
    // type and name of the objects to create the address for.
    Gaudi::Property<std::vector<std::string>> m_typeNames{this, "TypeNames",
        {"Muon::MdtPrepDataContainer/MDT_DriftCircles", "RpcPadContainer/RPCPAD", "TgcRdoContainer/TGCRDO", "xAOD::EventInfo"}};
    ServiceHandle<IMuonCalibStreamDataProviderSvc> m_dataSvc{"MuonCalibStreamDataProviderSvc", name()};
    std::map<CLID, std::set<std::string> > m_clidKey;
};
#endif
