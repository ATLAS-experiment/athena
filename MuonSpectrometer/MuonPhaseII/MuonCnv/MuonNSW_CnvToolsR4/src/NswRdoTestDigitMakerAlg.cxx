/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "NswRdoTestDigitMakerAlg.h"

#include <memory>
#include <unordered_map>

#include "StoreGate/WriteHandle.h"

namespace MuonR4 {
    StatusCode NswRdoTestDigitMakerAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_mmDigitKey.initialize(!m_mmDigitKey.empty()));
        ATH_CHECK(m_sTgcDigitKey.initialize(!m_sTgcDigitKey.empty()));
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoTestDigitMakerAlg::execute(const EventContext& ctx) const {
        if (!m_mmDigitKey.empty()) ATH_CHECK(makeMmDigits(ctx));
        if (!m_sTgcDigitKey.empty()) ATH_CHECK(makeSTgcDigits(ctx));
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoTestDigitMakerAlg::makeMmDigits(const EventContext& ctx) const {
        const MmIdHelper& idHelper = m_idHelperSvc->mmIdHelper();
        struct Hit {
            const char* station;
            int eta, phi, multilayer, gasGap, channel;
            float time, charge;
        };
        // Not sorted by detector element. The time includes the MM peak time and latency (225 ns), the charge is in e-
        const Hit hits[] = {{"MMS", 2, 2, 1, 3, 500, 300.f, 3.e5f}, {"MML", 1, 1, 2, 1, 10, 250.f, 2.e5f},
                            {"MML", 1, 1, 1, 1, 10, 260.f, 2.e5f},  {"MML", 1, 1, 1, 4, 700, 330.f, 4.e5f}};
        std::unordered_map<IdentifierHash, std::unique_ptr<MmDigitCollection>> digitMap{};
        for (const Hit& hit : hits) {
            bool isValid{false};
            const Identifier id = idHelper.channelID(hit.station, hit.eta, hit.phi, hit.multilayer, hit.gasGap,
                                                     hit.channel, isValid);
            if (!isValid) {
                ATH_MSG_FATAL("Invalid MM test identifier " << hit.station << " " << hit.eta << " " << hit.phi);
                return StatusCode::FAILURE;
            }
            const Identifier elementId = idHelper.elementID(id);
            const IdentifierHash collHash = m_idHelperSvc->moduleHash(elementId);
            std::unique_ptr<MmDigitCollection>& coll = digitMap[collHash];
            if (!coll) coll = std::make_unique<MmDigitCollection>(elementId, collHash);
            coll->push_back(std::make_unique<MmDigit>(id, hit.time, hit.charge));
        }
        SG::WriteHandle<MmDigitContainer> digits{m_mmDigitKey, ctx};
        ATH_CHECK(digits.record(std::make_unique<MmDigitContainer>(idHelper.module_hash_max())));
        for (auto& [hash, coll] : digitMap) {
            ATH_CHECK(digits->addCollection(coll.release(), hash));
        }
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoTestDigitMakerAlg::makeSTgcDigits(const EventContext& ctx) const {
        const sTgcIdHelper& idHelper = m_idHelperSvc->stgcIdHelper();
        struct Hit {
            const char* station;
            int eta, phi, multilayer, gasGap, channelType, channel;
            std::uint16_t bcTag;
            float time, charge;
            bool isDead;
        };
        // Not sorted by detector element, the charge is in pC. The last hit is outside the readout window: dropped
        const Hit hits[] = {{"STS", 2, 2, 1, 3, 1, 50, 0, 20.f, 0.15f, false},
                            {"STL", 1, 1, 2, 1, 2, 12, 0, -30.f, 0.08f, true},
                            {"STL", 1, 1, 1, 2, 0, 8, 0, 10.f, 0.12f, false},
                            {"STL", 1, 1, 1, 1, 1, 100, 0, 60.f, 0.09f, false},
                            {"STL", 1, 1, 1, 1, 1, 101, 0, 500.f, 0.09f, false}};
        std::unordered_map<IdentifierHash, std::unique_ptr<sTgcDigitCollection>> digitMap{};
        for (const Hit& hit : hits) {
            bool isValid{false};
            const Identifier id = idHelper.channelID(hit.station, hit.eta, hit.phi, hit.multilayer, hit.gasGap,
                                                     hit.channelType, hit.channel, isValid);
            if (!isValid) {
                ATH_MSG_FATAL("Invalid sTGC test identifier " << hit.station << " " << hit.eta << " " << hit.phi);
                return StatusCode::FAILURE;
            }
            const Identifier elementId = idHelper.elementID(id);
            const IdentifierHash collHash = m_idHelperSvc->moduleHash(elementId);
            std::unique_ptr<sTgcDigitCollection>& coll = digitMap[collHash];
            if (!coll) coll = std::make_unique<sTgcDigitCollection>(elementId, collHash);
            coll->push_back(std::make_unique<sTgcDigit>(id, hit.bcTag, hit.time, hit.charge, hit.isDead, false));
        }
        SG::WriteHandle<sTgcDigitContainer> digits{m_sTgcDigitKey, ctx};
        ATH_CHECK(digits.record(std::make_unique<sTgcDigitContainer>(idHelper.detectorElement_hash_max())));
        for (auto& [hash, coll] : digitMap) {
            ATH_CHECK(digits->addCollection(coll.release(), hash));
        }
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
