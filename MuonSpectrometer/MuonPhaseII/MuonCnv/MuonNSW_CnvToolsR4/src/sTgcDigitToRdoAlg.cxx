/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "sTgcDigitToRdoAlg.h"

#include "RdoContainerHelpers.h"

#include <optional>

#include "MuonRDO/STGC_RawData.h"
#include "StoreGate/ReadCondHandle.h"
#include "StoreGate/WriteHandle.h"
#include "xAODMuonRawData/MuonRawDataHelpers.h"
#include "xAODMuonRawData/sTgcRDOAuxContainer.h"

namespace MuonR4 {
    StatusCode sTgcDigitToRdoAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_digitKey.initialize());
        ATH_CHECK(m_rdoKey.initialize());
        ATH_CHECK(m_calibTool.retrieve());
        ATH_CHECK(m_cablingKey.initialize(!m_cablingKey.empty()));
        return StatusCode::SUCCESS;
    }

    StatusCode sTgcDigitToRdoAlg::execute(const EventContext& ctx) const {
        const sTgcDigitContainer* digits{nullptr};
        ATH_CHECK(SG::get(digits, m_digitKey, ctx));

        SG::WriteHandle<xAOD::sTgcRDOContainer> rdoHandle{m_rdoKey, ctx};

        const Nsw_CablingMap* cablingMap{nullptr};
        if (!m_cablingKey.empty()) {
            SG::ReadCondHandle<Nsw_CablingMap> readCondHandle{m_cablingKey, ctx};
            if (!readCondHandle.isValid()) {
                ATH_MSG_ERROR("Cannot find the NSW cabling map!");
                return StatusCode::FAILURE;
            }
            cablingMap = readCondHandle.cptr();
        }

        const sTgcIdHelper& idHelper = m_idHelperSvc->stgcIdHelper();
        constexpr double lowerTimeBound = Muon::STGC_RawData::s_lowerTimeBound;
        constexpr int BCWindow = Muon::STGC_RawData::s_BCWindow;
        constexpr double bcLength = 25.;  // ns
        std::size_t nDigits{0};
        for (const sTgcDigitCollection* digitColl : *digits) {
            nDigits += digitColl->size();
        }
        auto [rdos, aux] = makeRdoContainer<xAOD::sTgcRDO, xAOD::sTgcRDOAuxContainer>(ctx, nDigits);
        auto rdoIt = rdos->begin();
        for (const sTgcDigitCollection* digitColl : *digits) {
            for (const sTgcDigit* digit : *digitColl) {
                // Set proper data time window in simulated sTGC RDOs
                // BC0 has t = [-12.5, +12.5] and data will use BC = [-3,+4], totaling digits within t = [-87.5, 112.5]
                const float digitTime = digit->time();
                if (digitTime < lowerTimeBound || digitTime >= lowerTimeBound + BCWindow * bcLength) continue;
                Identifier id = digit->identify();
                if (cablingMap) {
                    std::optional<Identifier> correctedChannelId = cablingMap->correctChannel(id, msgStream());
                    if (!correctedChannelId) {
                        ATH_MSG_DEBUG("Channel was shifted outside its connector "
                                      "and is therefore not decoded into an RDO");
                        continue;
                    }
                    id = *correctedChannelId;
                }
                int tdo{0}, pdo{0}, relBcid{0};
                m_calibTool->timeToTdo(ctx, digitTime, id, tdo, relBcid);
                m_calibTool->chargeToPdo(ctx, digit->charge(), id, pdo);

                xAOD::sTgcRDO* rdo = *rdoIt++;
                rdo->setIdentifierHash(m_idHelperSvc->detElementHash(id));
                rdo->setGasGap(idHelper.gasGap(id));
                rdo->setChannelType(static_cast<xAOD::sTgcRDO::ChannelType>(idHelper.channelType(id)));
                rdo->setChannel(idHelper.channel(id));
                rdo->setTdo(tdo);
                rdo->setPdo(pdo);
                rdo->setRelBcId(relBcid);
                rdo->setFlag(xAOD::sTgcRDO::Flag::Masked, digit->isDead());
            }
        }
        // digits skipped by the cabling map leave unused elements at the end
        rdos->resize(static_cast<std::size_t>(rdoIt - rdos->begin()));
        if (!xAOD::isSortedByIdentifierHash(*rdos)) {
            xAOD::sortByIdentifierHash(*rdos);
        }
        ATH_CHECK(rdoHandle.record(std::move(rdos), std::move(aux)));
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
