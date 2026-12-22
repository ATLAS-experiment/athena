/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValMETGM.h"

#include "AthContainers/ConstDataVector.h"
#include "AthenaMonitoringKernel/Monitored.h"
#include "FourMomUtils/P4Helpers.h"
#include "METUtilities/METHelpers.h"
#include "PATCore/AcceptData.h"
#include "xAODMissingET/MissingETAssociationHelper.h"
#include "xAODMissingET/MissingETAuxContainer.h"

#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>


namespace {

  constexpr double toGeV = 1e-3;

  // Term names. They are also the prefix of the monitored variable names, so
  // they have to agree with the lists in the python configuration.
  const std::array<std::string, 7> inputTerms = {
    "RefEle", "RefGamma", "RefTau", "RefMuons", "RefJet", "SoftClus", "PVSoftTrk"};
  const std::string finalTrk = "FinalTrk";
  const std::string finalClus = "FinalClus";

  // Vectorial and scalar pT sum of a set of particles
  std::pair<xAOD::IParticle::FourMom_t, double>
  calculateParticleSums(const auto& particles) {
    xAOD::IParticle::FourMom_t fourMom{};
    double sumPt = 0.0;
    for (const auto* p : particles) {
      fourMom += p->p4();
      sumPt += p->pt();
    }
    return {fourMom, sumPt};
  }

}


namespace MissingEtDQA {

  StatusCode PhysValMETGM::initialize()
  {
    ATH_CHECK(m_monTool.retrieve());

    ATH_CHECK(m_muonSelTool.retrieve());
    ATH_CHECK(m_elecSelLHTool.retrieve());
    ATH_CHECK(m_photonSelIsEMTool.retrieve());
    ATH_CHECK(m_tauSelTool.retrieve());
    ATH_CHECK(m_metmaker.retrieve());

    ATH_CHECK(m_eventInfoKey.initialize());
    ATH_CHECK(m_muonColl.initialize());
    ATH_CHECK(m_eleColl.initialize());
    ATH_CHECK(m_gammaColl.initialize());
    ATH_CHECK(m_tauColl.initialize());
    ATH_CHECK(m_jetColl.initialize());
    ATH_CHECK(m_coreMetKey.initialize());
    ATH_CHECK(m_metMapKey.initialize());
    ATH_CHECK(m_truthMetKey.initialize(m_isMC));

    return StatusCode::SUCCESS;
  }


