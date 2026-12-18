/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "sTgcRdoToDigitAlg.h"

#include <cstdint>
#include <memory>
#include <unordered_map>

#include "StoreGate/WriteHandle.h"

namespace MuonR4 {
    /// relBcId of the trigger bunch crossing
    constexpr int s_triggerRelBcId{3};

    StatusCode sTgcRdoToDigitAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_rdoKey.initialize());
        ATH_CHECK(m_digitKey.initialize());
        ATH_CHECK(m_calibTool.retrieve());
        return StatusCode::SUCCESS;
    }

    StatusCode sTgcRdoToDigitAlg::execute(const EventContext& ctx) const {
        const xAOD::sTgcRDOContainer* rdos{nullptr};
        ATH_CHECK(SG::get(rdos, m_rdoKey, ctx));

        const sTgcIdHelper& idHelper = m_idHelperSvc->stgcIdHelper();
        const IdContext detElContext = idHelper.detectorElement_context();

        std::unordered_map<IdentifierHash, std::unique_ptr<sTgcDigitCollection>> digitMap{};
        // The RDOs are sorted by identifierHash(): the detector element identifier is only rebuilt on a change
        IdentifierHash lastHash{};
        Identifier detElId{};
        for (const xAOD::sTgcRDO* rdo : *rdos) {
            if (!lastHash.is_valid() || rdo->identifierHash() != lastHash) {
                lastHash = rdo->identifierHash();
                if (idHelper.get_id(lastHash, detElId, &detElContext)) {
                    ATH_MSG_ERROR("Cannot build the detector element identifier from hash " << lastHash);
                    return StatusCode::FAILURE;
                }
            }
            const Identifier id = idHelper.channelID(detElId, idHelper.multilayer(detElId), rdo->gasGap(),
                                                     static_cast<int>(rdo->channelType()), rdo->channel());

            float time{0.f}, charge{0.f};
            m_calibTool->tdoToTime(ctx, true, rdo->tdo(), id, time, rdo->relBcId());
            m_calibTool->pdoToCharge(ctx, true, rdo->pdo(), id, charge);

            // The digit bcTag is the offset to the trigger bunch crossing
            const int relBcid = rdo->relBcId();
            const auto bcTag = static_cast<std::uint16_t>(relBcid < s_triggerRelBcId ? ~(s_triggerRelBcId - relBcid)
                                                                                     : relBcid - s_triggerRelBcId);

            // The digit collections are not in a 1-to-1 relation with the RDO hashes: they are per module
            const Identifier elementId = idHelper.elementID(id);
            const IdentifierHash collHash = m_idHelperSvc->moduleHash(elementId);
            std::unique_ptr<sTgcDigitCollection>& outCollection = digitMap[collHash];
            if (!outCollection) {
                outCollection = std::make_unique<sTgcDigitCollection>(elementId, collHash);
            }
            outCollection->push_back(std::make_unique<sTgcDigit>(id, bcTag, time, charge,
                                                                 rdo->hasFlag(xAOD::sTgcRDO::Flag::Masked), true));
        }

        SG::WriteHandle<sTgcDigitContainer> digits{m_digitKey, ctx};
        ATH_CHECK(digits.record(std::make_unique<sTgcDigitContainer>(idHelper.detectorElement_hash_max())));
        for (auto& [hash, collection] : digitMap) {
            ATH_CHECK(digits->addCollection(collection.release(), hash));
        }
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
