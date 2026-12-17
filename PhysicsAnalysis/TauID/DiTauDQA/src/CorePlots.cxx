/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CorePlots.h"
#include "AthenaKernel/Units.h"

namespace DiTau{

  CorePlots::CorePlots(PlotBase* pParent, const std::string& sDir, std::string sDiTauJetContainerName):
    PlotBase(pParent, sDir),
    m_sDiTauJetContainerName(std::move(sDiTauJetContainerName))
  {
  }
	
  void CorePlots::initializePlots(){

    pt       = Book1D("pt" , "DiTau pt; DiTau Transverse Momentum [GeV];Entries / 10 GeV",30,50.,350.);
    eta      = Book1D("eta", "DiTau eta; DiTau Pseudo-Rapidity;Entries / 0.2", 26, -2.6, 2.6);
    higheta  = Book1D("higheta", "DiTau eta; DiTau Pseudo-Rapidity;Entries / 0.2", 45, -4.5, 4.5);
    phi      = Book1D("phi", "DiTau phi; DiTau Azimuthal Angle;Entries / 0.2", 32, -3.2, 3.2);
    mass     = Book1D("mass", "DiTau mass; DiTau Mass; Entries / 2", 100,0,200);
    nsubjets = Book1D("nsubjets", "DiTau #subjets; DiTau #subjets; Entries", 10,0,10);
    charge   = Book1D("charge", "DiTau charge; DiTau charge; Entries", 10,-5,5);

    eta_pt  = Book2D("eta_pt","DiTau eta vs pt;DiTau eta; DiTau pt; Entries.0.2/10 GeV",26,-2.6, 2.6,30,50.,350);
    eta_phi = Book2D("eta_phi","DiTau eta vs phi;DiTau eta;DiTau phi;Entries.0.2/0.5",26,-2.6,2.6,32,-3.2,3.2);

    higheta_pt  = Book2D("higheta_pt","DiTau eta vs pt;DiTau eta; DiTau pt; Entries.0.2/10 GeV",45,-4.5,4.5,30,50.,350);
    higheta_phi = Book2D("higheta_phi","DiTau eta vs phi;DiTau eta;DiTau phi;Entries.0.2/0.2",45,-4.5,4.5,32,-3.2,3.2);  

    lead_subjet_pt  = Book1D("lead_subjet_pt", "DiTau leading subjet pt; DiTau Leading Subjet Transverse Momentum [GeV];Entries / 5 GeV",30,0.,150);
    lead_subjet_eta = Book1D("lead_subjet_eta", "DiTau leading subjet eta; DiTau Leading Subjet Pseudo-Rapidity;Entries / 0.2", 26, -2.6, 2.6);
    lead_subjet_higheta = Book1D("lead_subjet_higheta", "DiTau leading subjet eta; DiTau Leading Subjet Pseudo-Rapidity;Entries / 0.2", 45, -4.5, 4.5);
    lead_subjet_phi = Book1D("lead_subjet_phi", "DiTau leading subjet phi; DiTau Leading Subjet Azimuthal Angle;Entries / 0.2", 32, -3.2, 3.2);
    lead_subjet_ntracks = Book1D("lead_subjet_ntracks", "DiTau leading subjet ntracks; DiTau Leading Subjet Number of Tracks; Entries", 8,0,8);  

    sublead_subjet_pt  = Book1D("sublead_subjet_pt", "DiTau subleading subjet pt; DiTau Subleading Subjet Transverse Momentum [GeV];Entries / 5 GeV",10,0.,50);
    sublead_subjet_eta = Book1D("sublead_subjet_eta", "DiTau subleading subjet eta; DiTau Subleading Subjet Pseudo-Rapidity;Entries / 0.2", 26, -2.6, 2.6);
    sublead_subjet_higheta = Book1D("sublead_subjet_higheta", "DiTau subleading subjet eta; DiTau Subleading Subjet Pseudo-Rapidity;Entries / 0.2", 45, -4.5, 4.5);
    sublead_subjet_phi = Book1D("sublead_subjet_phi", "DiTau subleading subjet phi; DiTau Subleading Subjet Azimuthal Angle;Entries / 0.2", 32, -3.2, 3.2);
    sublead_subjet_ntracks = Book1D("sublead_subjet_ntracks", "DiTau subleading subjet ntracks; DiTau Subleading Subjet Number of Tracks; Entries", 8,0,8);  

    ditau_jet_vertex_fraction = Book1D("ditau_jet_vertex_fraction", "ditau jet vertex fraction", 20, 0, 1);

  }

