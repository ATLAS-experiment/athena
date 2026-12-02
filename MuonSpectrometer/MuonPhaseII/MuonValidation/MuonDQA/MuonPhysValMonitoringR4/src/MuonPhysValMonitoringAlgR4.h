/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUONPHYSVALMONITORINGR4_MUONPHYSVALMONITORINGALGR4_H
#define MUONPHYSVALMONITORINGR4_MUONPHYSVALMONITORINGALGR4_H

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonStationIndex/MuonStationIndex.h"
#include "StoreGate/ReadDecorHandleKeyArray.h"
#include "StoreGate/ReadHandleKey.h"
#include "xAODBase/IParticle.h"
#include "xAODMuon/MuonContainer.h"
#include "xAODMuon/MuonSegmentContainer.h"
#include "xAODTruth/TruthParticleContainer.h"


namespace MuonPhysValMonitoringR4 {

    /// Fills the Phase II muon validation plots of simulated events; the histograms are defined in python
    class MuonPhysValMonitoringAlgR4 : public AthReentrantAlgorithm {
    public:
        using AthReentrantAlgorithm::AthReentrantAlgorithm;

        virtual StatusCode initialize() override;
        virtual StatusCode execute(const EventContext& ctx) const override;

    private:
        using Selection_t = bool (*)(const xAOD::IParticle&);

        /// Positions of the monitoring tools of one muon author in the tool arrays
        struct AuthorTools {
            std::optional<xAOD::Muon::Author> author{};  ///< empty for the inclusive plots
            int recoKinematics{0};
            int efficiency{0};
        };

        /// Selection of a muon category and the positions of its monitoring tools in the tool arrays
        struct Category {
            Selection_t selection{nullptr};
            int truthKinematics{0};
            int hitSummary{0};
            std::vector<AuthorTools> authorTools{};
            /// the chamber is empty for the inclusive plots
            std::vector<std::pair<std::optional<Muon::MuonStationIndex::ChIndex>, int>> segmentEfficiency{};
        };

        /// Truth muon entering an efficiency, once per truth segment for the segment efficiencies
        struct Probe {
            const xAOD::TruthParticle* truthMu{nullptr};
            bool isReconstructed{false};
            /// chamber index of the truth segment
            Muon::MuonStationIndex::ChIndex chamber{Muon::MuonStationIndex::ChIndex::ChUnknown};
        };

        /// Fill pt, eta, phi and charge of reco or truth muons
        template <class Particle_t>
        void fillKinematics(const ToolHandle<GenericMonitoringTool>& tool,
                            const std::vector<const Particle_t*>& particles) const;
        /// Fill the efficiencies as a function of the truth muon pt, eta and phi
        void fillEfficiency(const ToolHandle<GenericMonitoringTool>& tool, const std::vector<Probe>& probes) const;
        /// Fill the per-layer hit and hole counts stored in the muon summary
        void fillHitSummary(const ToolHandle<GenericMonitoringTool>& tool,
                            const std::vector<const xAOD::Muon*>& muons) const;

        Gaudi::Property<std::vector<std::string>> m_categoryNames{this, "Categories", {}};
        Gaudi::Property<std::vector<std::string>> m_authorNames{this, "SelectMuonAuthors", {}};
        Gaudi::Property<std::vector<std::string>> m_chamberNames{this, "Chambers", {}};

        ToolHandleArray<GenericMonitoringTool> m_recoKinematicsTools{this, "RecoKinematicsMonTools", {}};
        ToolHandleArray<GenericMonitoringTool> m_truthKinematicsTools{this, "TruthKinematicsMonTools", {}};
        ToolHandleArray<GenericMonitoringTool> m_hitSummaryTools{this, "HitSummaryMonTools", {}};
        ToolHandleArray<GenericMonitoringTool> m_efficiencyTools{this, "EfficiencyMonTools", {}};
        ToolHandleArray<GenericMonitoringTool> m_segmentEfficiencyTools{this, "SegmentEfficiencyMonTools", {}};

        SG::ReadHandleKey<xAOD::MuonContainer> m_muonsName{this, "MuonContainerName", "Muons"};
        SG::ReadHandleKey<xAOD::TruthParticleContainer> m_muonsTruthName{this, "MuonTruthParticleContainerName",
                                                                         "MuonTruthParticles"};
        SG::ReadHandleKey<xAOD::MuonSegmentContainer> m_muonSegmentsName{this, "MuonSegmentContainerName",
                                                                         "MsSegments"};
        SG::ReadHandleKey<xAOD::MuonSegmentContainer> m_muonSegmentsTruthName{this, "MuonTruthSegmentContainerName",
                                                                              "MuonTruthSegments"};
        /// Truth links decorated on the reco muons, the reco segments and the truth segments
        SG::ReadDecorHandleKeyArray<SG::AuxVectorBase> m_decorKeysSink{this, "decorKeys", {}};

        std::vector<Category> m_categories;
    };

}  // namespace MuonPhysValMonitoringR4

#endif
