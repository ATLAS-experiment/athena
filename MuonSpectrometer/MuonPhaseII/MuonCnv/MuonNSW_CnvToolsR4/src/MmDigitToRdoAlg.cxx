/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MmDigitToRdoAlg.h"

#include "RdoContainerHelpers.h"

#include <optional>

#include "StoreGate/ReadCondHandle.h"
#include "StoreGate/WriteHandle.h"
#include "xAODMuonRawData/MmRDOAuxContainer.h"
#include "xAODMuonRawData/MuonRawDataHelpers.h"

namespace MuonR4 {
    StatusCode MmDigitToRdoAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_digitKey.initialize());
        ATH_CHECK(m_rdoKey.initialize());
        ATH_CHECK(m_calibTool.retrieve());
        ATH_CHECK(m_cablingKey.initialize(!m_cablingKey.empty()));
        return StatusCode::SUCCESS;
    }

    StatusCode MmDigitToRdoAlg::execute(const EventContext& ctx) const {
        const MmDigitContainer* digits{nullptr};
        ATH_CHECK(SG::get(digits, m_digitKey, ctx));

        SG::WriteHandle<xAOD::MmRDOContainer> rdoHandle{m_rdoKey, ctx};

        const Nsw_CablingMap* cablingMap{nullptr};
        if (!m_cablingKey.empty()) {
            SG::ReadCondHandle<Nsw_CablingMap> readCondHandle{m_cablingKey, ctx};
            if (!readCondHandle.isValid()) {
                ATH_MSG_ERROR("Cannot find Micromegas cabling map!");
                return StatusCode::FAILURE;
            }
            cablingMap = readCondHandle.cptr();
        }

        const MmIdHelper& idHelper = m_idHelperSvc->mmIdHelper();
        std::size_t nDigits{0};
        for (const MmDigitCollection* digitColl : *digits) {
            nDigits += digitColl->size();
        }
        auto [rdos, aux] = makeRdoContainer<xAOD::MmRDO, xAOD::MmRDOAuxContainer>(ctx, nDigits);
        auto rdoIt = rdos->begin();
        for (const MmDigitCollection* digitColl : *digits) {
            for (const MmDigit* digit : *digitColl) {
                Identifier id = digit->identify();
                int tdo{0}, relBcid{0}, pdo{0};
                m_calibTool->timeToTdo(ctx, digit->stripResponseTime(), id, tdo, relBcid);
                m_calibTool->chargeToPdo(ctx, digit->stripResponseCharge(), id, pdo);

                if (cablingMap) {
                    std::optional<Identifier> correctedChannelId = cablingMap->correctChannel(id, msgStream());
                    if (!correctedChannelId) {
                        ATH_MSG_DEBUG("Channel was shifted outside its connector "
                                      "and is therefore not decoded into an RDO");
                        continue;
                    }
                    id = *correctedChannelId;
                }
                xAOD::MmRDO* rdo = *rdoIt++;
                rdo->setIdentifierHash(m_idHelperSvc->detElementHash(id));
                rdo->setGasGap(idHelper.gasGap(id));
                rdo->setChannel(idHelper.channel(id));
                rdo->setTdo(tdo);
                rdo->setPdo(pdo);
                rdo->setRelBcId(relBcid);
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
