/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMBINEDALGSR4_INSIDEOUTCOMBINEDFITALG_H
#define MUONCOMBINEDALGSR4_INSIDEOUTCOMBINEDFITALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"

#include "ActsToolInterfaces/IFitterTool.h"
#include "ActsToolInterfaces/ITrackToTrackParticleCnvTool.h"

#include "ActsEvent/ContextUtility.h"
#include "ActsEvent/TrackContainer.h"

#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "StoreGate/WriteDecorHandleKey.h"

#include "MuonRecToolInterfacesR4/ISpacePointCalibrator.h"
#include "MuonRecToolInterfacesR4/ITrackSummaryTool.h"
#include "MuonTrackEvent/MuonTag.h"

#include "xAODMuonViews/FillContainer.h"
#include "xAODTracking/TrackParticleAuxContainer.h"

namespace MuonCombinedR4 {
    /** @brief Inside-out combined muon reconstruction (MuGirl-like).
     *
     *  Starts from the segment-tagged (MuTagIMO) candidates, i.e. ID tracks which have been
     *  matched to one or more MS segments by the SegmentTaggingAlg. For each candidate the
     *  ID track measurements and the measurements on the tagged segments are refitted together,
     *  seeded with the ID track parameters. Successful fits are written out as combined track
     *  particles and as MuonTags with author MuGirl, which the MuonCreatorAlg merges with the
     *  other tags sharing the same ID track.
     *
     *  Unlike the outside-in chain (STACO -> CombinedFitAlg), no standalone MS track is needed,
     *  which recovers low-pT muons and muons crossing only a single MS station. */
    class InsideOutCombinedFitAlg : public AthReentrantAlgorithm {
        public:
            using AthReentrantAlgorithm::AthReentrantAlgorithm;

            virtual StatusCode initialize() override final;
            virtual StatusCode execute(const EventContext& ctx) const override final;

        private:
            /** @brief Helper struct to ship the input/output data through the event processing */
            struct DataShip{
                /** @brief Segment tagged candidates passing the preselection */
                std::vector<const MuonR4::MuonTag*> candidates{};
                /** @brief The output inside-out combined tags */
                xAOD::FillContainer<MuonR4::MuonTagContainer, void*> outputTags{};
                /** @brief The output combined track particles */
                xAOD::FillContainer<xAOD::TrackParticleContainer,
                                    xAOD::TrackParticleAuxContainer> cmbParticles{};
                /** @brief Geometry, magnetic field and calibration contexts */
                Acts::GeometryContext tgContext{Acts::GeometryContext::dangerouslyDefaultConstruct()};
                Acts::MagneticFieldContext mfContext{};
                Acts::CalibrationContext calContext{};
                /** @brief The fitted Acts tracks */
                ActsTrk::MutableTrackContainer actsTracks{Acts::VectorTrackContainer{},
                                                          Acts::VectorMultiTrajectory{}};
            };
            /** @brief Load the inputs, apply the candidate preselection & record the outputs */
            StatusCode prepareDataShip(const EventContext& ctx, DataShip& ship) const;
            /** @brief Returns whether the segment-tag candidate passes the preselection */
            bool passesPreselection(const MuonR4::MuonTag& tag) const;
            /** @brief Number of distinct MS stations (Muon::MuonStationIndex::StIndex) among the tagged segments.
             *         Small and large sectors of a layer count once, barrel and endcap separately */
            static std::size_t nStations(const MuonR4::MuonTag& tag);
            /** @brief Fits the ID + tagged-segment measurements. Returns the output tag or nullptr */
            MuonR4::MuonTag* fitCandidate(const MuonR4::MuonTag& tag, DataShip& ship) const;
            /** @brief Post-fit quality requirements on the fitted track
             *  @param fitted: The fitted combined track
             *  @param idTrack: The ID track particle of the candidate (for the q/p compatibility)
             *  @param nTagStations: Number of distinct MS stations among the tagged segments
             *                       (selects the chi2 requirement) */
            bool passesFitQuality(const ActsTrk::MutableTrackContainer::TrackProxy& fitted,
                                  const xAOD::TrackParticle& idTrack,
                                  const std::size_t nTagStations) const;
            /** @brief Collect the ID measurements from the Acts track behind the ID track particle */
            std::vector<Acts::SourceLink> idMeasurements(const xAOD::TrackParticle& idTrack) const;
            /** @brief Collect the non-outlier measurements on the tagged segments. The MDT drift
             *         signs are stamped from the segment beforehand. */
            std::vector<Acts::SourceLink> msMeasurements(const Acts::GeometryContext& tgContext,
                                                         const MuonR4::MuonTag& tag) const;
            /** @brief Write the Acts tracks to StoreGate, convert to track particles and link them */
            StatusCode writeTracks(const EventContext& ctx, DataShip& ship) const;

