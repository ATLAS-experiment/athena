/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValSecVtxGM.h"

#include "AthenaMonitoringKernel/Monitored.h"
#include "AthenaKernel/Units.h"
#include "AthContainers/ConstAccessor.h"
#include "StoreGate/ReadDecorHandle.h"

#include "xAODTracking/TrackParticle.h"
#include "xAODTracking/TrackParticleContainer.h"

StatusCode PhysValSecVtxGM::initialize()
{
   ATH_CHECK(m_monTool.retrieve());

   ATH_CHECK(m_vertexContainerKey.initialize());

   ATH_CHECK(m_trackPartLinksDecorKey.initialize());
   ATH_CHECK(m_chi2DecorKey.initialize());
   ATH_CHECK(m_nDoFDecorKey.initialize());

   return StatusCode::SUCCESS;
}

StatusCode PhysValSecVtxGM::execute(const EventContext& ctx) const
{
  SG::ReadHandle<xAOD::VertexContainer> vertices(m_vertexContainerKey, ctx);

  auto x = Monitored::Collection
    ("x", *vertices, [](const xAOD::Vertex* v){return v->x();});
  auto y = Monitored::Collection
    ("y", *vertices, [](const xAOD::Vertex* v){return v->y();});
  auto z = Monitored::Collection
    ("z", *vertices, [](const xAOD::Vertex* v){return v->z();});
  auto r = Monitored::Collection
    ("r", *vertices, [](const xAOD::Vertex* v){
      TVector3 vtx_pos(v->x(), v->y(), v->z());
      return vtx_pos.Perp();
    });

  SG::ReadDecorHandle<xAOD::VertexContainer, float> chi2Decor(m_chi2DecorKey, ctx);
  SG::ReadDecorHandle<xAOD::VertexContainer, float> nDoFDecor(m_nDoFDecorKey, ctx);

  auto chi2 = Monitored::Collection
    ("chi2", *vertices, [&chi2Decor, &nDoFDecor](const xAOD::Vertex* v)
    {return chi2Decor(*v)/nDoFDecor(*v);});

  std::vector<float> pt_v;
  std::vector<float> eta_v;
  std::vector<float> phi_v;
  std::vector<float> mass_v;
  std::vector<size_t> ntrk_v;
  std::vector<int> charge_v;
  std::vector<float> mind0_v;
  std::vector<float> maxd0_v;

  SG::ReadDecorHandle<xAOD::VertexContainer, xAOD::Vertex::TrackParticleLinks_t>
    trkDecor(m_trackPartLinksDecorKey, ctx);

  xAOD::TrackParticle::ConstAccessor< float > ptAcc( "pt_wrtSV" );
  xAOD::TrackParticle::ConstAccessor< float > etaAcc( "eta_wrtSV" );
  xAOD::TrackParticle::ConstAccessor< float > phiAcc( "phi_wrtSV" );

  for (const auto* v : *vertices) {

    TLorentzVector sumP4(0,0,0,0);
    float minD0 = 1.0 * 1.e4;
    float maxD0 = 0.0;
    int charge = 0;

    const xAOD::Vertex::TrackParticleLinks_t & trkParts = trkDecor(*v);
    ntrk_v.push_back(trkParts.size());

    for (const auto &trklink : trkParts) {
      if (!trklink.isValid()) continue;

      const xAOD::TrackParticle & trk = **trklink;

      double trk_d0 = std::abs(trk.definingParameters()[0]);
      if(trk_d0 < minD0){ minD0 = trk_d0; }
      if(trk_d0 > maxD0){ maxD0 = trk_d0; }

      TLorentzVector trk_P4;
      trk_P4.SetPtEtaPhiM(ptAcc(trk), etaAcc(trk), phiAcc(trk), trk.p4().M());

       sumP4 += trk_P4;
       charge += trk.charge();
    }

    pt_v.push_back(sumP4.Pt() / Athena::Units::GeV);
    eta_v.push_back(sumP4.Eta());
    phi_v.push_back(sumP4.Phi());
    mass_v.push_back(sumP4.M() / Athena::Units::GeV);

    charge_v.push_back(charge);
    mind0_v.push_back(minD0);
    maxd0_v.push_back(maxD0);
  }

  auto pt = Monitored::Collection("pt", pt_v);
  auto eta = Monitored::Collection("eta", eta_v);
  auto phi = Monitored::Collection("phi", phi_v);
  auto m = Monitored::Collection("m", mass_v);

  auto ntrk = Monitored::Collection("ntrk", ntrk_v);
  auto charge = Monitored::Collection("charge", charge_v);
  auto mind0 = Monitored::Collection("mind0", mind0_v);
  auto maxd0 = Monitored::Collection("maxd0", maxd0_v);

  auto mon = Monitored::Group(m_monTool, x, y, z, r, chi2,
			      pt, eta, phi, m,
			      ntrk, charge, mind0, maxd0);

  return StatusCode::SUCCESS;
}
