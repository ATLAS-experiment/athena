/*
Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUSAVTXFITTER_MUSAVTXFITTER_H
#define MUSAVTXFITTER_MUSAVTXFITTER_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "xAODTracking/VertexContainerFwd.h"
#include "xAODMuon/MuonContainer.h"
#include "xAODEventInfo/EventInfo.h"
#include "TrkVKalVrtFitter/TrkVKalVrtFitter.h"
#include "StoreGate/WriteDecorHandleKey.h"
#include "MuSAVtxFitter/MuSAVtxFitterTool.h"
#include "ITrackToVertex/ITrackToVertex.h"
#include "TriggerMatchingTool/IMatchingTool.h"
#include "TrigDecisionTool/TrigDecisionTool.h"

#include <array>

/**
 @class MuSAVtxFitter
 Execute method for the main MuSA vertex finding module. MuSAVtxFitter uses the MuSAVtxFitterTool and records a MuSA vertex container.
 */

namespace Rec {
    class MuSAVtxFitterTool;

    class MuSAVtxFitter : public AthReentrantAlgorithm
    {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;
        virtual ~MuSAVtxFitter();
        virtual StatusCode initialize() override;
        StatusCode fillCollections(std::vector<MuSAVtxFitterTool::WrkVrt>& workVerticesContainer,
                      xAOD::VertexContainer* MuSAVtxContainer,
                      xAOD::TrackParticleContainer* MuSAExtrapolatedTracksContainer,
                      const xAOD::MuonContainer& muonContainer,
                      const xAOD::TrackParticleContainer& MSTPContainer,
                      const EventContext& ctx) const;
        virtual StatusCode execute(const EventContext& ctx) const override;
        
    private:
        /** Run 3 replacement of the matching tool: the navigation of the isolated msonly leg points to containers
            which are not written out, so the muons are compared to the stored trigger muons by dR. Neither the
            isolation of the matched muon nor the narrow-scan cone are checked. */
        char matchRun3(const std::array<const xAOD::IParticle*, 2>& muons, size_t iChain,
                       const xAOD::MuonContainer& roiMuons, const xAOD::MuonContainer& fsMuons) const;

    protected:
        SG::ReadHandleKey<xAOD::MuonContainer> m_muonContainer { this, "MuonContainerName", "Muons", "Muon container key" };
        SG::ReadHandleKey<xAOD::EventInfo> m_eventInfo { this, "EventInfoName", "EventInfo", "Event info key" };
        SG::ReadHandleKey<xAOD::TrackParticleContainer> m_MSTPContainer {this, "MSTPContainerName", "MuonSpectrometerTrackParticles", "MSTP Key"};

        // MuSA vtx candidate output
        SG::WriteHandleKey<xAOD::VertexContainer> m_MuSAVertices { this, "MuSAVtxContainerName", "MuSAVertices", "MuSA vtx container" };

        // MuSA extrapolated tracks
        SG::WriteHandleKey<xAOD::TrackParticleContainer> m_MuSAExtrapolatedTracks { this, "MuSAExtrapolatedTracksName", "MuSAExtrapolatedTrackParticles", "MuSA extrapolated tracks" };

        // Tools
        ToolHandle<Rec::MuSAVtxFitterTool> m_MuSAVtxFitterTool{this, "MuSAVtxToolName", "Rec::MuSAVtxFitterTool"};
        ToolHandle<Reco::ITrackToVertex> m_trackToVertexTool{this, "TrackToVertexTool", "Reco::TrackToVertex"};
        ToolHandle<Trig::IMatchingTool> m_matchTool{this, "TrigMatchingTool", ""};
        // set for Run 3 input only, selects matchRun3 instead of the matching tool
        PublicToolHandle<Trig::TrigDecisionTool> m_trigDecTool{this, "TrigDecisionTool", ""};
        Gaudi::Property<double> m_trigPtScale{this, "TriggerPtScale", 0.9,
            "Fraction of the nominal leg pT required of the stored trigger muons in matchRun3"};
        SG::ReadHandleKey<xAOD::MuonContainer> m_roiTrigMuonKey{this, "RoITrigMuonContainerName", "HLT_Muons_RoI"};
        SG::ReadHandleKey<xAOD::MuonContainer> m_fsTrigMuonKey{this, "FSTrigMuonContainerName", "HLT_Muons_FS"};

        // Trigger matching, disabled if no chains are given
        Gaudi::Property<std::vector<std::string>> m_triggerChains{this, "TriggerChains", {}, "Chains to match the vertex muons to"};
        Gaudi::Property<double> m_triggerMatchDR{this, "TriggerMatchDR", 0.1, "Maximum dR between the extrapolated MS track and the trigger muon"};
        /// one "trigMatched_<chain>" bitmask per chain: 1 = first muon, 2 = second muon, 4 = both as a pair
        std::vector<SG::Accessor<char>> m_trigMatchAccessors;
        /// scaled pT thresholds of the first and the noL1 leg of each chain, Run 3 only
        std::vector<std::array<double, 2>> m_trigPtThresholds;

    }; // end class MuSAVtxFitter
}
#endif // MUSAVTXFITTER_MUSAVTXFITTER_H
