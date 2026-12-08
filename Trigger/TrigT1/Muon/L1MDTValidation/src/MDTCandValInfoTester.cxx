/*
Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MDTCandValInfoTester.h"
#include "xAODMuonPrepData/MdtDriftCircleContainer.h"
#include <StoreGate/ReadHandle.h>

namespace L1Muon {
    MDTCandValInfoTester::MDTCandValInfoTester(MuonVal::MuonTesterTree& tree, const std::string& container_name) :
        MuonTesterBranch(tree, "L1MDT candidate info tester " + container_name),
        m_candidateInfoKey{container_name} {}

    bool MDTCandValInfoTester::fill(const EventContext& ctx) {
        if (m_candidateInfoKey.empty()) {
            ATH_MSG_DEBUG("No MDT candidate info key configured; skipping detailed candidate validation");
            return true;
        }

        SG::ReadHandle<L1Muon::L1MDT::CandidateInfoContainer> candidateInfoHandle{m_candidateInfoKey, ctx};
        if (!candidateInfoHandle.isValid()) {
            ATH_MSG_DEBUG("MDT candidate info container " << m_candidateInfoKey.fullKey()
                          << " is not available. Skipping detailed candidate validation");
            return true;
        }

        for (std::size_t candidateIndex = 0; candidateIndex < candidateInfoHandle->size(); ++candidateIndex) {
            const L1Muon::L1MDT::CandidateInfo& info = candidateInfoHandle->at(candidateIndex);
            const unsigned int candIdx = static_cast<unsigned int>(candidateIndex);
            m_candidateIndex.push_back(candIdx);
            m_seedIndex.push_back(static_cast<unsigned int>(info.seedIndex));
            m_eta.push_back(info.eta); // this is filled with the eta of the RPC candidate
            m_phi.push_back(info.phi);
            m_rpcFitM.push_back(info.m);
            m_rpcFitB.push_back(info.b);
            m_heHalfWidth.push_back(info.heHalfWidth); // hit eaxtraction window, half width in tubes
            m_processed.push_back(info.processed);
            
            //4 RPC z/R position information
            for (std::size_t layer = 0; layer < info.rpcZ.size(); ++layer) {
                m_rpcLayerCandidateIndex.push_back(candIdx); // link to the candidate
                m_rpcLayerIndex.push_back(static_cast<unsigned int>(layer));
                m_rpcZ.push_back(info.rpcZ[layer]);
                m_rpcR.push_back(info.rpcR[layer]);
            }
            
            // chambers selected by region selector for a given candidate
            for (const Identifier& chamber : info.regSelChambers) {
                m_regSelCandidateIndex.push_back(candIdx);
                m_regSelChamber.push_back(static_cast<unsigned long long>(chamber.get_compact()));
            }
            // chambers selected by the window around the RPC fit for a given candidate, 
            // slot=inner/middle/outer stations
            // for each slot the crossed chamber is at front, then its neighbours along eta if they have tubes inside the window
            for (std::size_t slot = 0; slot < info.stationChambers.size(); ++slot) {
                for (const Identifier& chamber : info.stationChambers[slot]) {
                    m_stationChamberCandidateIndex.push_back(candIdx);
                    m_stationChamberSlot.push_back(static_cast<unsigned int>(slot));
                    m_stationChamber.push_back(static_cast<unsigned long long>(chamber.get_compact()));
                }
                // hits in the crossed chamber and its neighbours, ONLY hits inside the window and with a valid drift time when a calibration tool is configured
                for (const xAOD::MdtDriftCircle* hit : info.hits[slot]) {
                    if (!hit) continue;
                    m_hitCandidateIndex.push_back(candIdx);
                    m_hitStationSlot.push_back(static_cast<unsigned int>(slot));
                    m_hitIdentifier.push_back(static_cast<unsigned long long>(hit->identify().get_compact()));
                }
            }

            // segments validation for a given candidate
            const auto appendSegments = [this, candIdx](const auto& segments, unsigned int finder, unsigned int slot) {
                for (std::size_t segmentIndex = 0; segmentIndex < segments.size(); ++segmentIndex) {
                    const L1Muon::L1MDT::Segment& segment = segments[segmentIndex];
                    m_segmentCandidateIndex.push_back(candIdx);
                    m_segmentStationSlot.push_back(slot); // inner/middle/outer
                    m_segmentFinder.push_back(finder);  // 0=CSF 1=Legendre
                    m_segmentIndex.push_back(static_cast<unsigned int>(segmentIndex));
                    m_segmentM.push_back(segment.m());
                    m_segmentB.push_back(segment.b());
                    m_segmentChi2.push_back(segment.chi2());
                    m_segmentNHits.push_back(segment.nHits());
                    m_segmentZMin.push_back(segment.zMin());
                    m_segmentZMax.push_back(segment.zMax());
                    m_segmentZRef.push_back(segment.zRef());
                    m_segmentRRef.push_back(segment.rRef());
                }
            };
            for (std::size_t slot = 0; slot < L1Muon::L1MDT::nStationSlots; ++slot) {
                appendSegments(info.csfSegments[slot], 0, static_cast<unsigned int>(slot));
                appendSegments(info.legendreSegments[slot], 1, static_cast<unsigned int>(slot));
            }
            // pt estimate information for a given candidate
            m_ptAvailabilityCandidateIndex.push_back(candIdx);
            m_ptAvailable.push_back(info.ptEstimate.has_value());
            if (info.ptEstimate) {
                m_ptCandidateIndex.push_back(candIdx);
                m_ptNStations.push_back(info.ptEstimate->nStations);
                m_pt.push_back(info.ptEstimate->pt);
                m_ptDeltaBeta.push_back(info.ptEstimate->deltaBeta);
                m_ptSagitta.push_back(info.ptEstimate->sagitta);
                m_ptLeverArm.push_back(info.ptEstimate->leverArm);
            }
        }
        return true;
    }

    bool MDTCandValInfoTester::declare_keys() {
        return m_candidateInfoKey.empty() || declare_dependency(m_candidateInfoKey);
    }
    bool MDTCandValInfoTester::init() { return declare_keys(); }

}  // namespace L1Muon