  void CorePlots::fill(const xAOD::DiTauJet& ditau, float weight) {

     pt->Fill(ditau.pt()/Athena::Units::GeV, weight);
     eta->Fill(ditau.eta(), weight);
     higheta->Fill(ditau.eta(), weight);
     phi->Fill(ditau.phi(), weight);
     mass->Fill(ditau.m()/Athena::Units::GeV, weight);
     nsubjets->Fill(ditau.nSubjets(), weight);

     eta_pt->Fill(ditau.eta(), ditau.pt()/Athena::Units::GeV, weight);
     eta_phi->Fill(ditau.eta(), ditau.phi(), weight);

     higheta_pt->Fill(ditau.eta(), ditau.pt()/Athena::Units::GeV, weight);
     higheta_phi->Fill(ditau.eta(), ditau.phi(), weight);

     int ditau_charge = 0;
     bool acc_charge_found = false;
     static const SG::ConstAccessor<float> acc_charge ("charge");
     if ( acc_charge.isAvailable(ditau) ) {
        acc_charge_found = true;
        ditau_charge = static_cast<int>(acc_charge(ditau));
     }

     int lead_ntracks = 0;
     int subl_ntracks = 0;
     for (const auto& xTrack : ditau.trackLinks()) {
        if (!xTrack.isValid())
           continue;

	if(ditau.nSubjets() >= 2){
           for (int i = 0; i < 2; ++i) { // loop over two leading subjets 
              TLorentzVector tlvSubjet = TLorentzVector();
              tlvSubjet.SetPtEtaPhiE(ditau.subjetPt(i), ditau.subjetEta(i),
                                     ditau.subjetPhi(i), ditau.subjetE(i));
              double dR = tlvSubjet.DeltaR((*xTrack)->p4());
              if (dR < 0.1) {
                 if(!acc_charge_found){ditau_charge += (*xTrack)->charge();}
		 if( i == 0){
	           lead_ntracks++;		 
		 } else{
	           subl_ntracks++; 		 
		 }
                 break; //prevents double counting of tracks
              }
           }  // loop over subjets
        }	   
     } // loop over tracks

     charge->Fill(ditau_charge,weight);

     // subjet histograms
     lead_subjet_pt->Fill(ditau.subjetPt(0)/Athena::Units::GeV,weight);
     lead_subjet_eta->Fill(ditau.subjetEta(0),weight);
     lead_subjet_higheta->Fill(ditau.subjetEta(0),weight);
     lead_subjet_phi->Fill(ditau.subjetPhi(0),weight);
     lead_subjet_ntracks->Fill(lead_ntracks);

     sublead_subjet_pt->Fill(ditau.subjetPt(1)/Athena::Units::GeV,weight);
     sublead_subjet_eta->Fill(ditau.subjetEta(1),weight);
     sublead_subjet_higheta->Fill(ditau.subjetEta(1),weight);
     sublead_subjet_phi->Fill(ditau.subjetPhi(1),weight);
     sublead_subjet_ntracks->Fill(subl_ntracks);

     float avariable = 0.;
     bool test = ditau.detail(xAOD::DiTauJetParameters::TauJetVtxFraction, avariable);
     if(test) ditau_jet_vertex_fraction->Fill(avariable, weight); 

  }
}
