/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MmRdoToDigitAlg.h"

#include <memory>
#include <unordered_map>

#include "StoreGate/WriteHandle.h"

namespace MuonR4 {
    StatusCode MmRdoToDigitAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_rdoKey.initialize());
        ATH_CHECK(m_digitKey.initialize());
        ATH_CHECK(m_calibTool.retrieve());
        return StatusCode::SUCCESS;
    }

    StatusCode MmRdoToDigitAlg::execute(const EventContext& ctx) const {
        const xAOD::MmRDOContainer* rdos{nullptr};
        ATH_CHECK(SG::get(rdos, m_rdoKey, ctx));

        const MmIdHelper& idHelper = m_idHelperSvc->mmIdHelper();
        const IdContext detElContext = idHelper.detectorElement_context();

        std::unordered_map<IdentifierHash, std::unique_ptr<MmDigitCollection>> digitMap{};
        // The RDOs are sorted by identifierHash(): the detector element identifier is only rebuilt on a change
        IdentifierHash lastHash{};
        Identifier detElId{};
        for (const xAOD::MmRDO* rdo : *rdos) {
            if (!lastHash.is_valid() || rdo->identifierHash() != lastHash) {
                lastHash = rdo->identifierHash();
                if (idHelper.get_id(lastHash, detElId, &detElContext)) {
                    ATH_MSG_ERROR("Cannot build the detector element identifier from hash " << lastHash);
                    return StatusCode::FAILURE;
                }
            }
            const Identifier id =
                idHelper.channelID(detElId, idHelper.multilayer(detElId), rdo->gasGap(), rdo->channel());

            float time{0.f}, charge{0.f};
            m_calibTool->tdoToTime(ctx, true, rdo->tdo(), id, time, rdo->relBcId());
            m_calibTool->pdoToCharge(ctx, true, rdo->pdo(), id, charge);

            // The digit collections are not in a 1-to-1 relation with the RDO hashes: they are per module
            const Identifier elementId = idHelper.elementID(id);
            const IdentifierHash collHash = m_idHelperSvc->moduleHash(elementId);
            std::unique_ptr<MmDigitCollection>& outCollection = digitMap[collHash];
            if (!outCollection) {
                outCollection = std::make_unique<MmDigitCollection>(elementId, collHash);
            }
            outCollection->push_back(std::make_unique<MmDigit>(id, time, charge));
        }

        SG::WriteHandle<MmDigitContainer> digits{m_digitKey, ctx};
        ATH_CHECK(digits.record(std::make_unique<MmDigitContainer>(idHelper.module_hash_max())));
        for (auto& [hash, collection] : digitMap) {
            ATH_CHECK(digits->addCollection(collection.release(), hash));
        }
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
