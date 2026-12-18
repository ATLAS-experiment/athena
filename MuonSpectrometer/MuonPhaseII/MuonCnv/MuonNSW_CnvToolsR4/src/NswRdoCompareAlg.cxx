/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "NswRdoCompareAlg.h"

#include <algorithm>
#include <tuple>
#include <vector>

#include "xAODMuonRawData/MuonRawDataHelpers.h"

namespace {
    using MmRdoKey = std::tuple<unsigned, int, int, unsigned, unsigned, unsigned>;
    using sTgcRdoKey = std::tuple<unsigned, int, int, int, unsigned, unsigned, unsigned, bool>;
    using MmDigitKey = std::tuple<Identifier::value_type, float, float>;
    using sTgcDigitKey = std::tuple<Identifier::value_type, unsigned, float, float, bool>;

    template <typename Key>
    bool sortAndCompare(std::vector<Key>& a, std::vector<Key>& b) {
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        return a == b;
    }
}  // namespace

namespace MuonR4 {
    StatusCode NswRdoCompareAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_mmRdoKey.initialize(!m_mmRdoKey.empty()));
        ATH_CHECK(m_mmLegacyRdoKey.initialize(!m_mmLegacyRdoKey.empty()));
        ATH_CHECK(m_mmDigitKey.initialize(!m_mmDigitKey.empty()));
        ATH_CHECK(m_mmLegacyDigitKey.initialize(!m_mmLegacyDigitKey.empty()));
        ATH_CHECK(m_sTgcRdoKey.initialize(!m_sTgcRdoKey.empty()));
        ATH_CHECK(m_sTgcLegacyRdoKey.initialize(!m_sTgcLegacyRdoKey.empty()));
        ATH_CHECK(m_sTgcDigitKey.initialize(!m_sTgcDigitKey.empty()));
        ATH_CHECK(m_sTgcLegacyDigitKey.initialize(!m_sTgcLegacyDigitKey.empty()));
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoCompareAlg::execute(const EventContext& ctx) const {
        if (!m_mmRdoKey.empty()) ATH_CHECK(compareMm(ctx));
        if (!m_sTgcRdoKey.empty()) ATH_CHECK(compareSTgc(ctx));
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoCompareAlg::finalize() {
        if ((!m_mmRdoKey.empty() && m_nMmRdos == 0) || (!m_sTgcRdoKey.empty() && m_nsTgcRdos == 0)) {
            ATH_MSG_ERROR("No RDOs were compared: the check did not test anything");
            return StatusCode::FAILURE;
        }
        ATH_MSG_INFO("Compared " << m_nMmRdos << " MM RDOs, " << m_nMmDigits << " MM digits, " << m_nsTgcRdos
                                 << " sTGC RDOs and " << m_nsTgcDigits << " sTGC digits: no difference");
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoCompareAlg::compareMm(const EventContext& ctx) const {
        const xAOD::MmRDOContainer* rdos{nullptr};
        const Muon::MM_RawDataContainer* legacyRdos{nullptr};
        ATH_CHECK(SG::get(rdos, m_mmRdoKey, ctx));
        ATH_CHECK(SG::get(legacyRdos, m_mmLegacyRdoKey, ctx));
        if (!xAOD::isSortedByIdentifierHash(*rdos)) {
            ATH_MSG_ERROR("The xAOD MM RDOs are not sorted by identifierHash");
            return StatusCode::FAILURE;
        }

        const MmIdHelper& idHelper = m_idHelperSvc->mmIdHelper();
        std::vector<MmRdoKey> newRdos{}, oldRdos{};
        for (const xAOD::MmRDO* rdo : *rdos) {
            newRdos.emplace_back(rdo->identifierHash(), rdo->gasGap(), rdo->channel(), rdo->tdo(), rdo->pdo(),
                                 rdo->relBcId());
        }
        for (const Muon::MM_RawDataCollection* coll : *legacyRdos) {
            for (const Muon::MM_RawData* rdo : *coll) {
                const Identifier id = rdo->identify();
                oldRdos.emplace_back(m_idHelperSvc->detElementHash(id), idHelper.gasGap(id), idHelper.channel(id),
                                     rdo->time(), rdo->charge(), rdo->relBcid());
            }
        }
        m_nMmRdos += newRdos.size();
        if (!sortAndCompare(newRdos, oldRdos)) {
            ATH_MSG_ERROR("xAOD and legacy MM RDOs differ: " << newRdos.size() << " against "
                          << oldRdos.size() << " hits");
            return StatusCode::FAILURE;
        }

        if (m_mmDigitKey.empty()) return StatusCode::SUCCESS;
        const MmDigitContainer* digits{nullptr};
        const MmDigitContainer* legacyDigits{nullptr};
        ATH_CHECK(SG::get(digits, m_mmDigitKey, ctx));
        ATH_CHECK(SG::get(legacyDigits, m_mmLegacyDigitKey, ctx));
        std::vector<MmDigitKey> newDigits{}, oldDigits{};
        for (const MmDigitCollection* coll : *digits) {
            for (const MmDigit* digit : *coll) {
                newDigits.emplace_back(digit->identify().get_compact(), digit->stripResponseTime(),
                                  digit->stripResponseCharge());
            }
        }
        for (const MmDigitCollection* coll : *legacyDigits) {
            for (const MmDigit* digit : *coll) {
                oldDigits.emplace_back(digit->identify().get_compact(), digit->stripResponseTime(),
                                  digit->stripResponseCharge());
            }
        }
        m_nMmDigits += newDigits.size();
        if (!sortAndCompare(newDigits, oldDigits)) {
            ATH_MSG_ERROR("MM digits from the xAOD and the legacy RDOs differ: " << newDigits.size() << " against "
                                                                                 << oldDigits.size() << " digits");
            return StatusCode::FAILURE;
        }
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoCompareAlg::compareSTgc(const EventContext& ctx) const {
        const xAOD::sTgcRDOContainer* rdos{nullptr};
        const Muon::STGC_RawDataContainer* legacyRdos{nullptr};
        ATH_CHECK(SG::get(rdos, m_sTgcRdoKey, ctx));
        ATH_CHECK(SG::get(legacyRdos, m_sTgcLegacyRdoKey, ctx));
        if (!xAOD::isSortedByIdentifierHash(*rdos)) {
            ATH_MSG_ERROR("The xAOD sTGC RDOs are not sorted by identifierHash");
            return StatusCode::FAILURE;
        }

        const sTgcIdHelper& idHelper = m_idHelperSvc->stgcIdHelper();
        std::vector<sTgcRdoKey> newRdos{}, oldRdos{};
        for (const xAOD::sTgcRDO* rdo : *rdos) {
            newRdos.emplace_back(rdo->identifierHash(), rdo->gasGap(), static_cast<int>(rdo->channelType()),
                                 rdo->channel(), rdo->tdo(), rdo->pdo(), rdo->relBcId(),
                                 rdo->hasFlag(xAOD::sTgcRDO::Flag::Masked));
        }
        for (const Muon::STGC_RawDataCollection* coll : *legacyRdos) {
            for (const Muon::STGC_RawData* rdo : *coll) {
                const Identifier id = rdo->identify();
                oldRdos.emplace_back(m_idHelperSvc->detElementHash(id), idHelper.gasGap(id), idHelper.channelType(id),
                                     idHelper.channel(id), static_cast<unsigned int>(rdo->time()), rdo->charge(),
                                     rdo->bcTag(), rdo->isDead());
            }
        }
        m_nsTgcRdos += newRdos.size();
        if (!sortAndCompare(newRdos, oldRdos)) {
            ATH_MSG_ERROR("xAOD and legacy sTGC RDOs differ: " << newRdos.size() << " against "
                          << oldRdos.size() << " hits");
            return StatusCode::FAILURE;
        }

        if (m_sTgcDigitKey.empty()) return StatusCode::SUCCESS;
        const sTgcDigitContainer* digits{nullptr};
        const sTgcDigitContainer* legacyDigits{nullptr};
        ATH_CHECK(SG::get(digits, m_sTgcDigitKey, ctx));
        ATH_CHECK(SG::get(legacyDigits, m_sTgcLegacyDigitKey, ctx));
        std::vector<sTgcDigitKey> newDigits{}, oldDigits{};
        for (const sTgcDigitCollection* coll : *digits) {
            for (const sTgcDigit* digit : *coll) {
                newDigits.emplace_back(digit->identify().get_compact(), digit->bcTag(), digit->time(), digit->charge(),
                                  digit->isDead());
            }
        }
        for (const sTgcDigitCollection* coll : *legacyDigits) {
            for (const sTgcDigit* digit : *coll) {
                oldDigits.emplace_back(digit->identify().get_compact(), digit->bcTag(), digit->time(), digit->charge(),
                                  digit->isDead());
            }
        }
        m_nsTgcDigits += newDigits.size();
        if (!sortAndCompare(newDigits, oldDigits)) {
            ATH_MSG_ERROR("sTGC digits from the xAOD and the legacy RDOs differ: " << newDigits.size() << " against "
                                                                                   << oldDigits.size() << " digits");
            return StatusCode::FAILURE;
        }
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
