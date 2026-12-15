/*
  Copyright (C) 2002-2023 CERN for the benefit of the ATLAS collaboration
*/


#include "FlavorTagDiscriminants/TruthDecoratorHelpers.h"

#include "TruthUtils/HepMCHelpers.h"


namespace FlavorTagDiscriminants {
    namespace TruthDecoratorHelpers {

        bool sort_particles(const xAOD::IParticle* particle_A, const xAOD::IParticle* particle_B) {
            return particle_A->pt() < particle_B->pt();
        }

        const xAOD::TruthVertex* get_truth_vertex(const xAOD::TruthParticle* truth) {
            // no truth
            if ( not truth ) { return nullptr; }

            // no vertex
            const xAOD::TruthVertex* truth_vertex = truth->prodVtx();
            if ( not truth_vertex || truth_vertex->perp() > 440.0 ) {
                return nullptr;
            }

            return truth_vertex;
        }

        float get_distance(const xAOD::TruthVertex* vertex_A, const xAOD::TruthVertex* vertex_B) {
            if ( !vertex_A || !vertex_B ) { return 999.0; }
            return (vertex_A->v4().Vect() - vertex_B->v4().Vect()).Mag();
        }

        bool is_bc_hadron(const xAOD::TruthParticle* truth_particle, int flavour) {
            if( truth_particle == nullptr ) { return false; }
            if( flavour == 5 && truth_particle->isBottomHadron() ) { return true; }
            if( flavour == 4 && truth_particle->isCharmHadron()  ) { return true; }
            return false;
        }

        bool is_weakly_decaying_hadron(const xAOD::TruthParticle* truth_particle, int flavour) {
          if (!is_bc_hadron(truth_particle, flavour)) return false;
          if (!truth_particle->hasDecayVtx() ) return false;
          for ( const auto out_part: truth_particle->decayVtx()->particles_out()) {
             if ( is_bc_hadron(out_part, flavour) ) return  false;
          }
          return true;
        }

        bool is_weakly_decaying_hadron(const xAOD::TruthParticle* truth_particle) {
            return is_weakly_decaying_hadron(truth_particle, 5) || is_weakly_decaying_hadron(truth_particle, 4);
        }

        const xAOD::TruthParticle* get_parent_hadron(const xAOD::TruthParticle* truth_particle, bool user_called, int depth) {
            // get the weakly decaying parent hadron of truth_particle
            // check for sensible input
            if ( truth_particle == nullptr ) { return nullptr; }
            // loop protection
            if (depth>30) { return nullptr; }
            // if this is the weakly decaying hadron, stop here
            if ( !user_called && is_weakly_decaying_hadron(truth_particle) )  {
                return truth_particle;
            }
            for (unsigned int p = 0; p < truth_particle->nParents(); p++) {
                const auto parent = truth_particle->parent(p);
                if(parent == truth_particle) continue;// avoid infinite recursion
                const auto parent_hadron = get_parent_hadron(parent, false, depth+1);
                if ( parent_hadron != nullptr ) {
                    return parent_hadron;
                }
            }
            return nullptr;
        }

        const xAOD::TruthParticle* get_flavour_parent(const xAOD::TruthParticle* truth_particle, int flavour, bool user_called, int depth) {
            // first b hadron, c hadron or tau among the ancestors, as in InDetTrackTruthOriginTool::isFrom
            if ( truth_particle == nullptr ) { return nullptr; }
            if (depth>30) { return nullptr; }
            if ( !user_called ) {
                if ( flavour == MC::TAU && truth_particle->isTau() ) { return truth_particle; }
                if ( is_bc_hadron(truth_particle, flavour) ) { return truth_particle; }
            }
            for (unsigned int p = 0; p < truth_particle->nParents(); p++) {
                const auto parent = truth_particle->parent(p);
                if(parent == truth_particle) continue;// avoid infinite recursion
                const auto flavour_parent = get_flavour_parent(parent, flavour, false, depth+1);
                if ( flavour_parent != nullptr ) {
                    return flavour_parent;
                }
            }
            return nullptr;
        }