            /** @brief Conversion tool Acts track -> xAOD::TrackParticle */
            ToolHandle<ActsTrk::ITrackToTrackParticleCnvTool> m_cnvTool{this, "TrackToTrackParticleCnvTool", ""};
            /** @brief Track fitting tool. Must not abort on single-station tracks! */
            ToolHandle<ActsTrk::IFitterTool> m_trackFitTool{this, "FittingTool", ""};
            /** @brief Calibrator used to stamp the MDT drift signs from the segment onto the measurements */
            ToolHandle<MuonR4::ISpacePointCalibrator> m_calibTool{this, "Calibrator", ""};
            /** @brief Summary tool to count the MS stations on the fitted track */
            ToolHandle<MuonR4::ITrackSummaryTool> m_summaryTool{this, "SummaryTool", ""};
            /** @brief Context provider for geometry, magnetic field and calibration contexts */
            ActsTrk::ContextUtility m_ctxProvider{this};

            /** @brief Input segment-tagged candidates */
            SG::ReadHandleKey<MuonR4::MuonTagContainer> m_segTagKey{this, "SegmentTagKey", "SegmentTags"};
            /** @brief Optional tag container with ID tracks (e.g. MuonTagsMuidCo). Segment-tag candidates
             *         whose ID track already appears in this container are not refitted.
             *  @note  Empty by default: the SegmentTaggingAlg is currently configured with
             *         CombinedTags = MuonTagsMuidCo, so it already skips ID tracks (and segments) used
             *         by the outside-in combined muons. That data dependency also schedules this
             *         algorithm after the outside-in fit. The key is kept as a safety net in case the
             *         upstream overlap removal changes, or to veto against another tag collection with
             *         ID tracks. */
            SG::ReadHandleKey<MuonR4::MuonTagContainer> m_cmbTagKey{this, "CombinedTagKey", ""};
            /** @brief Output tags */
            SG::WriteHandleKey<MuonR4::MuonTagContainer> m_outTagKey{this, "MuonTagKey", "MuonTagsMuGirl"};
            /** @brief Output track particles */
            SG::WriteHandleKey<xAOD::TrackParticleContainer> m_particleKey{this, "CombinedParticleKey",
                                                                              "MuonInsideOutTrackParticles"};
            /** @brief Output Acts tracks */
            SG::WriteHandleKey<ActsTrk::TrackContainer> m_trackKey{this, "CombinedTrackKey", "MuonInsideOutTracks"};
            /** @brief Element link track particle -> Acts track */
            SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_trackLinkKey{this, "CombinedTrackLinkKey",
                                                                                 m_particleKey, "actsTrack"};

            /** @brief Preselection: minimum ID track pT */
            Gaudi::Property<double> m_minPt{this, "minPt", 2. * Gaudi::Units::GeV};
            /** @brief Preselection: maximum |eta| of the ID track (MS acceptance) */
            Gaudi::Property<double> m_maxAbsEta{this, "maxAbsEta", 2.7};
            /** @brief Preselection: minimum number of distinct MS stations among the tagged segments */
            Gaudi::Property<unsigned> m_minStations{this, "minStations", 1};
            /** @brief Preselection: maximum segment-tag matching chi2 per segment */
            Gaudi::Property<float> m_maxTagChi2{this, "maxTagChi2PerSegment", 10.f};
            /** @brief Post-fit: maximum reduced chi2 of the combined fit */
            Gaudi::Property<double> m_maxRedChi2{this, "maxFitChi2OverNdof", 8.};
            /** @brief Post-fit: maximum reduced chi2 of the combined fit for candidates tagged in two or more
             *         MS stations, as fake candidates are concentrated in the single-station ones.
             *         A value <= 0 applies maxFitChi2OverNdof to all candidates. */
            Gaudi::Property<double> m_maxRedChi2MultiStation{this, "maxFitChi2OverNdofMultiStation", -1.};
            /** @brief Post-fit: maximum |pull| between fitted q/p and the ID q/p (at the reference) */
            Gaudi::Property<double> m_maxQoverPPull{this, "maxQoverPPull", 5.};
            /** @brief Post-fit: minimum number of MS stations still on the fitted track */
            Gaudi::Property<unsigned> m_minFitStations{this, "minFitStations", 1};
    };
}

#endif
