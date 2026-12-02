/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MuonPhysValMonitoringAlgR4.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <map>
#include <ranges>
#include <unordered_set>

#include "AthenaMonitoringKernel/Monitored.h"
#include "GaudiKernel/SystemOfUnits.h"
#include "MuonTruthHelpers/MuonSimHitHelpers.h"
#include "StoreGate/ReadHandle.h"
#include "TruthUtils/TruthClasses.h"
#include "xAODTruth/xAODTruthHelpers.h"

namespace {
    constexpr float s_minTruthPt = 5. * Gaudi::Units::GeV;
    constexpr float s_maxTruthEta = 2.7;

    bool passesAcceptance(const xAOD::TruthParticle& truthMu) {
        return truthMu.pt() > s_minTruthPt && std::abs(truthMu.eta()) < s_maxTruthEta;
    }

    /// Prompt muons: the (linked) truth particle is classified as an isolated muon
    bool isPromptMuon(const xAOD::IParticle& particle) {
        const xAOD::IParticle* truth =
            particle.type() == xAOD::Type::TruthParticle ? &particle : xAOD::TruthHelpers::getTruthParticle(particle);
        return truth && xAOD::TruthHelpers::getParticleTruthType(*truth) == MCTruthPartClassifier::IsoMuon;
    }

    constexpr int s_minTruthSegmentPrecisionHits = 4;
    constexpr float s_minSegmentTruthPt = 10. * Gaudi::Units::GeV;
    constexpr float s_maxSegmentTruthEta = 2.8;

    /// Truth segments that are expected to be reconstructable
    bool passesSegmentSelection(const xAOD::MuonSegment& truthSegment, const xAOD::TruthParticle& truthMu) {
        return truthSegment.nPrecisionHits() >= s_minTruthSegmentPrecisionHits && truthMu.pt() > s_minSegmentTruthPt &&
               std::abs(truthMu.eta()) < s_maxSegmentTruthEta;
    }

    using enum xAOD::MuonSummaryType;
    /// Monitored summary values; their names are the monitored variables of the histograms
    constexpr std::array<xAOD::MuonSummaryType, 33> s_summaryTypes{
        innerSmallHits,           innerLargeHits,           middleSmallHits,           middleLargeHits,
        outerSmallHits,           outerLargeHits,           extendedSmallHits,         extendedLargeHits,
        innerSmallHoles,          innerLargeHoles,          middleSmallHoles,          middleLargeHoles,
        outerSmallHoles,          outerLargeHoles,          extendedSmallHoles,        extendedLargeHoles,
        innerClosePrecisionHits,  middleClosePrecisionHits, outerClosePrecisionHits,   extendedClosePrecisionHits,
        innerTriggerEtaHits,      innerTriggerPhiHits,      middleTriggerEtaHits,      middleTriggerPhiHits,
        outerTriggerEtaHits,      outerTriggerPhiHits,      innerTriggerEtaHoles,      innerTriggerPhiHoles,
        middleTriggerEtaHoles,    middleTriggerPhiHoles,    outerTriggerEtaHoles,      outerTriggerPhiHoles,
        sTgcPadHits};
}  // namespace

namespace MuonPhysValMonitoringR4 {

