/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Steffen Korn
/// @author Baptiste Ravina

#ifndef TRUTHPARTONLEVELANALYSISALGORITHMS_PARTONMATCHALG_H
#define TRUTHPARTONLEVELANALYSISALGORITHMS_PARTONMATCHALG_H

#include <AnaAlgorithm/AnaReentrantAlgorithm.h>
#include <SelectionHelpers/SysReadSelectionHandle.h>
#include <SystematicsHandles/SysReadHandle.h>
#include <xAODBase/IParticleContainer.h>
#include <xAODEventInfo/EventInfo.h>
#include <xAODJet/JetContainer.h>
#include <AsgTools/PropertyWrapper.h>

#include <optional>
#include <string>
#include <vector>

#include "Math/Vector4D.h"

namespace CP {

class PartonMatchAlg final : public EL::AnaReentrantAlgorithm {
    public:
    using EL::AnaReentrantAlgorithm::AnaReentrantAlgorithm;
    /// Configure handles and parse truth-role definitions before the event loop.
    StatusCode initialize() override;
    /// Run matching for each configured systematic variation.
    StatusCode execute(const EventContext& ctx) const override;

    private:
    using PtEtaPhiEVector = ROOT::Math::PtEtaPhiEVector;
    using PtEtaPhiMVector = ROOT::Math::PtEtaPhiMVector;

    enum class RecoObjectType { Jet, Electron, Muon, Tau };

    struct RecoObject {
        int idx = -1;
        PtEtaPhiEVector p4;
        RecoObjectType type = RecoObjectType::Jet;
    };

    struct TruthRoleDefinition {
        std::string source;
        std::string pdgIdSource;
    };

    struct TruthRoleMatch {
        RecoObjectType recoType = RecoObjectType::Jet;
        std::vector<int> candidates;
    };

    /// Execute matching and decorations for one systematic variation.
    StatusCode execute_syst(const CP::SystematicSet& sys,
                            const EventContext& ctx) const;
    /// Convert configured truth-role property strings into validated role
    /// objects.
    StatusCode parseRoleDefinitions();

    /// Parse one truth-role source and its PDG ID decoration name.
    std::optional<TruthRoleDefinition> parseRoleDefinition(
        const std::string& spec) const;
    /// Resolve a jet truth role to its truth particle and matching reco jets.
    std::optional<TruthRoleMatch> resolveJetTruthRole(
        const TruthRoleDefinition& role, const xAOD::EventInfo& eventInfo,
        const std::vector<RecoObject>& recoJets) const;
    /// Resolve a lepton truth role to its truth particle and matching reco
    /// leptons.
    std::optional<TruthRoleMatch> resolveLeptonTruthRole(
        const TruthRoleDefinition& role, const xAOD::EventInfo& eventInfo,
        const std::vector<RecoObject>& recoLeptons) const;

    /// Read the truth four-vector decorations for a configured source.
    std::optional<PtEtaPhiMVector> readTruthP4(const xAOD::EventInfo& eventInfo,
                                                const std::string& source) const;
    /// Read the truth PDG ID decoration for a configured source.
    std::optional<int> readTruthPdgId(const xAOD::EventInfo& eventInfo,
                                        const std::string& source) const;
    /// Return selected reco object indices within the matching delta-R threshold.
    std::vector<int> collectCandidates(
        const PtEtaPhiMVector& truthP4,
        const std::vector<RecoObject>& recoObjects, float criticalDR,
        std::optional<RecoObjectType> requiredType = std::nullopt) const;

    /// Map a truth lepton PDG ID onto the reco object type used for matching.
    std::optional<RecoObjectType> pdgIdToRecoType(int pdgId) const;

    CP::SysListHandle m_systematicsList{this};

    CP::SysReadHandle<xAOD::JetContainer> m_jetsHandle{
        this, "jets", "", "the jet container to use"};
    CP::SysReadSelectionHandle m_jetSelection{this, "jetSelection", "",
                                                "the selection on the input jets"};
    CP::SysReadHandle<xAOD::IParticleContainer> m_electronsHandle{
        this, "electrons", "", "the electron container to use"};
    CP::SysReadSelectionHandle m_electronSelection{
        this, "electronSelection", "", "the selection on the input electrons"};
    CP::SysReadHandle<xAOD::IParticleContainer> m_muonsHandle{
        this, "muons", "", "the muon container to use"};
    CP::SysReadSelectionHandle m_muonSelection{
        this, "muonSelection", "", "the selection on the input muons"};
    CP::SysReadHandle<xAOD::IParticleContainer> m_tausHandle{
        this, "taus", "", "the tau container to use"};
    CP::SysReadSelectionHandle m_tauSelection{this, "tauSelection", "",
                                                "the selection on the input taus"};
    CP::SysReadHandle<xAOD::EventInfo> m_eventInfoHandle{
        this, "eventInfo", "EventInfo",
        "the EventInfo container to read selection decisions from"};

    CP::SysReadSelectionHandle m_selection{
        this, "eventSelection", "",
        "Name of the selection on which this PartonMatch instance is allowed to "
        "run"};

    Gaudi::Property<std::vector<std::string>> m_jetTruthRoleSpecs{
        this, "jetTruthRoles", {},
        "Ordered list of configured jet truth roles"};

    Gaudi::Property<std::vector<std::string>> m_leptonTruthRoleSpecs{
        this, "leptonTruthRoles", {},
        "Ordered list of configured lepton truth roles"};

    Gaudi::Property<float> m_criticalDR{
        this, "criticalDR", 0.3F,
        "Default maximum delta R for matching all objects"};

    Gaudi::Property<float> m_criticalJetDR{
        this, "criticalJetDR", -1.F,
        "Object-specific maximum delta R for matching jets"};

    Gaudi::Property<float> m_criticalElectronDR{
        this, "criticalElectronDR", -1.F,
        "Object-specific maximum delta R for matching electrons"};

    Gaudi::Property<float> m_criticalMuonDR{
        this, "criticalMuonDR", -1.F,
        "Object-specific maximum delta R for matching muons"};

    Gaudi::Property<float> m_criticalLeptonDR{
        this, "criticalLeptonDR", -1.F,
        "Compatibility maximum delta R for matching electrons and muons"};

    Gaudi::Property<float> m_criticalTauDR{
        this, "criticalTauDR", -1.F,
        "Object-specific maximum delta R for matching taus"};

    std::vector<TruthRoleDefinition> m_jetTruthRoles;
    std::vector<TruthRoleDefinition> m_leptonTruthRoles;
};

}  // namespace CP

#endif