        int get_flavour_sign(const xAOD::TruthParticle* parent) {
            // sign of the PDG ID of the tau or of the b/c quark in the hadron, 0 for quarkonia
            if ( parent == nullptr ) { return 0; }
            const int pdg_id = parent->pdgId();
            const int pdg_sign = pdg_id > 0 ? 1 : -1;
            if ( MC::isTau(pdg_id) || MC::isBaryon(pdg_id) ) { return pdg_sign; }
            if ( MC::isCCbarMeson(pdg_id) || MC::isBBbarMeson(pdg_id) ) { return 0; }
            // positive PDG IDs hold the anti-b in B mesons (B+ = u bbar) and the c in D mesons (D+ = c dbar)
            if ( MC::isBottomMeson(pdg_id) ) { return -pdg_sign; }
            if ( MC::isCharmMeson(pdg_id) ) { return pdg_sign; }
            return 0;
        }

        int get_origin_extended_label(int origin_label, const xAOD::TruthParticle* truth_particle) {
            // origin label signed by the PDG ID sign of the b/c quark or tau the particle comes from
            int flavour = 0;
            switch (origin_label) {
                case InDet::ExclusiveOrigin::FromB:
                    flavour = MC::BQUARK;
                    break;
                case InDet::ExclusiveOrigin::FromBC:
                case InDet::ExclusiveOrigin::FromC:
                    flavour = MC::CQUARK;
                    break;
                case InDet::ExclusiveOrigin::FromTau:
                    flavour = MC::TAU;
                    break;
                default:
                    return origin_label;
            }
            const int sign = get_flavour_sign(get_flavour_parent(truth_particle, flavour));
            // quarkonia have no flavour sign and stay unsigned
            return sign == 0 ? origin_label : sign * origin_label;
        }

        int get_truth_type(const xAOD::TruthParticle* truth_particle) {
            if (!truth_particle) return TruthType::Label::NoTruth;
            // simple pdgid check for pion based on
            // Generators/TruthUtils/src/MCTruthClassifierGen.cxx#L1159
            if (std::abs(truth_particle->pdgId()) == 211) return TruthType::Label::Pion * truth_particle->charge();
            if (truth_particle->isStrangeMeson()) return TruthType::Label::Kaon * truth_particle->charge();
            if (std::abs(truth_particle->pdgId()) == 3122) return TruthType::Label::Lambda;
            if (truth_particle->isElectron()) return TruthType::Label::Electron * truth_particle->charge() * -1;
            if (truth_particle->isMuon()) return TruthType::Label::Muon * truth_particle->charge() * -1;
            if (truth_particle->isPhoton()) return TruthType::Label::Photon;
            return TruthType::Label::Other;
        }

        int get_source_type(const int origin) {
            /* this label gives information about the origin of secondary
            particles (material interactions, gamme conversions, etc.)*/

            if (!(InDet::TrkOrigin::isSecondary(origin))) return TruthSource::Label::NotSecondary;
            if ( InDet::TrkOrigin::isHadronicInteraction(origin) ) return TruthSource::Label::HadronicInteraction;
            if ( InDet::TrkOrigin::isStrangeMesonDecay(origin) ) return TruthSource::Label::StrangeMesonDecay;
            if ( InDet::TrkOrigin::isStrangeBaryonDecay(origin) ) return TruthSource::Label::StrangeBaryonDecay;
            if ( InDet::TrkOrigin::isGammaConversion(origin) ) return TruthSource::Label::GammaConversion;
            // For simulation tracks not included in the above categories
            return TruthSource::Label::Other;
        }

        int get_vertex_index(const xAOD::TruthVertex* this_vertex,
                             const xAOD::TruthVertex* truth_PV,
                             std::vector<const xAOD::TruthVertex*>& seen_vertices,
                             const float truthVertexMergeDistance) {
            // no vertex
            if (!this_vertex) {
                return -2;
            }
            // primary vertex
            if (get_distance(this_vertex, truth_PV) < truthVertexMergeDistance) {
                return 0;
            }
            // have we already seen this vertex?
            for ( size_t i = 0; i != seen_vertices.size(); i++) {
                float dr = get_distance(seen_vertices.at(i), this_vertex);
                if ( dr < truthVertexMergeDistance ) {
                    // a vertex is nearby, reuse it
                    return i + 1;
                }
            }
            seen_vertices.push_back(this_vertex);
            return seen_vertices.size();
        }
    }
}
