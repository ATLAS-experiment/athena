/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonPRDTestR4/TrackContainerModule.h"

#include "StoreGate/ReadHandle.h"
#include "ActsInterop/UnitConverters.h"
#include "ActsEvent/Decoration.h"

#include "xAODMuon/Muon.h"
#include "xAODMuonPrepData/MuonMeasurement.h"
#include "xAODMuonPrepData/UtilFunctions.h"

#include "Acts/Propagator/detail/PointwiseMaterialInteraction.hpp"
#include "ActsCalibrators/xAODUncalibMeasCalibrator.h"

namespace {
    template <typename dType>
        std::shared_ptr<MuonVal::VectorBranch<dType>>
            makeVector(MuonVal::IParticleFourMomBranch& parent,
                      const std::string& br_name){
        auto vector = std::make_unique<MuonVal::VectorBranch<dType>>(parent.tree(), br_name);
        parent.getTree().addBranch(std::move(vector));
        return parent.getTree().getBranch<MuonVal::VectorBranch<dType>>(br_name);
    }
}


namespace MuonValR4{

    TrackFitIterBranch::TrackFitIterBranch(IParticleFourMomBranch& parent):
        MuonVal::VectorBranch<std::uint16_t>{parent.tree(), std::format("{:}_nIter",parent.name())}{}
    void TrackFitIterBranch::push_back(const xAOD::IParticle* p) {
        const xAOD::TrackParticle* trk = nullptr;
        if (p->type() == xAOD::Type::ObjectType::TrackParticle) {
            trk = static_cast<const xAOD::TrackParticle*>(p);    
        } else if (p->type() == xAOD::Type::ObjectType::Muon) {
            trk = static_cast<const xAOD::Muon*>(p)->trackParticle(xAOD::Muon::TrackParticleType::Primary);
        } else {
            THROW_EXCEPTION("No track particle object has been given to " <<name());
        }

        auto actsTrk = ActsTrk::getActsTrack(*trk);
        constexpr auto iterColumn = Acts::hashString("Gx2fnUpdateColumn");
        if (!actsTrk || !actsTrk->hasColumn(iterColumn)) {
            VectorBranch<std::uint16_t>::push_back(0);
            return;
        }
        VectorBranch<std::uint16_t>::push_back(actsTrk->component<std::uint32_t>(iterColumn)); 
    }
    void TrackFitIterBranch::push_back(const xAOD::IParticle& p) { push_back(&p); }
    void TrackFitIterBranch::operator+=(const xAOD::IParticle* p) { push_back(p); }
    void TrackFitIterBranch::operator+=(const xAOD::IParticle& p) { push_back(p); }


    MaterialRecorderBranch::MaterialRecorderBranch(MuonVal::IParticleFourMomBranch& parent):
        MuonVal::VectorBranch<float>{parent.tree(), std::format("{:}_materialL0", parent.name())},
        m_thickX0{makeVector<float>(parent, std::format("{:}_materialX0", parent.name()))},
        m_nStates{makeVector<std::uint8_t>(parent, std::format("{:}_nMaterialStates", parent.name()))} {}
    void MaterialRecorderBranch::push_back(const xAOD::IParticle& p) {push_back(&p); }
    void MaterialRecorderBranch::operator+=(const xAOD::IParticle* p) {push_back(p); }
    void MaterialRecorderBranch::operator+=(const xAOD::IParticle& p) {push_back(p); }
    void MaterialRecorderBranch::push_back(const xAOD::IParticle* p) {
       
        const xAOD::TrackParticle* trk = nullptr;
        if (p->type() == xAOD::Type::ObjectType::TrackParticle) {
            trk = static_cast<const xAOD::TrackParticle*>(p);    
        } else if (p->type() == xAOD::Type::ObjectType::Muon) {
            trk = static_cast<const xAOD::Muon*>(p)->trackParticle(xAOD::Muon::TrackParticleType::Primary);
        } else {
            THROW_EXCEPTION("No track particle object has been given to " <<name());
        }
        
        float L0{0.f}, X0{0.f};
        std::uint8_t nStates{0};
        auto actsTrk = ActsTrk::getActsTrack(*trk);
        const ActsTrk::GeometryContext* geoCtx{nullptr};
        SG::get(geoCtx, m_geoCtxKey, Gaudi::Hive::currentContext()).ignore();
        for (auto state : actsTrk->trackStates()) {
            if (!state.typeFlags().hasMaterial()) {
                continue;
            }
            Acts::BoundTrackParameters trkPars = actsTrk->createParametersFromState(state);

            auto res = Acts::detail::evaluateMaterialSlab(geoCtx->context(),
                                                          trkPars.referenceSurface(),
                                                          Acts::Direction::Forward(),
                                                          trkPars.position(geoCtx->context()),
                                                          trkPars.direction(),
                                                          Acts::MaterialUpdateMode::FullUpdate);
            
            if (!res.ok()) {
                continue;
            }
            const Acts::MaterialSlab& slab{*res};
            
            if (slab.isVacuum()) {
                ATH_MSG_DEBUG("Encountered vacuum at "<<trkPars);
                continue;
            }
            ++nStates;
            L0 += slab.thicknessInL0();
            X0 += slab.thicknessInX0();
        }
        m_nStates->push_back(nStates);
        m_thickX0->push_back(X0);
        MuonVal::VectorBranch<float>::push_back(L0);
    }
    bool MaterialRecorderBranch::init() {
        return MuonVal::VectorBranch<float>::init() && declare_dependency(m_geoCtxKey);
    }
    

    EnergyLossBranch::EnergyLossBranch(MuonVal::IParticleFourMomBranch& parent):
        MuonVal::VectorBranch<float>{parent.tree(), std::format("{:}_eLoss",parent.name())}{} 

