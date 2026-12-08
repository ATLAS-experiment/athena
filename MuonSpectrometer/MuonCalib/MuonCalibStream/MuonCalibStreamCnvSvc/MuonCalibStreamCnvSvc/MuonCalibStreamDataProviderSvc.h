/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCALIBSTREAMCNVSVCBASE_MUONCALIBSTREAMDATAPROVIDERSVC_H
#define MUONCALIBSTREAMCNVSVCBASE_MUONCALIBSTREAMDATAPROVIDERSVC_H

#include <map>
#include <vector>

#include "AthenaBaseComps/AthService.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/StatusCode.h"
#include "MuCalDecode/CalibEvent.h"
#include "MuonCalibStreamCnvSvc/IMuonCalibStreamDataProviderSvc.h"
#include "MuonCalibStreamCnvSvc/MuonCalibRunLumiBlockCoolSvc.h"

class MuonCalibStreamDataProviderSvc : public extends<AthService, IMuonCalibStreamDataProviderSvc> {

public:
    using base_class::base_class;
    virtual ~MuonCalibStreamDataProviderSvc();
    virtual StatusCode initialize();
    virtual void setNextEvent(const LVL2_MUON_CALIBRATION::CalibEvent *re);
    virtual const LVL2_MUON_CALIBRATION::CalibEvent *getEvent();

    int fakeEventN();
    int fakeRunN();
    int fakeLumiBlock();
    float LVL2_pt();
    int timeStamp();

private:
    ServiceHandle<MuonCalibRunLumiBlockCoolSvc> m_lumiBlockCoolSvc{this, "LumiBlockCoolSvc", "MuonCalibRunLumiBlockCoolSvc"};
    Gaudi::Property<bool> m_run_number_from_cool{this, "RunNumberFromCool", false};
    Gaudi::Property<bool> m_lumi_block_number_from_cool{this, "LumiBlockNumberFromCool", false};
    Gaudi::Property<int> m_runNumber{this, "RunNumber", -1, "run number to be used for DB access"};
    Gaudi::Property<int> m_firstEventNumber{this, "FirstEventNumber", 0, "reset fake event number to this value"};
    const LVL2_MUON_CALIBRATION::CalibEvent *m_event{nullptr};
    int m_evtN{0};
    int m_runN{0};
    int m_fake_evtN{0};
    int m_fake_runN{-1};
    int m_fake_lumiB{200};
    float m_pt{0};
    int m_timeStamp{0};
};
#endif