  StatusCode PhysValMETGM::execute(const EventContext& ctx) const
  {

    SG::ReadHandle<xAOD::EventInfo> eventInfo(m_eventInfoKey, ctx);
    SG::ReadHandle<xAOD::MuonContainer> muons(m_muonColl, ctx);
    SG::ReadHandle<xAOD::ElectronContainer> electrons(m_eleColl, ctx);
    SG::ReadHandle<xAOD::PhotonContainer> photons(m_gammaColl, ctx);
    SG::ReadHandle<xAOD::TauJetContainer> taus(m_tauColl, ctx);
    SG::ReadHandle<xAOD::JetContainer> jets(m_jetColl, ctx);

    SG::ReadHandle<xAOD::MissingETContainer> coreMet(m_coreMetKey, ctx);
    SG::ReadHandle<xAOD::MissingETAssociationMap> metMap(m_metMapKey, ctx);

    const float weight = eventInfo->beamSpotWeight();

    // Object selection
    ConstDataVector<xAOD::ElectronContainer> selElectrons(SG::VIEW_ELEMENTS);
    for (const xAOD::Electron* el : *electrons) {
      if (accept(*el)) selElectrons.push_back(el);
    }
    ConstDataVector<xAOD::PhotonContainer> selPhotons(SG::VIEW_ELEMENTS);
    for (const xAOD::Photon* ph : *photons) {
      if (accept(*ph)) selPhotons.push_back(ph);
    }
    ConstDataVector<xAOD::TauJetContainer> selTaus(SG::VIEW_ELEMENTS);
    for (const xAOD::TauJet* tau : *taus) {
      if (accept(*tau)) selTaus.push_back(tau);
    }
    ConstDataVector<xAOD::MuonContainer> selMuons(SG::VIEW_ELEMENTS);
    for (const xAOD::Muon* mu : *muons) {
      if (accept(*mu)) selMuons.push_back(mu);
    }

    // Rebuild the MET
    // The METMaker applies the overlap removal and, for the jets, the JVT.
    xAOD::MissingETAuxContainer metAux;
    xAOD::MissingETContainer met;
    met.setStore(&metAux);
    xAOD::MissingETAssociationHelper metHelper(metMap.cptr());

    ATH_CHECK(m_metmaker->rebuildMET("RefEle", xAOD::Type::Electron, &met, selElectrons.asDataVector(), metHelper));
    ATH_CHECK(m_metmaker->rebuildMET("RefGamma", xAOD::Type::Photon, &met, selPhotons.asDataVector(), metHelper));
    ATH_CHECK(m_metmaker->rebuildMET("RefTau", xAOD::Type::Tau, &met, selTaus.asDataVector(), metHelper));
    ATH_CHECK(m_metmaker->rebuildMET("RefMuons", xAOD::Type::Muon, &met, selMuons.asDataVector(), metHelper));
    ATH_CHECK(m_metmaker->rebuildJetMET("RefJet", "SoftClus", "PVSoftTrk", &met, jets.cptr(), coreMet.cptr(), metHelper, true));
    ATH_CHECK(buildFinalMET(met));

    // Jets after JVT but without overlap removal, for the jet differences
    std::vector<const xAOD::Jet*> jetsNoOR;
    ATH_CHECK(selectJetsWithoutOR(*metMap, *jets, *coreMet, jetsNoOR));

    // Fill histograms
    fillTerms(met, weight);
    fillCorrelations(met, weight);
    fillSignificance(met, weight);
    fillDeltaPhi(met, *jets, *muons, *electrons, weight);

    fillDifference(met, "RefEle", selElectrons, weight);
    fillDifference(met, "RefGamma", selPhotons, weight);
    fillDifference(met, "RefTau", selTaus, weight);
    fillDifference(met, "RefMuons", selMuons, weight);
    fillDifference(met, "RefJet", jetsNoOR, weight);

    fillKinematics<xAOD::Electron>(met, "RefEle", weight);
    fillKinematics<xAOD::Photon>(met, "RefGamma", weight);
    fillKinematics<xAOD::TauJet>(met, "RefTau", weight);
    fillKinematics<xAOD::Muon>(met, "RefMuons", weight);
    fillKinematics<xAOD::Jet>(met, "RefJet", weight);

    if (m_isMC) {
      SG::ReadHandle<xAOD::MissingETContainer> truthMet(m_truthMetKey, ctx);
      ATH_CHECK(truthMet.isValid());
      const xAOD::MissingET* nonInt = (*truthMet)["NonInt"];
      if (!nonInt) {
        ATH_MSG_ERROR(m_truthMetKey.key() << " is missing the NonInt term");
        return StatusCode::FAILURE;
      }
      fillResiduals(met, *nonInt, weight);
    }

    if (m_isEMTopo) {
      ATH_CHECK(fillCaloMET(*metMap, *coreMet, weight));
    }

    return StatusCode::SUCCESS;
  }


  // ======================== MET building helpers ===========================

  StatusCode PhysValMETGM::buildFinalMET(xAOD::MissingETContainer& met) const
  {
    for (const char* term : {"RefEle", "RefGamma", "RefTau", "RefMuons", "RefJet"}) {
      if (!met[term]) {
        ATH_MSG_ERROR("MET term " << term << " was not built");
        return StatusCode::FAILURE;
      }
    }

    using Signal = MissingETBase::Source::Signal;
    using bitmask_t = MissingETBase::Types::bitmask_t;

    bitmask_t trkSource = static_cast<bitmask_t>(Signal::Track);
    if (const xAOD::MissingET* soft = met["PVSoftTrk"]) trkSource = soft->source();
    ATH_CHECK(met::buildMETSum(finalTrk, &met, trkSource));

    bitmask_t clusSource = static_cast<bitmask_t>(m_isEMTopo ? Signal::EMTopo : Signal::UnknownSignal);
    if (const xAOD::MissingET* soft = met["SoftClus"]) clusSource = soft->source();
    ATH_CHECK(met::buildMETSum(finalClus, &met, clusSource));

    return StatusCode::SUCCESS;
  }