    void EnergyLossBranch::push_back(const xAOD::IParticle* p) { 
        const xAOD::TrackParticle* trk = nullptr;
        if (p->type() == xAOD::Type::ObjectType::TrackParticle) {
            trk = static_cast<const xAOD::TrackParticle*>(p);    
        } else if (p->type() == xAOD::Type::ObjectType::Muon) {
            trk = static_cast<const xAOD::Muon*>(p)->trackParticle(xAOD::Muon::TrackParticleType::Primary);
        } else {
            THROW_EXCEPTION("No track particle object has been given to " <<name());
        }
        auto actsTrk = ActsTrk::getActsTrack(*trk);
        const Acts::BoundTrackParameters perigee = actsTrk->createParametersAtReference();
        for (const auto state :  actsTrk->trackStatesReversed()) {
            const Acts::BoundTrackParameters statePars = actsTrk->createParametersFromState(state);
            push_back(statePars.absoluteMomentum() - perigee.absoluteMomentum());
            return;
        } 
    }
    void EnergyLossBranch::push_back(const xAOD::IParticle& p) { push_back(&p); }
    void EnergyLossBranch::operator+=(const xAOD::IParticle* p)  {push_back(p); }
    void EnergyLossBranch::operator+=(const xAOD::IParticle& p) { push_back(p); }


  
    StationPullBranch::StationPullBranch(MuonVal::IParticleFourMomBranch& parent,
                                        const StIndex stIdx):
        VectorBranch<float>{parent.tree(), std::format("{:}_maxPrecChiSq{:}", parent.name(), stIdx)},
        m_stIdx{stIdx},
        m_precMinChi2{makeVector<float>(parent, std::format("{:}_minPrecChiSq{:}", parent.name(), stIdx))},
        m_precAvgChi2{makeVector<float>(parent, std::format("{:}_avgPrecChiSq{:}", parent.name(), stIdx))},
        m_trigMinChi2{makeVector<float>(parent, std::format("{:}_minTrigChiSq{:}", parent.name(), stIdx))},
        m_trigMaxChi2{makeVector<float>(parent, std::format("{:}_maxTrigChiSq{:}", parent.name(), stIdx))},
        m_trigAvgChi2{makeVector<float>(parent, std::format("{:}_avgTrigChiSq{:}", parent.name(), stIdx))}{}

    void StationPullBranch::push_back(const xAOD::IParticle* p) {
        std::optional<float> minChi2Prec{}, maxChi2Prec{}, 
                             minChi2Trig{}, maxChi2Trig{};

        float sumChi2Prec{0.}, sumChi2Trig{0.}, nStatesPrec{0.}, nStatesTrig{0.};
        
        const xAOD::TrackParticle* trk = nullptr;
        if (p->type() == xAOD::Type::ObjectType::TrackParticle) {
            trk = static_cast<const xAOD::TrackParticle*>(p);    
        } else if (p->type() == xAOD::Type::ObjectType::Muon) {
            trk = static_cast<const xAOD::Muon*>(p)->trackParticle(xAOD::Muon::TrackParticleType::Primary);
        } else {
            THROW_EXCEPTION("No track particle object has been given to " <<name());
        }
        auto actsTrk = ActsTrk::getActsTrack(*trk);       
        for (const auto state :  actsTrk->trackStates()) {
            if (!state.hasUncalibratedSourceLink() || state.typeFlags().isOutlier()) {
                continue;
            }
            const auto* meas = ActsTrk::detail::xAODUncalibMeasCalibrator::unpack(state.getUncalibratedSourceLink());
            // Skip muon measurements
            const auto* muonMeas = dynamic_cast<const xAOD::MuonMeasurement*>(meas);
            if(!muonMeas){
                continue;
            }
            const Muon::IMuonIdHelperSvc* idHelperSvc = muonMeas->readoutElement()->idHelperSvc();
            const StIndex stIdx = idHelperSvc->stationIndex(muonMeas->identify());
            if (stIdx != m_stIdx){
                continue;
            }
            const float chi2 = state.chi2();
            if(xAOD::isPrecisionHit(muonMeas)) {
                minChi2Prec = std::min(chi2, minChi2Prec.value_or(1.e9));
                maxChi2Prec = std::max(chi2, maxChi2Prec.value_or(-1.));
                sumChi2Prec += chi2;
                nStatesPrec += 1.f;
            } else {
                minChi2Trig = std::min(chi2, minChi2Trig.value_or(1.e9));
                maxChi2Trig = std::max(chi2, maxChi2Trig.value_or(-1.));
                sumChi2Trig += chi2;
                nStatesTrig += 1.f;
            }
        }
        m_precMinChi2->push_back(minChi2Prec.value_or(0.f));
        m_precAvgChi2->push_back(nStatesPrec > 0 ? sumChi2Prec / nStatesPrec : 0.f);
        if (m_trigAvgChi2) {
            m_trigAvgChi2->push_back(nStatesTrig > 0 ? sumChi2Trig / nStatesTrig : 0.f);
        } if (m_trigMinChi2) { 
            m_trigMinChi2->push_back(minChi2Trig.value_or(0.f)); 
        } if (m_trigMaxChi2) { 
            m_trigMaxChi2->push_back(maxChi2Trig.value_or(0.f)); 
        }
        push_back(maxChi2Prec.value_or(0.f));
    }
    void StationPullBranch::push_back(const xAOD::IParticle& p) { push_back(&p); }
    void StationPullBranch::operator+=(const xAOD::IParticle* p) { push_back(p); }
    void StationPullBranch::operator+=(const xAOD::IParticle& p) { push_back(&p); }

}
