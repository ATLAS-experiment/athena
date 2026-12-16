/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef PRDTESTERR4_TRACKCONTAINERMODULE_H
#define PRDTESTERR4_TRACKCONTAINERMODULE_H
#include "MuonPRDTestR4/TesterModuleBase.h"
#include "ActsEvent/TrackContainer.h"
#include "ActsGeometryInterfaces/GeometryContext.h"

namespace MuonValR4{
 /** @brief  Store the number of iterations of the global chi2 fitter
  *          to arrive at the minimum */
    class TrackFitIterBranch : public MuonVal::VectorBranch<std::uint16_t>,
                               virtual public MuonVal::IParticleDecorationBranch {
        public:
            TrackFitIterBranch(IParticleFourMomBranch& parent);

            using VectorBranch<std::uint16_t>::push_back;
            virtual void push_back(const xAOD::IParticle* p) override;
            virtual void push_back(const xAOD::IParticle& p) override;
            virtual void operator+=(const xAOD::IParticle* p) override;
            virtual void operator+=(const xAOD::IParticle& p) override;

    };
    /** @brief Record the L0, X0 and the number of material states on
     *         the track. */
    class MaterialRecorderBranch : public MuonVal::VectorBranch<float>,
                                   virtual public MuonVal::IParticleDecorationBranch {
        public:
            
            MaterialRecorderBranch(MuonVal::IParticleFourMomBranch& parent);

            using MuonVal::VectorBranch<float>::push_back;
            virtual void push_back(const xAOD::IParticle* p) override;
            virtual void push_back(const xAOD::IParticle& p) override;
            virtual void operator+=(const xAOD::IParticle* p) override;
            virtual void operator+=(const xAOD::IParticle& p) override;
            virtual bool init() override final;

        private:
            ActsTrk::GeoContextReadKey_t m_geoCtxKey{"ActsAlignment"};
            std::shared_ptr<MuonVal::VectorBranch<float>> m_thickX0{};
            std::shared_ptr<MuonVal::VectorBranch<std::uint8_t>> m_nStates{};
    };  
    /** @brief Store the energy loss by comparing the first and last track
     *         state momentum */
    class EnergyLossBranch: public MuonVal::VectorBranch<float>,
                            virtual public MuonVal::IParticleDecorationBranch {
        public:
            EnergyLossBranch(MuonVal::IParticleFourMomBranch& parent);

            using MuonVal::VectorBranch<float>::push_back;
            virtual void push_back(const xAOD::IParticle* p) override;
            virtual void push_back(const xAOD::IParticle& p) override;
            virtual void operator+=(const xAOD::IParticle* p) override;
            virtual void operator+=(const xAOD::IParticle& p) override;  
    };
    /** @brief Store the largest, minimal and the average chi2 per statios
     *         Only muon hits, not marked as outlier are considered */
    class StationPullBranch : public MuonVal::VectorBranch<float>,
                              virtual public MuonVal::IParticleDecorationBranch {
    
        public:
            using StIndex = Muon::MuonStationIndex::StIndex;
            StationPullBranch(MuonVal::IParticleFourMomBranch& parent,
                              const StIndex stIdx);
            using MuonVal::VectorBranch<float>::push_back;
            virtual void push_back(const xAOD::IParticle* p) override;
            virtual void push_back(const xAOD::IParticle& p) override;
            virtual void operator+=(const xAOD::IParticle* p) override;
            virtual void operator+=(const xAOD::IParticle& p) override; 
        private:
            /** @brief The station index */
            StIndex m_stIdx{StIndex::StIndexMax};
            /** @brief Store the minimum chi2 from precision hits */
            std::shared_ptr<MuonVal::VectorBranch<float>> m_precMinChi2{};
            /** @brief Store the maximu averge chi2 from precision hits */
            std::shared_ptr<MuonVal::VectorBranch<float>> m_precAvgChi2{};
            /** @brief Store minimum chi2 from precision from trigger hits */
            std::shared_ptr<MuonVal::VectorBranch<float>> m_trigMinChi2{};
            /** @brief Store maximum chi2 from precision from trigger hits */
            std::shared_ptr<MuonVal::VectorBranch<float>> m_trigMaxChi2{};
            /** @brief Store average chi2 from precision from trigger hits */
            std::shared_ptr<MuonVal::VectorBranch<float>> m_trigAvgChi2{};
    };
}
#endif