  // For difference histograms we need the jets to have JVT applied without OR.
  // To do this a jets will be fed into a new METMaker with no other particles.
  // This will apply JVT without considering OR with other particles.
  StatusCode PhysValMETGM::selectJetsWithoutOR(const xAOD::MissingETAssociationMap& metMap,
                                               const xAOD::JetContainer& jets,
                                               const xAOD::MissingETContainer& coreMet,
                                               std::vector<const xAOD::Jet*>& selected) const
  {
    xAOD::MissingETAuxContainer metAux;
    xAOD::MissingETContainer met;
    met.setStore(&metAux);
    xAOD::MissingETAssociationHelper metHelper(&metMap);
    //METMaker needs a muon term for the rebuildJetMET. Since we want this to only have jets, we produce an empty muon container
    ConstDataVector<xAOD::MuonContainer> noMuons(SG::VIEW_ELEMENTS);

    ATH_CHECK(m_metmaker->rebuildMET("RefMuons", xAOD::Type::Muon, &met, noMuons.asDataVector(), metHelper));
    ATH_CHECK(m_metmaker->rebuildJetMET("RefJet", "SoftClus", "PVSoftTrk", &met, &jets, &coreMet, metHelper, true));

    if (const xAOD::MissingET* refJet = met["RefJet"]) {
      selected = met::getMETElements<xAOD::Jet>(*refJet);
    } else {
      ATH_MSG_WARNING("RefJet is missing in the jet only MET");
    }
    return StatusCode::SUCCESS;
  }


  // ============================ Fill helpers ===============================

  // <term>_{met,x,y,phi,sum}
  void PhysValMETGM::fillTerms(const xAOD::MissingETContainer& met, float eventWeight) const
  {
    auto weight = Monitored::Scalar<float>("weight", eventWeight);

    auto fill = [&](const std::string& name) {
      const xAOD::MissingET* term = met[name];
      if (!term) return;
      auto et  = Monitored::Scalar<double>(name + "_met", term->met() * toGeV);
      auto ex  = Monitored::Scalar<double>(name + "_x", term->mpx() * toGeV);
      auto ey  = Monitored::Scalar<double>(name + "_y", term->mpy() * toGeV);
      auto phi = Monitored::Scalar<double>(name + "_phi", term->phi());
      auto sum = Monitored::Scalar<double>(name + "_sum", term->sumet() * toGeV);
      auto mon = Monitored::Group(m_monTool, weight, et, ex, ey, phi, sum);
    };

    for (const std::string& name : inputTerms) fill(name);
    fill(finalTrk);
    fill(finalClus);
  }


  // <term>_corr vs. {FinalTrk,FinalClus}_corr. Separate variable names, as
  // the _met variables would also fill the 1D histograms of fillTerms again.
  void PhysValMETGM::fillCorrelations(const xAOD::MissingETContainer& met, float eventWeight) const
  {
    auto weight = Monitored::Scalar<float>("weight", eventWeight);
    auto trk = Monitored::Scalar<double>(finalTrk + "_corr", met[finalTrk]->met() * toGeV);
    auto clus = Monitored::Scalar<double>(finalClus + "_corr", met[finalClus]->met() * toGeV);

    // Which term is paired with which final MET is decided in python
    for (const std::string& name : inputTerms) {
      const xAOD::MissingET* term = met[name];
      if (!term) continue;
      auto et = Monitored::Scalar<double>(name + "_corr", term->met() * toGeV);
      auto mon = Monitored::Group(m_monTool, weight, et, trk, clus);
    }
  }


