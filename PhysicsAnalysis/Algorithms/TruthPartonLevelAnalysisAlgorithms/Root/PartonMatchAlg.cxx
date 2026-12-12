/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Steffen Korn
/// @author Baptiste Ravina

#include "TruthPartonLevelAnalysisAlgorithms/PartonMatchAlg.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <typeinfo>
#include <unordered_set>
#include <vector>

#include "AthContainers/AuxElement.h"
#include "AthContainers/AuxTypeRegistry.h"
#include "Math/VectorUtil.h"

namespace CP {
using ROOT::Math::VectorUtil::DeltaR;

namespace {

// Look up the existing auxid for `name` without registering anything.
// Returns SG::null_auxid if the name is unknown OR not yet known to
// the registry, so the std::nullopt path below is reachable even when
// a truth-role decoration is absent (e.g. Z-decay decorations for
// hadronic / nu-nu / invisible channels on ttz / mc23_13p6TeV.522028).
template <typename T>
std::optional<T> readScalarOrFirstVectorValue(const xAOD::EventInfo& eventInfo,
                                              const std::string& name) {
  SG::AuxTypeRegistry& reg = SG::AuxTypeRegistry::instance();
  const SG::auxid_t id = reg.findAuxID(name);
  if (id == SG::null_auxid) {
    return std::nullopt;
  }

  // Inspect the type that's already registered under this name and
  // dispatch to the matching ConstAccessor. Constructing the accessor
  // from an auxid_t (not a name) skips the throwing type-mismatch
  // check that was the source of SG::ExcAuxTypeMismatch in the old
  // implementation.
  // In this AB build AuxTypeRegistry::getType returns const std::type_info*
  // (not a reference). Null means "no type info recorded", which we treat
  // as absent.
  const std::type_info* ti = reg.getType(id);
  if (ti == nullptr) {
    return std::nullopt;
  }
  if (*ti == typeid(T)) {
    SG::AuxElement::ConstAccessor<T> scalarAccessor(id);
    if (scalarAccessor.isAvailable(eventInfo)) {
      return scalarAccessor(eventInfo);
    }
  } else if (*ti == typeid(std::vector<T>)) {
    SG::AuxElement::ConstAccessor<std::vector<T>> vectorAccessor(id);
    if (vectorAccessor.isAvailable(eventInfo)) {
      const auto& values = vectorAccessor(eventInfo);
      if (!values.empty()) {
        return values.front();
      }
    }
  }

  return std::nullopt;  // now actually reachable
}

std::string matchedBranchName(const std::string& prefix,
                              const std::string& source) {
  return prefix + "_dRmatched_to_" + source;
}

std::string matchCountBranchName(const std::string& prefix,
                                 const std::string& source) {
  return "n_" + prefix + "_matched_to_" + source;
}

void decorateInt(const xAOD::EventInfo& eventInfo, const std::string& name,
                 const int value) {
  SG::AuxElement::Decorator<int> decorator(name);
  decorator(eventInfo) = value;
}

}  // namespace


StatusCode PartonMatchAlg::initialize() {
  ANA_MSG_INFO("Initializing PartonMatchAlg " << name());
  ANA_MSG_INFO("  - criticalDR " << m_criticalDR);
  ANA_MSG_INFO("  - criticalJetDR " << m_criticalJetDR);
  ANA_MSG_INFO("  - criticalElectronDR " << m_criticalElectronDR);
  ANA_MSG_INFO("  - criticalMuonDR " << m_criticalMuonDR);
  ANA_MSG_INFO("  - criticalLeptonDR " << m_criticalLeptonDR);
  ANA_MSG_INFO("  - criticalTauDR " << m_criticalTauDR);

  if (m_criticalDR.value() < 0.F) {
    ANA_MSG_ERROR("PartonMatchAlg criticalDR must be non-negative");
    return StatusCode::FAILURE;
  }

  if (m_criticalJetDR < 0.F) {
    m_criticalJetDR = m_criticalDR.value();
  }
  if (m_criticalTauDR < 0.F) {
    m_criticalTauDR = m_criticalDR.value();
  }
  const float leptonFallbackDR =
      m_criticalLeptonDR >= 0.F ? m_criticalLeptonDR.value() : m_criticalDR.value();
  if (m_criticalElectronDR < 0.F) {
    m_criticalElectronDR = leptonFallbackDR;
  }
  if (m_criticalMuonDR < 0.F) {
    m_criticalMuonDR = leptonFallbackDR;
  }

  ANA_CHECK(parseRoleDefinitions());

  ANA_CHECK(m_jetsHandle.initialize(m_systematicsList, SG::AllowEmpty));
  ANA_CHECK(m_jetSelection.initialize(m_systematicsList, m_jetsHandle,
                                      SG::AllowEmpty));
  ANA_CHECK(m_electronsHandle.initialize(m_systematicsList, SG::AllowEmpty));
  ANA_CHECK(m_electronSelection.initialize(m_systematicsList, m_electronsHandle,
                                           SG::AllowEmpty));
  ANA_CHECK(m_muonsHandle.initialize(m_systematicsList, SG::AllowEmpty));
  ANA_CHECK(m_muonSelection.initialize(m_systematicsList, m_muonsHandle,
                                       SG::AllowEmpty));
  ANA_CHECK(m_tausHandle.initialize(m_systematicsList, SG::AllowEmpty));
  ANA_CHECK(m_tauSelection.initialize(m_systematicsList, m_tausHandle,
                                      SG::AllowEmpty));
  ANA_CHECK(m_eventInfoHandle.initialize(m_systematicsList));
  ANA_CHECK(m_selection.initialize(m_systematicsList, m_eventInfoHandle,
                                   SG::AllowEmpty));
  ANA_CHECK(m_systematicsList.initialize());

  return StatusCode::SUCCESS;
}

StatusCode PartonMatchAlg::execute(const EventContext& ctx) const {
  for (const auto& sys : m_systematicsList.systematicsVector()) {
    // Parton matching labels are defined for nominal objects only.
    if (!sys.empty()) {
      continue;
    }
    ANA_CHECK(execute_syst(sys, ctx));
  }
  return StatusCode::SUCCESS;
}

StatusCode PartonMatchAlg::parseRoleDefinitions() {
  if (m_jetTruthRoleSpecs.value().empty() && m_leptonTruthRoleSpecs.value().empty()) {
    ANA_MSG_ERROR("PartonMatchAlg requires at least one configured truth role");
    return StatusCode::FAILURE;
  }

  m_jetTruthRoles.clear();
  m_leptonTruthRoles.clear();
  std::unordered_set<std::string> seenJetSources;
  std::unordered_set<std::string> seenLeptonSources;

  for (const std::string& spec : m_jetTruthRoleSpecs.value()) {
    auto role = parseRoleDefinition(spec);
    if (!role.has_value()) {
      return StatusCode::FAILURE;
    }
    if (!seenJetSources.insert(role->source).second) {
      ANA_MSG_ERROR("Duplicate PartonMatch truth source '"
                    << role->source << "' in jetTruthRoles");
      return StatusCode::FAILURE;
    }
    m_jetTruthRoles.push_back(std::move(*role));
  }

  for (const std::string& spec : m_leptonTruthRoleSpecs.value()) {
    auto role = parseRoleDefinition(spec);
    if (!role.has_value()) {
      return StatusCode::FAILURE;
    }
    if (!seenLeptonSources.insert(role->source).second) {
      ANA_MSG_ERROR("Duplicate PartonMatch truth source '"
                    << role->source << "' in leptonTruthRoles");
      return StatusCode::FAILURE;
    }
    m_leptonTruthRoles.push_back(std::move(*role));
  }

  return StatusCode::SUCCESS;
}

std::optional<PartonMatchAlg::TruthRoleDefinition>
PartonMatchAlg::parseRoleDefinition(const std::string& spec) const {
  TruthRoleDefinition role;
  role.source = spec;

  if (role.source.empty()) {
    ANA_MSG_ERROR("PartonMatch truth role specification is missing a source");
    return std::nullopt;
  }
  role.pdgIdSource = role.source + "_pdgId";

  return role;
}

StatusCode PartonMatchAlg::execute_syst(const CP::SystematicSet& sys,
                                        const EventContext& ctx) const {
  const xAOD::EventInfo* eventInfo = nullptr;
  ANA_CHECK(m_eventInfoHandle.retrieve(eventInfo, sys, ctx));


  for (const TruthRoleDefinition& role : m_jetTruthRoles) {
    decorateInt(*eventInfo, matchedBranchName("jet", role.source), -1);
    decorateInt(*eventInfo, matchCountBranchName("jet", role.source),
                0);
  }

  for (const TruthRoleDefinition& role : m_leptonTruthRoles) {
    decorateInt(*eventInfo, matchedBranchName("el", role.source), -1);
    decorateInt(*eventInfo, matchedBranchName("mu", role.source), -1);
    decorateInt(*eventInfo, matchedBranchName("tau", role.source), -1);
    decorateInt(*eventInfo, matchCountBranchName("lep", role.source),
                0);
  }

  if (m_selection && !m_selection.getBool(*eventInfo, sys)) {
    return StatusCode::SUCCESS;
  }

  std::vector<RecoObject> recoJets;
  std::vector<RecoObject> recoLeptons;

  const xAOD::JetContainer* jets = nullptr;
  if (!m_jetsHandle.empty()) {
    int jet_idx = 0;
    ANA_CHECK(m_jetsHandle.retrieve(jets, sys, ctx));
    for (std::size_t i = 0; i < jets->size(); ++i) {
      const xAOD::Jet* jet = jets->at(i);
      if (!m_jetSelection.getBool(*jet, sys)) {
        continue;
      }

      PtEtaPhiEVector p4;
      p4.SetCoordinates(jet->pt(), jet->eta(), jet->phi(), jet->e());
      recoJets.push_back({static_cast<int>(jet_idx), p4, RecoObjectType::Jet});
      jet_idx++;
    }
  }

  const xAOD::IParticleContainer* electrons = nullptr;
  if (!m_electronsHandle.empty()) {
    int el_idx = 0;
    ANA_CHECK(m_electronsHandle.retrieve(electrons, sys, ctx));
    for (std::size_t i = 0; i < electrons->size(); ++i) {
      const xAOD::IParticle* electron = electrons->at(i);
      if (!m_electronSelection.getBool(*electron, sys)) {
        continue;
      }

      PtEtaPhiEVector p4;
      p4.SetCoordinates(electron->pt(), electron->eta(), electron->phi(),
                        electron->e());
      recoLeptons.push_back(
          {static_cast<int>(el_idx), p4, RecoObjectType::Electron});
      el_idx++;
    }
  }

  const xAOD::IParticleContainer* muons = nullptr;
  if (!m_muonsHandle.empty()) {
    int mu_idx = 0;
    ANA_CHECK(m_muonsHandle.retrieve(muons, sys, ctx));
    for (std::size_t i = 0; i < muons->size(); ++i) {
      const xAOD::IParticle* muon = muons->at(i);
      if (!m_muonSelection.getBool(*muon, sys)) {
        continue;
      }

      PtEtaPhiEVector p4;
      p4.SetCoordinates(muon->pt(), muon->eta(), muon->phi(), muon->e());
      recoLeptons.push_back(
          {static_cast<int>(mu_idx), p4, RecoObjectType::Muon});
      mu_idx++;
    }
  }

  const xAOD::IParticleContainer* taus = nullptr;
  if (!m_tausHandle.empty()) {
    int tau_idx = 0;
    ANA_CHECK(m_tausHandle.retrieve(taus, sys, ctx));
    for (std::size_t i = 0; i < taus->size(); ++i) {
      const xAOD::IParticle* tau = taus->at(i);
      if (!m_tauSelection.getBool(*tau, sys)) {
        continue;
      }

      PtEtaPhiEVector p4;
      p4.SetCoordinates(tau->pt(), tau->eta(), tau->phi(), tau->e());
      recoLeptons.push_back(
          {static_cast<int>(tau_idx), p4, RecoObjectType::Tau});
      tau_idx++;
    }
  }

  for (const TruthRoleDefinition& role : m_jetTruthRoles) {
    int bestIndex = -1;
    int matchCount = 0;

    const auto match = resolveJetTruthRole(role, *eventInfo, recoJets);
    if (match.has_value()) {
      matchCount = static_cast<int>(match->candidates.size());
      if (!match->candidates.empty()) {
        bestIndex = match->candidates.front();
      }
    }

    decorateInt(*eventInfo, matchedBranchName("jet", role.source),
                bestIndex);
    decorateInt(*eventInfo, matchCountBranchName("jet", role.source),
                matchCount);
  }

  for (const TruthRoleDefinition& role : m_leptonTruthRoles) {
    int electronBestIndex = -1;
    int muonBestIndex = -1;
    int tauBestIndex = -1;
    int matchCount = 0;

    const auto match = resolveLeptonTruthRole(role, *eventInfo, recoLeptons);
    if (match.has_value()) {
      matchCount = static_cast<int>(match->candidates.size());
      const int bestIndex =
          match->candidates.empty() ? -1 : match->candidates.front();

      switch (match->recoType) {
        case RecoObjectType::Electron:
          electronBestIndex = bestIndex;
          break;
        case RecoObjectType::Muon:
          muonBestIndex = bestIndex;
          break;
        case RecoObjectType::Tau:
          tauBestIndex = bestIndex;
          break;
        case RecoObjectType::Jet:
          break;
      }
    }

    decorateInt(*eventInfo, matchedBranchName("el", role.source),
                electronBestIndex);
    decorateInt(*eventInfo, matchedBranchName("mu", role.source),
                muonBestIndex);
    decorateInt(*eventInfo, matchedBranchName("tau", role.source),
                tauBestIndex);
    decorateInt(*eventInfo, matchCountBranchName("lep", role.source),
                matchCount);
  }

  return StatusCode::SUCCESS;
}

std::optional<PartonMatchAlg::TruthRoleMatch>
PartonMatchAlg::resolveJetTruthRole(
    const TruthRoleDefinition& role, const xAOD::EventInfo& eventInfo,
    const std::vector<RecoObject>& recoJets) const {
  const auto truthP4 = readTruthP4(eventInfo, role.source);
  if (!truthP4.has_value()) {
    return std::nullopt;
  }

  // Only quarks and gluons can be matched to jets; roles without a pdgId
  // decoration keep the plain delta-R matching.
  const auto pdgId = readTruthPdgId(eventInfo, role.pdgIdSource);
  if (pdgId.has_value()) {
    const int absPdgId = std::abs(*pdgId);
    if (absPdgId > 5 && absPdgId != 21) {
      return std::nullopt;
    }
  }

  TruthRoleMatch match;
  match.recoType = RecoObjectType::Jet;
  match.candidates = collectCandidates(*truthP4, recoJets, m_criticalJetDR);
  return match;
}

std::optional<PartonMatchAlg::TruthRoleMatch>
PartonMatchAlg::resolveLeptonTruthRole(
    const TruthRoleDefinition& role, const xAOD::EventInfo& eventInfo,
    const std::vector<RecoObject>& recoLeptons) const {
  const auto truthP4 = readTruthP4(eventInfo, role.source);
  const auto pdgId = readTruthPdgId(eventInfo, role.pdgIdSource);
  if (!truthP4.has_value() || !pdgId.has_value()) {
    return std::nullopt;
  }

  const auto recoType = pdgIdToRecoType(*pdgId);
  if (!recoType.has_value()) {
    return std::nullopt;
  }

  TruthRoleMatch match;
  match.recoType = *recoType;

  float matchingDr = m_criticalDR.value();

  if (*recoType == RecoObjectType::Electron) {
    matchingDr = m_criticalElectronDR.value();
  } else if (*recoType == RecoObjectType::Muon) {
    matchingDr = m_criticalMuonDR.value();
  } else if (*recoType == RecoObjectType::Tau) {
    matchingDr = m_criticalTauDR.value();
  }


  match.candidates =
      collectCandidates(*truthP4, recoLeptons, matchingDr, *recoType);
  return match;
}

std::optional<PartonMatchAlg::PtEtaPhiMVector> PartonMatchAlg::readTruthP4(
    const xAOD::EventInfo& eventInfo, const std::string& source) const {
  const auto pt =
      readScalarOrFirstVectorValue<float>(eventInfo, source + "_pt");
  const auto eta =
      readScalarOrFirstVectorValue<float>(eventInfo, source + "_eta");
  const auto phi =
      readScalarOrFirstVectorValue<float>(eventInfo, source + "_phi");
  const auto mass =
      readScalarOrFirstVectorValue<float>(eventInfo, source + "_m");

  if (!pt.has_value() || !eta.has_value() || !phi.has_value() ||
      !mass.has_value()) {
    return std::nullopt;
  }

  PtEtaPhiMVector p4;
  p4.SetCoordinates(*pt, *eta, *phi, *mass);
  return p4;
}

std::optional<int> PartonMatchAlg::readTruthPdgId(
    const xAOD::EventInfo& eventInfo, const std::string& source) const {
  return readScalarOrFirstVectorValue<int>(eventInfo, source);
}

std::vector<int> PartonMatchAlg::collectCandidates(
    const PtEtaPhiMVector& truthP4, const std::vector<RecoObject>& recoObjects,
    const float criticalDR,
    const std::optional<RecoObjectType> requiredType) const {
  std::vector<std::pair<double, int>> rankedCandidates;

  for (const RecoObject& reco : recoObjects) {
    if (requiredType.has_value() && reco.type != *requiredType) {
      continue;
    }

    const double dr = DeltaR(truthP4, reco.p4);
    if (dr < criticalDR) {
      rankedCandidates.emplace_back(dr, reco.idx);
    }
  }

  std::sort(rankedCandidates.begin(), rankedCandidates.end());

  std::vector<int> candidates;
  candidates.reserve(rankedCandidates.size());
  for (const auto& candidate : rankedCandidates) {
    candidates.push_back(candidate.second);
  }
  return candidates;
}

std::optional<PartonMatchAlg::RecoObjectType> PartonMatchAlg::pdgIdToRecoType(
    const int pdgId) const {
  const int absPdgId = std::abs(pdgId);
  if (absPdgId == 11) {
    return RecoObjectType::Electron;
  }
  if (absPdgId == 13) {
    return RecoObjectType::Muon;
  }
  if (absPdgId == 15) {
    return RecoObjectType::Tau;
  }
  return std::nullopt;
}

}  // namespace CP
