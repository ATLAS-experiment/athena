/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "NswRdoRoundTripTestAlg.h"

#include <cmath>
#include <vector>

#include "MuonRDO/STGC_RawData.h"
#include "StoreGate/ReadHandle.h"
#include "xAODMuonRawData/MuonRawDataHelpers.h"

namespace MuonR4 {
    namespace {
        /// Whether the sTGC digit time is inside the readout window (same as in sTgcDigitToRdoAlg)
        bool inSTgcWindow(float time) {
            constexpr double lowerTimeBound = Muon::STGC_RawData::s_lowerTimeBound;
            constexpr double bcLength = 25.;  // ns
            return time >= lowerTimeBound && time < lowerTimeBound + Muon::STGC_RawData::s_BCWindow * bcLength;
        }
    }  // namespace

    StatusCode NswRdoRoundTripTestAlg::initialize() {
        ATH_CHECK(m_idHelperSvc.retrieve());
        const bool doMm = !m_mmDigitKey.empty();
        const bool doSTgc = !m_sTgcDigitKey.empty();
        ATH_CHECK(m_mmDigitKey.initialize(doMm));
        ATH_CHECK(m_mmRdoKey.initialize(doMm));
        ATH_CHECK(m_mmDecodedKey.initialize(doMm));
        ATH_CHECK(m_sTgcDigitKey.initialize(doSTgc));
        ATH_CHECK(m_sTgcRdoKey.initialize(doSTgc));
        ATH_CHECK(m_sTgcDecodedKey.initialize(doSTgc));
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoRoundTripTestAlg::execute(const EventContext& ctx) const {
        if (!m_mmDigitKey.empty()) ATH_CHECK(checkMm(ctx));
        if (!m_sTgcDigitKey.empty()) ATH_CHECK(checkSTgc(ctx));
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoRoundTripTestAlg::checkMm(const EventContext& ctx) const {
        const MmDigitContainer* digits{nullptr};
        const xAOD::MmRDOContainer* rdos{nullptr};
        const MmDigitContainer* decoded{nullptr};
        ATH_CHECK(SG::get(digits, m_mmDigitKey, ctx));
        ATH_CHECK(SG::get(rdos, m_mmRdoKey, ctx));
        ATH_CHECK(SG::get(decoded, m_mmDecodedKey, ctx));

        const MmIdHelper& idHelper = m_idHelperSvc->mmIdHelper();
        if (!xAOD::isSortedByIdentifierHash(*rdos)) {
            ATH_MSG_ERROR("The MM RDOs are not sorted by identifierHash");
            return StatusCode::FAILURE;
        }
        std::size_t nDigits{0}, nDecoded{0};
        for (const MmDigitCollection* coll : *decoded) nDecoded += coll->size();
        for (const MmDigitCollection* coll : *digits) {
            for (const MmDigit* digit : *coll) {
                ++nDigits;
                const Identifier id = digit->identify();
                const xAOD::MmRDO* rdo{nullptr};
                for (const xAOD::MmRDO* candidate : *rdos) {
                    if (candidate->identifierHash() == m_idHelperSvc->detElementHash(id) &&
                        candidate->gasGap() == idHelper.gasGap(id) && candidate->channel() == idHelper.channel(id)) {
                        rdo = candidate;
                    }
                }
                if (!rdo) {
                    ATH_MSG_ERROR("No MM RDO for " << m_idHelperSvc->toString(id));
                    return StatusCode::FAILURE;
                }
                const MmDigit* back{nullptr};
                for (const MmDigitCollection* decColl : *decoded) {
                    for (const MmDigit* candidate : *decColl) {
                        if (candidate->identify() == id) back = candidate;
                    }
                }
                if (!back) {
                    ATH_MSG_ERROR("No decoded MM digit for " << m_idHelperSvc->toString(id));
                    return StatusCode::FAILURE;
                }
                const double dTime = std::abs(back->stripResponseTime() - digit->stripResponseTime());
                const double dCharge = std::abs(back->stripResponseCharge() - digit->stripResponseCharge());
                ATH_MSG_INFO("MM " << m_idHelperSvc->toString(id) << ": tdo " << rdo->tdo() << ", pdo " << rdo->pdo()
                                   << ", relBcId " << static_cast<int>(rdo->relBcId()) << ", time change " << dTime
                                   << " ns, charge change " << dCharge);
                if (dTime > m_timeTolerance || dCharge > m_relChargeTolerance * digit->stripResponseCharge()) {
                    ATH_MSG_ERROR("The round trip changed the MM digit " << m_idHelperSvc->toString(id) << " too much");
                    return StatusCode::FAILURE;
                }
            }
        }
        if (rdos->size() != nDigits || nDecoded != nDigits) {
            ATH_MSG_ERROR("MM: " << nDigits << " digits, " << rdos->size() << " RDOs and " << nDecoded
                                 << " decoded digits");
            return StatusCode::FAILURE;
        }
        return StatusCode::SUCCESS;
    }

    StatusCode NswRdoRoundTripTestAlg::checkSTgc(const EventContext& ctx) const {
        const sTgcDigitContainer* digits{nullptr};
        const xAOD::sTgcRDOContainer* rdos{nullptr};
        const sTgcDigitContainer* decoded{nullptr};
        ATH_CHECK(SG::get(digits, m_sTgcDigitKey, ctx));
        ATH_CHECK(SG::get(rdos, m_sTgcRdoKey, ctx));
        ATH_CHECK(SG::get(decoded, m_sTgcDecodedKey, ctx));

        const sTgcIdHelper& idHelper = m_idHelperSvc->stgcIdHelper();
        if (!xAOD::isSortedByIdentifierHash(*rdos)) {
            ATH_MSG_ERROR("The sTGC RDOs are not sorted by identifierHash");
            return StatusCode::FAILURE;
        }
        std::size_t nKept{0}, nDecoded{0};
        for (const sTgcDigitCollection* coll : *decoded) nDecoded += coll->size();
        for (const sTgcDigitCollection* coll : *digits) {
            for (const sTgcDigit* digit : *coll) {
                const Identifier id = digit->identify();
                const xAOD::sTgcRDO* rdo{nullptr};
                for (const xAOD::sTgcRDO* candidate : *rdos) {
                    if (candidate->identifierHash() == m_idHelperSvc->detElementHash(id) &&
                        candidate->gasGap() == idHelper.gasGap(id) && candidate->channel() == idHelper.channel(id) &&
                        static_cast<int>(candidate->channelType()) == idHelper.channelType(id)) {
                        rdo = candidate;
                    }
                }
                const sTgcDigit* back{nullptr};
                for (const sTgcDigitCollection* decColl : *decoded) {
                    for (const sTgcDigit* candidate : *decColl) {
                        if (candidate->identify() == id) back = candidate;
                    }
                }
                if (!inSTgcWindow(digit->time())) {
                    if (rdo || back) {
                        ATH_MSG_ERROR("The sTGC digit " << m_idHelperSvc->toString(id)
                                                        << " outside the time window was kept");
                        return StatusCode::FAILURE;
                    }
                    continue;
                }
                ++nKept;
                if (!rdo || !back) {
                    ATH_MSG_ERROR("No sTGC RDO or decoded digit for " << m_idHelperSvc->toString(id));
                    return StatusCode::FAILURE;
                }
                const double dTime = std::abs(back->time() - digit->time());
                const double dCharge = std::abs(back->charge() - digit->charge());
                ATH_MSG_INFO("sTGC " << m_idHelperSvc->toString(id) << ": tdo " << rdo->tdo() << ", pdo " << rdo->pdo()
                                     << ", relBcId " << static_cast<int>(rdo->relBcId()) << ", time change " << dTime
                                     << " ns, charge change " << dCharge);
                if (rdo->hasFlag(xAOD::sTgcRDO::Flag::Masked) != digit->isDead() || back->isDead() != digit->isDead()) {
                    ATH_MSG_ERROR("The dead flag of the sTGC digit " << m_idHelperSvc->toString(id) << " is not kept");
                    return StatusCode::FAILURE;
                }
                if (dTime > m_timeTolerance || dCharge > m_relChargeTolerance * digit->charge()) {
                    ATH_MSG_ERROR("The round trip changed the sTGC digit " << m_idHelperSvc->toString(id)
                                                                << " too much");
                    return StatusCode::FAILURE;
                }
            }
        }
        if (rdos->size() != nKept || nDecoded != nKept) {
            ATH_MSG_ERROR("sTGC: " << nKept << " digits in the time window, " << rdos->size() << " RDOs and "
                                   << nDecoded << " decoded digits");
            return StatusCode::FAILURE;
        }
        return StatusCode::SUCCESS;
    }
}  // namespace MuonR4