  // {FinalTrk,FinalClus}_dPhi_{leadJet,subleadJet,leadLep}
  void PhysValMETGM::fillDeltaPhi(const xAOD::MissingETContainer& met, const xAOD::JetContainer& jets,
                                  const xAOD::MuonContainer& muons, const xAOD::ElectronContainer& electrons,
                                  float eventWeight) const
  {
    double leadPt = 0., subleadPt = 0., leadPhi = 0., subleadPhi = 0.;
    for (const xAOD::Jet* jet : jets) {
      if (jet->pt() > leadPt) {
        subleadPt = leadPt;
        subleadPhi = leadPhi;
        leadPt = jet->pt();
        leadPhi = jet->phi();
      } else if (jet->pt() > subleadPt) {
        subleadPt = jet->pt();
        subleadPhi = jet->phi();
      }
    }

    // As in PhysValMET: all muons and electrons, before any selection
    double lepPt = 0., lepPhi = 0.;
    auto findLeading = [&](const auto& leptons) {
      for (const auto* lep : leptons) {
        if (lep->pt() > lepPt) {
          lepPt = lep->pt();
          lepPhi = lep->phi();
        }
      }
    };
    findLeading(muons);
    findLeading(electrons);

    auto weight = Monitored::Scalar<float>("weight", eventWeight);
    for (const std::string& name : {finalTrk, finalClus}) {
      const double metPhi = met[name]->phi();
      auto absDPhi = [metPhi](double phi) { return std::abs(P4Helpers::deltaPhi(metPhi, phi)); };
      auto lead    = Monitored::Scalar<double>(name + "_dPhi_leadJet", absDPhi(leadPhi));
      auto sublead = Monitored::Scalar<double>(name + "_dPhi_subleadJet", absDPhi(subleadPhi));
      auto lep     = Monitored::Scalar<double>(name + "_dPhi_leadLep", absDPhi(lepPhi));
      auto mon = Monitored::Group(m_monTool, weight, lead, sublead, lep);
    }
  }


  // {FinalTrk,FinalClus}_significance
  void PhysValMETGM::fillSignificance(const xAOD::MissingETContainer& met, float eventWeight) const
  {
    auto weight = Monitored::Scalar<float>("weight", eventWeight);

    for (const std::string& name : {finalTrk, finalClus}) {
      const xAOD::MissingET* term = met[name];
      const double sumet = term->sumet();
      // > 0 and not >= 0 as in PhysValMET, to avoid filling 0/0
      if (!std::isfinite(sumet) || sumet <= 0.) continue;
      // MET / sqrt(sumet) in sqrt(GeV), from inputs in MeV
      auto sig = Monitored::Scalar<double>(name + "_significance", term->met() / std::sqrt(sumet * 1000.));
      auto mon = Monitored::Group(m_monTool, weight, sig);
    }
  }


  // {FinalTrk,FinalClus}_residual_{x,y}: reconstructed minus true MET
  void PhysValMETGM::fillResiduals(const xAOD::MissingETContainer& met, const xAOD::MissingET& truth,
                                   float eventWeight) const
  {
    auto weight = Monitored::Scalar<float>("weight", eventWeight);

    for (const std::string& name : {finalTrk, finalClus}) {
      const xAOD::MissingET* term = met[name];
      auto dx = Monitored::Scalar<double>(name + "_residual_x", (term->mpx() - truth.mpx()) * toGeV);
      auto dy = Monitored::Scalar<double>(name + "_residual_y", (term->mpy() - truth.mpy()) * toGeV);
      auto mon = Monitored::Group(m_monTool, weight, dx, dy);
    }
  }


  // MET term (after overlap removal) minus the plain sum of the objects given to the METMaker (before overlap removal)
  template <class Container>
  void PhysValMETGM::fillDifference(const xAOD::MissingETContainer& met, const std::string& name,
                                    const Container& inputs, float eventWeight) const
  {
    const xAOD::MissingET* term = met[name];
    if (inputs.empty() && !(term->sumet() > 0)) return;

    const auto [inputP4, inputSumPt] = calculateParticleSums(inputs);
    xAOD::IParticle::FourMom_t termP4;
    termP4.SetPxPyPzE(-term->mpx(), -term->mpy(), 0, term->met());

    auto weight = Monitored::Scalar<float>("weight", eventWeight);
    auto pt  = Monitored::Scalar<double>(name + "_diff_pt", (termP4.Pt() - inputP4.Pt()) * toGeV);
    auto px  = Monitored::Scalar<double>(name + "_diff_x", (termP4.Px() - inputP4.Px()) * toGeV);
    auto py  = Monitored::Scalar<double>(name + "_diff_y", (termP4.Py() - inputP4.Py()) * toGeV);
    auto phi = Monitored::Scalar<double>(name + "_diff_phi", inputP4.DeltaPhi(termP4));
    auto sum = Monitored::Scalar<double>(name + "_diff_sum", (term->sumet() - inputSumPt) * toGeV);
    auto mon = Monitored::Group(m_monTool, weight, pt, px, py, phi, sum);
  }


