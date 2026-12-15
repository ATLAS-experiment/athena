/*
Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Header include
#include "MuSAVtxFitter/MuSAVtxFitter.h"
#include "MuSAVtxFitter/MuSAVtxFitterTool.h"
#include "xAODTracking/VertexAuxContainer.h"
#include "xAODTracking/TrackParticleAuxContainer.h"
#include "StoreGate/WriteDecorHandle.h"
#include "VrtSecInclusive/Constants.h"
#include "GaudiKernel/SystemOfUnits.h"

#include <algorithm>
#include <array>
#include <charconv>

namespace {
  // trigger muons closer than this are the same object stored in both HLT containers
  constexpr double s_sameTrigMuonDR = 0.005;
  // accessors for vertex links
  const SG::Accessor<std::vector<ElementLink<xAOD::TrackParticleContainer>>> acc_MSTPLinks("MuSAVtx_MSTPLinks");
  const SG::Accessor<std::vector<ElementLink<xAOD::MuonContainer>>> acc_MuonLinks("MuSAVtx_MuonLinks");
  const SG::Accessor<ElementLink<xAOD::MuonContainer>> acc_MuonLink("MuSATrk_MuonLink");
  const SG::Accessor<ElementLink<xAOD::TrackParticleContainer>> acc_MSTPLink("MuSATrk_MSTPLink");
  // accessors for vertex properties
  const SG::Accessor<float> vtx_pxAcc("vtx_px");
  const SG::Accessor<float> vtx_pyAcc("vtx_py");
  const SG::Accessor<float> vtx_pzAcc("vtx_pz");
  const SG::Accessor<float> vtx_massAcc("vtx_mass");
  const SG::Accessor<float> vtx_chargeAcc("vtx_charge");
  const SG::Accessor<float> minOpAngAcc("minOpAng");
  const SG::Accessor<float> chi2_coreAcc("chi2_core");
  const SG::Accessor<float> ndof_coreAcc("ndof_core");
  const SG::Accessor<float> chi2_assocAcc("chi2_assoc");
  const SG::Accessor<float> ndof_assocAcc("ndof_assoc");
  const SG::Accessor<float> massAcc("mass");
  const SG::Accessor<float> mass_eAcc("mass_e");
  const SG::Accessor<float> mass_selectedTracksAcc("mass_selectedTracks");
  const SG::Accessor<int>   num_trksAcc("num_trks");
  const SG::Accessor<int>   num_selectedTracksAcc("num_selectedTracks");
  const SG::Accessor<int>   num_associatedTracksAcc("num_associatedTracks");
  const SG::Accessor<float> dCloseVrtAcc("dCloseVrt");
  // accessors for track parameters wrt vertex (coordinate transformation only)
  const SG::Accessor<float> qOverP_wrtSVAcc("qOverP_wrtSV");
  const SG::Accessor<float> theta_wrtSVAcc("theta_wrtSV");
  const SG::Accessor<float> p_wrtSVAcc("p_wrtSV");
  const SG::Accessor<float> pt_wrtSVAcc("pt_wrtSV");
  const SG::Accessor<float> eta_wrtSVAcc("eta_wrtSV");
  const SG::Accessor<float> phi_wrtSVAcc("phi_wrtSV");
  const SG::Accessor<float> d0_wrtSVAcc("d0_wrtSV");
  const SG::Accessor<float> z0_wrtSVAcc("z0_wrtSV");
  const SG::Accessor<float> sqrd0Err_wrtSVAcc("sqrd0Err_wrtSV");
  const SG::Accessor<float> sqrz0Err_wrtSVAcc("sqrz0Err_wrtSV");
  const SG::Accessor<float> sqrQoPErr_wrtSVAcc("sqrQoPErr_wrtSV");
  // accessors for refit track parameters from VKalVrt (proper refit accounting for magnetic field)
  const SG::Accessor<float> phi_refitAcc("phi_refit");
  const SG::Accessor<float> theta_refitAcc("theta_refit");
  const SG::Accessor<float> qOverP_refitAcc("qOverP_refit");
  const SG::Accessor<float> p_refitAcc("p_refit");
  const SG::Accessor<float> pt_refitAcc("pt_refit");
  const SG::Accessor<float> eta_refitAcc("eta_refit");
}

namespace Rec {

MuSAVtxFitter::~MuSAVtxFitter() = default;

StatusCode MuSAVtxFitter::initialize()
{
    ATH_CHECK( m_muonContainer.initialize() );
    ATH_CHECK( m_MSTPContainer.initialize() );
    ATH_CHECK( m_eventInfo.initialize() );
    ATH_CHECK( m_MuSAVertices.initialize() );
    ATH_CHECK( m_MuSAExtrapolatedTracks.initialize() );

    ATH_CHECK( m_MuSAVtxFitterTool.retrieve() );
    ATH_MSG_DEBUG("Retrieved tool " << m_MuSAVtxFitterTool);

    ATH_CHECK( m_trackToVertexTool.retrieve() );
    ATH_MSG_DEBUG("Retrieved tool " << m_trackToVertexTool);

    const bool run3Matching = !m_trigDecTool.empty() && !m_triggerChains.empty();
    ATH_CHECK( m_matchTool.retrieve(DisableTool{m_triggerChains.empty() || run3Matching}) );
    if (run3Matching) ATH_CHECK( m_trigDecTool.retrieve() );
    ATH_CHECK( m_roiTrigMuonKey.initialize(run3Matching) );
    ATH_CHECK( m_fsTrigMuonKey.initialize(run3Matching) );
    if (run3Matching) {
        for (const std::string& chain : m_triggerChains) {
            // thresholds in GeV from the leg names, e.g. HLT_mu20_msonly_..._mu6noL1_...
            const size_t first = chain.find("_mu");
            const size_t noL1Tag = chain.find("noL1");
            const size_t noL1 = chain.rfind("_mu", noL1Tag);
            std::array<double, 2> thresholds{};
            const char* end = chain.data() + chain.size();
            if (first == std::string::npos || noL1Tag == std::string::npos || noL1 == std::string::npos ||
                std::from_chars(chain.data() + first + 3, end, thresholds[0]).ec != std::errc{} ||
                std::from_chars(chain.data() + noL1 + 3, end, thresholds[1]).ec != std::errc{}) {
                ATH_MSG_ERROR("Cannot read the pT thresholds from chain " << chain);
                return StatusCode::FAILURE;
            }
            // slightly below nominal to keep muons at the turn-on of the online selection
            const double unit = m_trigPtScale * Gaudi::Units::GeV;
            m_trigPtThresholds.push_back({thresholds[0] * unit, thresholds[1] * unit});
        }
    }
    for (const std::string& chain : m_triggerChains) {
        std::string name = "trigMatched_" + chain;
        std::ranges::replace(name, '-', '_'); // not allowed in aux variable names
        m_trigMatchAccessors.emplace_back(name);
    }

    ATH_MSG_DEBUG("Initialization successful");

    return StatusCode::SUCCESS;

}

char MuSAVtxFitter::matchRun3(const std::array<const xAOD::IParticle*, 2>& muons, size_t iChain,
                              const xAOD::MuonContainer& roiMuons, const xAOD::MuonContainer& fsMuons) const
{
    if (!m_trigDecTool->isPassed(m_triggerChains[iChain])) return 0;

    const auto [firstPt, noL1Pt] = m_trigPtThresholds[iChain];
    auto matches = [this](const xAOD::IParticle& muon, const xAOD::Muon& trigMuon, double minPt) {
        return trigMuon.pt() > minPt && muon.p4().DeltaR(trigMuon.p4()) < m_triggerMatchDR;
    };
    std::array<std::vector<const xAOD::Muon*>, 2> firstLeg, noL1Leg;
    for (size_t i = 0; i < muons.size(); ++i) {
        for (const xAOD::Muon* m : roiMuons) {
            if (matches(*muons[i], *m, firstPt)) firstLeg[i].push_back(m);
        }
        for (const xAOD::Muon* m : fsMuons) {
            if (matches(*muons[i], *m, noL1Pt)) noL1Leg[i].push_back(m);
        }
    }
    char mask = 0;
    for (size_t i = 0; i < muons.size(); ++i) {
        if (!firstLeg[i].empty() || !noL1Leg[i].empty()) mask |= (1 << i);
    }
    // pair: one muon on the first leg, the other on the noL1 leg, matched to different trigger muons
    auto distinct = [](const xAOD::Muon* a, const xAOD::Muon* b) { return a->p4().DeltaR(b->p4()) > s_sameTrigMuonDR; };
    for (size_t i = 0; i < muons.size(); ++i) {
        for (const xAOD::Muon* first : firstLeg[i]) {
            if (std::ranges::any_of(noL1Leg[1 - i], [&](const xAOD::Muon* second) { return distinct(first, second); })) {
                return mask | 4;
            }
        }
    }
    return mask;
}

StatusCode MuSAVtxFitter::fillCollections(std::vector<MuSAVtxFitterTool::WrkVrt>& workVerticesContainer,
                                     xAOD::VertexContainer* MuSAVtxContainer,
                                     xAOD::TrackParticleContainer* MuSAExtrapolatedTracksContainer,
                                     const xAOD::MuonContainer& muonContainer,
                                     const xAOD::TrackParticleContainer& MSTPContainer,
                                     const EventContext& ctx) const
{
    ATH_MSG_DEBUG("MuSAVtxFitter::fillCollections");
    const xAOD::MuonContainer* roiTrigMuons{nullptr};
    const xAOD::MuonContainer* fsTrigMuons{nullptr};
    if (!m_roiTrigMuonKey.empty()) {
        SG::ReadHandle<xAOD::MuonContainer> roiHandle(m_roiTrigMuonKey, ctx);
        SG::ReadHandle<xAOD::MuonContainer> fsHandle(m_fsTrigMuonKey, ctx);
        ATH_CHECK( roiHandle.isValid() );
        ATH_CHECK( fsHandle.isValid() );
        roiTrigMuons = roiHandle.cptr();
        fsTrigMuons = fsHandle.cptr();
    }
    for (const auto& workVertex : workVerticesContainer) {

        xAOD::Vertex* MuSAVertex = new xAOD::Vertex();
        MuSAVtxContainer->emplace_back(MuSAVertex);

        // Place the new extrapolated tracks in the new container (we need the index for bookkeeping)
        for (size_t i = 0; i < workVertex.newExtrapolatedTracks.size(); i++) {

            // copy transfers ownership of the shared_ptr in wrkvrt to container
            xAOD::TrackParticle*  containerTrack  =  MuSAExtrapolatedTracksContainer->push_back(new xAOD::TrackParticle());
            *containerTrack=*workVertex.newExtrapolatedTracks[i];

            // Link the new tracks to the vertex
            ElementLink<xAOD::TrackParticleContainer> link_trk(*MuSAExtrapolatedTracksContainer, MuSAExtrapolatedTracksContainer->size() - 1, ctx);
            MuSAVertex->addTrackAtVertex(link_trk, 1.0);

            //Also link the extrapolated tracks and vertices to their original muons -- extrapolated tracks and their muons should have the same index in workVertex

            bool muonLinkSuccess = false;
            bool MSTPLinkSuccess = false;

            ElementLink<xAOD::MuonContainer> link_muon;
            ElementLink<xAOD::TrackParticleContainer> link_MSTP;
            muonLinkSuccess = link_muon.toContainedElement(muonContainer, workVertex.muonCandidates[i], ctx);

            const xAOD::Muon* muon = muonContainer[link_muon.index()];
            const xAOD::TrackParticle* MSTP = muon->trackParticle(xAOD::Muon::MuonSpectrometerTrackParticle);
            if (MSTP) {
                MSTPLinkSuccess = link_MSTP.toContainedElement(MSTPContainer, MSTP, ctx);
            }

            // Check that links are valid
            if (!MSTPLinkSuccess) {
                ATH_MSG_WARNING("Failed to link MSTP!");
            } else {
                acc_MSTPLink(*containerTrack) = link_MSTP;
                auto& mstpLinks = acc_MSTPLinks(*MuSAVertex);
                mstpLinks.push_back(link_MSTP);
            }

            if (!muonLinkSuccess) {
                ATH_MSG_WARNING("Failed to link muon!");
            } else {
                acc_MuonLink(*containerTrack) = link_muon;
                auto& muonLinks = acc_MuonLinks(*MuSAVertex);
                muonLinks.push_back(link_muon);
            }
        }

        if (!m_triggerChains.empty()) {
            // match with the extrapolated MS track, the offline direction of combined muons can be pulled off by the ID track
            std::array<const xAOD::IParticle*, 2> probes{};
            for (size_t i = 0; i < probes.size(); ++i) {
                const xAOD::Muon* muon = workVertex.muonCandidates[i];
                const xAOD::TrackParticle* meTrk = muon->trackParticle(xAOD::Muon::ExtrapolatedMuonSpectrometerTrackParticle);
                probes[i] = meTrk ? static_cast<const xAOD::IParticle*>(meTrk) : muon;
            }
            // the Run 2 matching tool needs muon objects, the Run 3 matching only uses the kinematics
            std::array<xAOD::Muon, 2> msMuons;
            if (!roiTrigMuons) {
                for (size_t i = 0; i < msMuons.size(); ++i) {
                    msMuons[i].makePrivateStore();
                    msMuons[i].setP4(probes[i]->pt(), probes[i]->eta(), probes[i]->phi());
                }
            }
            for (size_t iChain = 0; iChain < m_triggerChains.size(); ++iChain) {
                const std::string& chain = m_triggerChains[iChain];
                if (roiTrigMuons) {
                    m_trigMatchAccessors[iChain](*MuSAVertex) = matchRun3(probes, iChain, *roiTrigMuons, *fsTrigMuons);
                    continue;
                }
                const xAOD::Muon* mu1 = &msMuons[0];
                const xAOD::Muon* mu2 = &msMuons[1];
                char mask = 0;
                if (m_matchTool->match(*mu1, chain, m_triggerMatchDR)) mask |= 1;
                if (m_matchTool->match(*mu2, chain, m_triggerMatchDR)) mask |= 2;
                // the pair needs two different trigger muons, only possible if both match on their own
                if (mask == 3 && m_matchTool->match({mu1, mu2}, chain, m_triggerMatchDR)) mask |= 4;
                m_trigMatchAccessors[iChain](*MuSAVertex) = mask;
            }
        }

        MuSAVertex->setPosition(workVertex.pos);
        MuSAVertex->setVertexType(xAOD::VxType::SecVtx);
        MuSAVertex->setFitQuality(workVertex.chi2, 1);
        std::vector<float> fCov(workVertex.cov.cbegin(), workVertex.cov.cend());
        MuSAVertex->setCovariance(fCov);

        vtx_pxAcc(*MuSAVertex) = workVertex.mom.Px();
        vtx_pyAcc(*MuSAVertex) = workVertex.mom.Py();
        vtx_pzAcc(*MuSAVertex) = workVertex.mom.Pz();

        vtx_massAcc(*MuSAVertex) = workVertex.mom.M();
        vtx_chargeAcc(*MuSAVertex) = workVertex.charge;

        minOpAngAcc(*MuSAVertex) = workVertex.minOpAng;

        chi2_coreAcc(*MuSAVertex) = workVertex.chi2Core;
        ndof_coreAcc(*MuSAVertex) = 1;
        chi2_assocAcc(*MuSAVertex) = workVertex.chi2;
        ndof_assocAcc(*MuSAVertex) = workVertex.ndof();

        TLorentzVector sumP4_muon;
        TLorentzVector sumP4_electron;
        TLorentzVector sumP4_selected;

        constexpr double muonMass = 105.658; // Muon mass in MeV

        for (size_t i = 0; i < workVertex.newExtrapolatedTracks.size(); i++) {
            const xAOD::TrackParticle* track = workVertex.newExtrapolatedTracks[i].get();
            double pt_wrtSV = track->pt();
            double eta_wrtSV = track->eta();
            double phi_wrtSV = track->phi();

            TLorentzVector p4wrtSV_muon;
            TLorentzVector p4wrtSV_electron;

            p4wrtSV_muon.SetPtEtaPhiM(pt_wrtSV, eta_wrtSV, phi_wrtSV, muonMass);
            p4wrtSV_electron.SetPtEtaPhiM(pt_wrtSV, eta_wrtSV, phi_wrtSV, VKalVrtAthena::PhysConsts::mass_electron);

            sumP4_muon += p4wrtSV_muon;
            sumP4_electron += p4wrtSV_electron;
            sumP4_selected += p4wrtSV_muon;

            size_t trackIndex = MuSAVertex->trackParticleLinks()[i].index();
            xAOD::TrackParticle* containerTrack = MuSAExtrapolatedTracksContainer->at(trackIndex);

            std::unique_ptr<Trk::Perigee> sv_perigee = m_trackToVertexTool->perigeeAtVertex(ctx, *containerTrack, workVertex.pos);
            if (!sv_perigee) {
                ATH_MSG_WARNING("Failed in obtaining the SV perigee for track!");
                continue;
            }

            double qOverP_wrtSV = sv_perigee->parameters()[Trk::qOverP];
            double theta_wrtSV = sv_perigee->parameters()[Trk::theta];
            double p_wrtSV = 1.0 / std::abs(qOverP_wrtSV);
            pt_wrtSV = p_wrtSV * sin(theta_wrtSV);
            eta_wrtSV = -log(tan(theta_wrtSV / 2.0));
            phi_wrtSV = sv_perigee->parameters()[Trk::phi];
            double d0_wrtSV = sv_perigee->parameters()[Trk::d0];
            double z0_wrtSV = sv_perigee->parameters()[Trk::z0];
            double sqrd0Err_wrtSV = (*sv_perigee->covariance())(Trk::d0, Trk::d0);
            double sqrz0Err_wrtSV = (*sv_perigee->covariance())(Trk::z0, Trk::z0);
            double sqrQoPErr_wrtSV = (*sv_perigee->covariance())(Trk::qOverP, Trk::qOverP);

            qOverP_wrtSVAcc(*containerTrack) = qOverP_wrtSV;
            theta_wrtSVAcc(*containerTrack) = theta_wrtSV;
            p_wrtSVAcc(*containerTrack) = p_wrtSV;
            pt_wrtSVAcc(*containerTrack) = pt_wrtSV;
            eta_wrtSVAcc(*containerTrack) = eta_wrtSV;
            phi_wrtSVAcc(*containerTrack) = phi_wrtSV;
            d0_wrtSVAcc(*containerTrack) = d0_wrtSV;
            z0_wrtSVAcc(*containerTrack) = z0_wrtSV;
            sqrd0Err_wrtSVAcc(*containerTrack) = sqrd0Err_wrtSV;
            sqrz0Err_wrtSVAcc(*containerTrack) = sqrz0Err_wrtSV;
            sqrQoPErr_wrtSVAcc(*containerTrack) = sqrQoPErr_wrtSV;

            // Save VKalVrt refit track parameters (proper refit accounting for magnetic field)
            // trkAtVrt contains: [0]=phi, [1]=theta, [2]=1/p (with sign)
            if (i < workVertex.trkAtVrt.size() && workVertex.trkAtVrt[i].size() >= 3) {
                double phi_refit = workVertex.trkAtVrt[i][0];
                double theta_refit = workVertex.trkAtVrt[i][1];
                double qOverP_refit = workVertex.trkAtVrt[i][2];
                double p_refit = 1.0 / std::abs(qOverP_refit);
                double pt_refit = p_refit * std::sin(theta_refit);
                double eta_refit = -std::log(std::tan(theta_refit / 2.0));

                phi_refitAcc(*containerTrack) = phi_refit;
                theta_refitAcc(*containerTrack) = theta_refit;
                qOverP_refitAcc(*containerTrack) = qOverP_refit;
                p_refitAcc(*containerTrack) = p_refit;
                pt_refitAcc(*containerTrack) = pt_refit;
                eta_refitAcc(*containerTrack) = eta_refit;
            } else {
                ATH_MSG_WARNING("trkAtVrt not available for track " << i << ", skipping refit parameters");
            }
        }

        massAcc(*MuSAVertex) = sumP4_muon.M();
        mass_eAcc(*MuSAVertex) = sumP4_electron.M();
        mass_selectedTracksAcc(*MuSAVertex) = sumP4_selected.M();
        num_trksAcc(*MuSAVertex) = workVertex.nTracksTotal();
        num_selectedTracksAcc(*MuSAVertex) = workVertex.selectedTrackIndices.size();
        num_associatedTracksAcc(*MuSAVertex) = workVertex.associatedTrackIndices.size();
        dCloseVrtAcc(*MuSAVertex) = workVertex.closestWrkVrtValue;
    }
    return StatusCode::SUCCESS;
}

StatusCode MuSAVtxFitter::execute(const EventContext& ctx) const
{
    SG::ReadHandle muonContainer(m_muonContainer, ctx);
    ATH_CHECK(muonContainer.isValid());

    SG::ReadHandle MSTPContainer(m_MSTPContainer, ctx);
    ATH_CHECK(MSTPContainer.isValid());

    SG::ReadHandle eventInfo(m_eventInfo, ctx);
    ATH_CHECK(eventInfo.isValid());

    SG::WriteHandle MuSAVtxContainer(m_MuSAVertices, ctx);
    ATH_CHECK(MuSAVtxContainer.record(std::make_unique<xAOD::VertexContainer>(), std::make_unique<xAOD::VertexAuxContainer>()));

    SG::WriteHandle MuSAExtrapolatedTracksContainer(m_MuSAExtrapolatedTracks, ctx);
    ATH_CHECK(MuSAExtrapolatedTracksContainer.record(std::make_unique<xAOD::TrackParticleContainer>(), std::make_unique<xAOD::TrackParticleAuxContainer>()));

    std::vector<MuSAVtxFitterTool::WrkVrt> workVerticesContainer;

    // Perform primary MuSA vertex fit
    ATH_CHECK(m_MuSAVtxFitterTool->doMuSAVtxFit(workVerticesContainer, *muonContainer, *eventInfo, ctx));

    // If there's no MuSA vertices to begin with, stop here to avoid wasting CPU cycles
    if (workVerticesContainer.empty()) {
        ATH_MSG_DEBUG("No MuSA vertices found");
        return StatusCode::SUCCESS;
    }

    // Perform user-configurable post-fit selections
    ATH_CHECK(m_MuSAVtxFitterTool->doPostFitSelections(workVerticesContainer));

    // If there's no MuSA vertices remaining, stop here to again avoid wasting CPU cycles
    if (workVerticesContainer.empty()) {
        ATH_MSG_DEBUG("No MuSA vertices found after post-fit selection!");
        return StatusCode::SUCCESS;
    }

    // Perform "ambiguity resolution" to prevent re-used SA muons in events with more than one MuSA vtx
    ATH_CHECK(m_MuSAVtxFitterTool->selectBestVertices(workVerticesContainer));

    // Again avoiding wasting CPU cycles if no MuSA vertices remain
    if (workVerticesContainer.empty()) {
        ATH_MSG_DEBUG("No MuSA vertices found after best overlap selection!");
        return StatusCode::SUCCESS;
    } else {
        ATH_MSG_DEBUG("Found " << workVerticesContainer.size() << " MuSA vertices");
    }

    ATH_CHECK(fillCollections(workVerticesContainer, MuSAVtxContainer.ptr(), MuSAExtrapolatedTracksContainer.ptr(), *muonContainer, *MSTPContainer, ctx));
    ATH_MSG_DEBUG("Saved MuSA collections!");

    return StatusCode::SUCCESS;
}
}