    StatusCode MuonPhysValMonitoringAlgR4::initialize() {
        ATH_CHECK(m_muonsName.initialize());
        ATH_CHECK(m_muonsTruthName.initialize());
        ATH_CHECK(m_muonSegmentsName.initialize());
        ATH_CHECK(m_muonSegmentsTruthName.initialize());
        m_decorKeysSink.emplace_back(m_muonsName, "truthParticleLink");
        m_decorKeysSink.emplace_back(m_muonSegmentsName, "truthSegmentLink");
        m_decorKeysSink.emplace_back(m_muonSegmentsTruthName, "truthParticleLink");
        m_decorKeysSink.emplace_back(m_muonSegmentsTruthName, "pt");
        ATH_CHECK(m_decorKeysSink.initialize());

        ATH_CHECK(m_recoKinematicsTools.retrieve());
        ATH_CHECK(m_truthKinematicsTools.retrieve());
        ATH_CHECK(m_hitSummaryTools.retrieve());
        ATH_CHECK(m_efficiencyTools.retrieve());
        ATH_CHECK(m_segmentEfficiencyTools.retrieve());

        const std::map<std::string, Selection_t> selections{{"Prompt", isPromptMuon}};

        // the inclusive plots are the entry without an author or chamber to select
        std::vector<std::string> authorDirs{"Inclusive"};
        std::vector<std::optional<xAOD::Muon::Author>> authors{std::nullopt};
        const auto authorIds = std::views::iota(0, static_cast<int>(xAOD::Muon::NumberOfMuonAuthors));
        for (const std::string& name : m_authorNames.value()) {
            const auto id = std::ranges::find(authorIds, name, [](int author) {
                return xAOD::Muon::toString(static_cast<xAOD::Muon::Author>(author));
            });
            if (id == authorIds.end()) {
                ATH_MSG_FATAL("Unknown muon author: " << name);
                return StatusCode::FAILURE;
            }
            authorDirs.push_back(name);
            authors.emplace_back(static_cast<xAOD::Muon::Author>(*id));
        }

        using ChIndex = Muon::MuonStationIndex::ChIndex;
        std::vector<std::string> chamberDirs{"Inclusive"};
        std::vector<std::optional<ChIndex>> chambers{std::nullopt};
        for (const std::string& name : m_chamberNames.value()) {
            const ChIndex chamber = Muon::MuonStationIndex::chIndex(name);
            // CSS and CSL only enter the inclusive segment efficiency
            if (chamber == ChIndex::ChUnknown || chamber == ChIndex::CSS || chamber == ChIndex::CSL) {
                ATH_MSG_FATAL("Unknown chamber index: " << name);
                return StatusCode::FAILURE;
            }
            chamberDirs.push_back(name);
            chambers.emplace_back(chamber);
        }

        // buildToolMap throws if a tool is missing
        using ToolMap_t = std::map<std::string, int>;
        const auto recoTools = Monitored::buildToolMap<ToolMap_t>(m_recoKinematicsTools, "RecoKinematics",
                                                                  m_categoryNames.value(), authorDirs);
        const auto truthTools =
            Monitored::buildToolMap<int>(m_truthKinematicsTools, "TruthKinematics", m_categoryNames.value());
        const auto hitTools = Monitored::buildToolMap<int>(m_hitSummaryTools, "HitSummary", m_categoryNames.value());
        const auto efficiencyTools = Monitored::buildToolMap<ToolMap_t>(m_efficiencyTools, "Efficiency",
                                                                        m_categoryNames.value(), authorDirs);
        const auto segmentTools = Monitored::buildToolMap<ToolMap_t>(
            m_segmentEfficiencyTools, "SegmentEfficiency", m_categoryNames.value(), chamberDirs);

        for (const std::string& name : m_categoryNames.value()) {
            const auto selection = selections.find(name);
            if (selection == selections.end()) {
                ATH_MSG_FATAL("Unknown muon category: " << name);
                return StatusCode::FAILURE;
            }
            Category& category = m_categories.emplace_back();
            category.selection = selection->second;
            for (std::size_t i = 0; i < authors.size(); ++i) {
                category.authorTools.push_back(
                    {authors[i], recoTools.at(name).at(authorDirs[i]), efficiencyTools.at(name).at(authorDirs[i])});
            }
            for (std::size_t i = 0; i < chambers.size(); ++i) {
                category.segmentEfficiency.emplace_back(chambers[i], segmentTools.at(name).at(chamberDirs[i]));
            }
            category.truthKinematics = truthTools.at(name);
            category.hitSummary = hitTools.at(name);
        }
        return StatusCode::SUCCESS;
    }