  // Kinematic histograms for the objects entering the MET terms
  template <class Particle>
  void PhysValMETGM::fillKinematics(const xAOD::MissingETContainer& met, const std::string& name,
                                    float eventWeight) const
  {
    const std::vector<const Particle*> particles = met::getMETElements<Particle>(*met[name]);

    {
      // The weight needs the same length as the plotted variables
      auto weight = Monitored::Collection("weight", particles, [eventWeight](const Particle*) { return double(eventWeight); });
      auto pt  = Monitored::Collection(name + "_obj_pt", particles, [](const Particle* p) { return p->pt() * toGeV; });
      auto eta = Monitored::Collection(name + "_obj_eta", particles, [](const Particle* p) { return p->eta(); });
      auto phi = Monitored::Collection(name + "_obj_phi", particles, [](const Particle* p) { return p->phi(); });
      auto mon = Monitored::Group(m_monTool, weight, pt, eta, phi);
    }
    {
      auto weight = Monitored::Scalar<float>("weight", eventWeight);
      auto n = Monitored::Scalar<int>(name + "_obj_n", static_cast<int>(particles.size()));
      auto mon = Monitored::Group(m_monTool, weight, n);
    }
  }


  // Calo_{met,x,y,phi,sum}: CST MET without any hard objects, i.e. only the
  // cluster soft term. Only filled for EMTopo jets, as in PhysValMET.
  StatusCode PhysValMETGM::fillCaloMET(const xAOD::MissingETAssociationMap& metMap,
                                       const xAOD::MissingETContainer& coreMet, float eventWeight) const
  {
    xAOD::MissingETAuxContainer metAux;
    xAOD::MissingETContainer met;
    met.setStore(&metAux);
    xAOD::MissingETAssociationHelper metHelper(&metMap);
    ConstDataVector<xAOD::JetContainer> noJets(SG::VIEW_ELEMENTS);

    ATH_CHECK(m_metmaker->rebuildJetMET("RefJet", "SoftClus", "PVSoftTrk", &met, noJets.asDataVector(), &coreMet, metHelper, true));

    using bitmask_t = MissingETBase::Types::bitmask_t;
    bitmask_t source = static_cast<bitmask_t>(MissingETBase::Source::Signal::EMTopo);
    if (const xAOD::MissingET* soft = met["SoftClus"]) source = soft->source();
    ATH_CHECK(met::buildMETSum(finalClus, &met, source));

    if (const xAOD::MissingET* calo = met[finalClus]) {
      auto weight = Monitored::Scalar<float>("weight", eventWeight);
      auto et  = Monitored::Scalar<double>("Calo_met", calo->met() * toGeV);
      auto ex  = Monitored::Scalar<double>("Calo_x", calo->mpx() * toGeV);
      auto ey  = Monitored::Scalar<double>("Calo_y", calo->mpy() * toGeV);
      auto phi = Monitored::Scalar<double>("Calo_phi", calo->phi());
      auto sum = Monitored::Scalar<double>("Calo_sum", calo->sumet() * toGeV);
      auto mon = Monitored::Group(m_monTool, weight, et, ex, ey, phi, sum);
    }
    return StatusCode::SUCCESS;
  }


  // =========================== Object selection ============================

  bool PhysValMETGM::accept(const xAOD::Muon& mu) const
  {
    if (mu.pt() < 2.5e3 || mu.pt() / std::cosh(mu.eta()) < 4e3) return false;
    return static_cast<bool>(m_muonSelTool->accept(mu));
  }

  bool PhysValMETGM::accept(const xAOD::Electron& el) const
  {
    if (std::abs(el.eta()) > 2.47 || el.pt() < 10e3) return false;
    return static_cast<bool>(m_elecSelLHTool->accept(&el));
  }

  bool PhysValMETGM::accept(const xAOD::Photon& ph) const
  {
    if (!(ph.author() & 20) || std::abs(ph.eta()) > 2.47 || ph.pt() < 10e3) return false;
    return static_cast<bool>(m_photonSelIsEMTool->accept(&ph));
  }

  bool PhysValMETGM::accept(const xAOD::TauJet& tau) const
  {
    return static_cast<bool>(m_tauSelTool->accept(tau));
  }

}
