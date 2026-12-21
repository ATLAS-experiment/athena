/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValMETGM.h"

#include "AthContainers/ConstDataVector.h"
#include "AthenaMonitoringKernel/Monitored.h"
#include "METUtilities/METHelpers.h"
#include "PATCore/AcceptData.h"
#include "xAODMissingET/MissingETAssociationHelper.h"
#include "xAODMissingET/MissingETAuxContainer.h"

#include <array>
#include <cmath>
#include <string>


namespace {

  constexpr double toGeV = 1e-3;

  // Term names. They are also the prefix of the monitored variable names, so
  // they have to agree with the lists in the python configuration.
  const std::array<std::string, 7> inputTerms = {
    "RefEle", "RefGamma", "RefTau", "RefMuons", "RefJet", "SoftClus", "PVSoftTrk"};
  const std::string finalTrk = "FinalTrk";
  const std::string finalClus = "FinalClus";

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

    // Fill histograms
    fillTerms(met, weight);
    fillSignificance(met, weight);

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

    const bool isEMTopo = m_jetColl.key() == "AntiKt4EMTopoJets";
    bitmask_t clusSource = static_cast<bitmask_t>(isEMTopo ? Signal::EMTopo : Signal::UnknownSignal);
    if (const xAOD::MissingET* soft = met["SoftClus"]) clusSource = soft->source();
    ATH_CHECK(met::buildMETSum(finalClus, &met, clusSource));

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