    StatusCode MuonPhysValMonitoringAlgR4::execute(const EventContext& ctx) const {
        const xAOD::MuonContainer* muons{nullptr};
        const xAOD::TruthParticleContainer* truthMuons{nullptr};
        ATH_CHECK(SG::get(muons, m_muonsName, ctx));
        ATH_CHECK(SG::get(truthMuons, m_muonsTruthName, ctx));
        const xAOD::MuonSegmentContainer* segments{nullptr};
        const xAOD::MuonSegmentContainer* truthSegments{nullptr};
        ATH_CHECK(SG::get(segments, m_muonSegmentsName, ctx));
        ATH_CHECK(SG::get(truthSegments, m_muonSegmentsTruthName, ctx));
        ATH_MSG_DEBUG("Muons: " << muons->size() << ", truth muons: " << truthMuons->size() << ", segments: "
                                << segments->size() << ", truth segments: " << truthSegments->size());

        // reco muons grouped by the truth particle they are linked to
        std::map<const xAOD::TruthParticle*, std::vector<const xAOD::Muon*>> recoMuonsPerTruth;
        for (const xAOD::Muon* mu : *muons) {
            if (const xAOD::TruthParticle* linked = xAOD::TruthHelpers::getTruthParticle(*mu)) {
                recoMuonsPerTruth[linked].push_back(mu);
            }
        }

        // truth segments that have at least one reco segment matched to them
        std::unordered_set<const xAOD::MuonSegment*> foundTruthSegments;
        for (const xAOD::MuonSegment* segment : *segments) {
            if (const xAOD::MuonSegment* truthSegment = MuonR4::getMatchedTruthSegment(*segment)) {
                foundTruthSegments.insert(truthSegment);
            }
        }

        for (const Category& category : m_categories) {
            std::vector<const xAOD::Muon*> selected;
            std::ranges::copy_if(*muons, std::back_inserter(selected),
                                 [&category](const xAOD::Muon* mu) { return category.selection(*mu); });
            fillHitSummary(m_hitSummaryTools[category.hitSummary], selected);

            std::vector<const xAOD::TruthParticle*> selectedTruth;
            std::ranges::copy_if(*truthMuons, std::back_inserter(selectedTruth),
                                 [&category](const xAOD::TruthParticle* truthMu) {
                                     return passesAcceptance(*truthMu) && category.selection(*truthMu);
                                 });
            fillKinematics(m_truthKinematicsTools[category.truthKinematics], selectedTruth);

            for (const AuthorTools& tools : category.authorTools) {
                const auto hasAuthor = [&tools](const xAOD::Muon* mu) {
                    return !tools.author || mu->isAuthor(*tools.author);
                };
                std::vector<const xAOD::Muon*> fromAuthor;
                std::ranges::copy_if(selected, std::back_inserter(fromAuthor), hasAuthor);
                fillKinematics(m_recoKinematicsTools[tools.recoKinematics], fromAuthor);

                std::vector<Probe> probes;
                for (const xAOD::TruthParticle* truthMu : selectedTruth) {
                    const auto itr = recoMuonsPerTruth.find(truthMu);
                    probes.push_back(
                        {truthMu, itr != recoMuonsPerTruth.end() && std::ranges::any_of(itr->second, hasAuthor)});
                }
                fillEfficiency(m_efficiencyTools[tools.efficiency], probes);
            }

            // one probe per selected truth segment, as a function of its truth muon
            std::vector<Probe> segmentProbes;
            for (const xAOD::MuonSegment* truthSegment : *truthSegments) {
                const xAOD::TruthParticle* truthMu = MuonR4::getTruthMatchedParticle(*truthSegment);
                if (!truthMu || !passesSegmentSelection(*truthSegment, *truthMu) || !category.selection(*truthMu)) {
                    continue;
                }
                segmentProbes.push_back(
                    {truthMu, foundTruthSegments.contains(truthSegment), truthSegment->chamberIndex()});
            }
            for (const auto& [chamber, tool] : category.segmentEfficiency) {
                std::vector<Probe> fromChamber;
                std::ranges::copy_if(segmentProbes, std::back_inserter(fromChamber),
                                     [&chamber](const Probe& probe) { return !chamber || probe.chamber == *chamber; });
                fillEfficiency(m_segmentEfficiencyTools[tool], fromChamber);
            }
        }
        return StatusCode::SUCCESS;
    }

    template <class Particle_t>
    void MuonPhysValMonitoringAlgR4::fillKinematics(const ToolHandle<GenericMonitoringTool>& tool,
                                                    const std::vector<const Particle_t*>& particles) const {
        auto pt = Monitored::Collection("pt", particles,
                                        [](const Particle_t* p) { return p->pt() / Gaudi::Units::GeV; });
        auto eta = Monitored::Collection("eta", particles, [](const Particle_t* p) { return p->eta(); });
        auto phi = Monitored::Collection("phi", particles, [](const Particle_t* p) { return p->phi(); });
        auto charge = Monitored::Collection("charge", particles, [](const Particle_t* p) { return p->charge(); });
        auto mon = Monitored::Group(tool, pt, eta, phi, charge);
    }

    void MuonPhysValMonitoringAlgR4::fillEfficiency(const ToolHandle<GenericMonitoringTool>& tool,
                                                    const std::vector<Probe>& probes) const {
        auto passed = Monitored::Collection("isReconstructed", probes,
                                            [](const Probe& p) -> double { return p.isReconstructed; });
        auto pt = Monitored::Collection("pt", probes,
                                        [](const Probe& p) { return p.truthMu->pt() / Gaudi::Units::GeV; });
        auto eta = Monitored::Collection("eta", probes, [](const Probe& p) { return p.truthMu->eta(); });
        auto phi = Monitored::Collection("phi", probes, [](const Probe& p) { return p.truthMu->phi(); });
        auto mon = Monitored::Group(tool, passed, pt, eta, phi);
    }

    void MuonPhysValMonitoringAlgR4::fillHitSummary(const ToolHandle<GenericMonitoringTool>& tool,
                                                    const std::vector<const xAOD::Muon*>& muons) const {
        for (const xAOD::MuonSummaryType type : s_summaryTypes) {
            std::vector<int> values;
            for (const xAOD::Muon* mu : muons) {
                uint8_t value{0};
                if (mu->summaryValue(value, type)) values.push_back(value);
            }
            auto summary = Monitored::Collection(std::string{xAOD::toString(type)}, values);
            auto mon = Monitored::Group(tool, summary);
        }
    }

}  // namespace MuonPhysValMonitoringR4
