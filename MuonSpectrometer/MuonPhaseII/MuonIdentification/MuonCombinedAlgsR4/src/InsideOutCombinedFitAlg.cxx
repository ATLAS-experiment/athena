/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "InsideOutCombinedFitAlg.h"

#include "ActsEvent/Decoration.h"
#include "ActsCalibrators/xAODUncalibMeasCalibrator.h"
#include "MuonStationIndex/MuonStationIndex.h"
#include "MuonTrackEvent/TrackingHelpers.h"
#include "xAODMuonViews/ContainerDecorator.h"

#include <unordered_set>
#include <set>

namespace {
    using MeasCalib_t = ActsTrk::detail::xAODUncalibMeasCalibrator;

    std::string print(const xAOD::TrackParticle& p) {
        std::stringstream sstr{};
        sstr<<"particle with "<<(p.pt()*1.e-3)<<" [GeV], eta: "<<p.eta()<<", phi: "<<p.phi()
            <<", q: "<<p.charge();
        return sstr.str();
    }
}

namespace MuonCombinedR4 {

    StatusCode InsideOutCombinedFitAlg::initialize() {
        ATH_CHECK(m_cnvTool.retrieve());
        ATH_CHECK(m_trackFitTool.retrieve());
        ATH_CHECK(m_calibTool.retrieve());
        ATH_CHECK(m_summaryTool.retrieve());
        ATH_CHECK(m_ctxProvider.initialize());

        ATH_CHECK(m_segTagKey.initialize());
        ATH_CHECK(m_cmbTagKey.initialize(SG::AllowEmpty));
        ATH_CHECK(m_outTagKey.initialize());
        ATH_CHECK(m_particleKey.initialize());
        ATH_CHECK(m_trackKey.initialize());
        ATH_CHECK(m_trackLinkKey.initialize());
        return StatusCode::SUCCESS;
    }

    std::size_t InsideOutCombinedFitAlg::nStations(const MuonR4::MuonTag& tag) {
        std::unordered_set<Muon::MuonStationIndex::StIndex> stations{};
        for (const xAOD::MuonSegment* seg : tag.segments()) {
            stations.insert(Muon::MuonStationIndex::toStationIndex(seg->chamberIndex()));
        }
        return stations.size();
    }

    bool InsideOutCombinedFitAlg::passesPreselection(const MuonR4::MuonTag& tag) const {
        const xAOD::TrackParticle* idTrk = tag.idTrack();
        if (!idTrk || tag.segments().empty()) {
            return false;
        }
        if (idTrk->pt() < m_minPt || std::abs(idTrk->eta()) > m_maxAbsEta) {
            return false;
        }
        if (nStations(tag) < m_minStations) {
            return false;
        }
        using enum MuonR4::MuonTag::ParamDef;
        /** The SegmentTaggingAlg sets the matching chi2 on every tag it creates. A missing value
         *  therefore points to an upstream problem or to an input collection not produced by the
         *  segment tagging -> reject the candidate instead of letting it pass with a default score. */
        const std::optional<float> tagChi2 = tag.parameter<float>(segmentChi2OverDoF);
        if (!tagChi2) {
            ATH_MSG_WARNING(__func__<<"() "<<__LINE__<<" - Segment tag of "<<print(*idTrk)
                            <<" carries no segmentChi2OverDoF. Is "<<m_segTagKey.key()
                            <<" the output of the SegmentTaggingAlg? Reject candidate.");
            return false;
        }
        return *tagChi2 <= m_maxTagChi2;
    }

    StatusCode InsideOutCombinedFitAlg::prepareDataShip(const EventContext& ctx, DataShip& ship) const {
        const MuonR4::MuonTagContainer* segTags{nullptr};
        ATH_CHECK(SG::get(segTags, m_segTagKey, ctx));
        const MuonR4::MuonTagContainer* cmbTags{nullptr};
        ATH_CHECK(SG::get(cmbTags, m_cmbTagKey, ctx));

        /** Optional veto on ID tracks already used by another tag collection. Redundant with the
        *  current configuration, where the SegmentTaggingAlg already removes the overlap with
        *  MuidCo; see the documentation of m_cmbTagKey. */
        std::unordered_set<const xAOD::TrackParticle*> usedIdTracks{};
        if (cmbTags) {
            for (const MuonR4::MuonTag* cmb : *cmbTags) {
                usedIdTracks.insert(cmb->idTrack());
            }
        }

        for (const MuonR4::MuonTag* tag : *segTags) {
            if (usedIdTracks.count(tag->idTrack())) {
                ATH_MSG_VERBOSE(__func__<<"() "<<__LINE__<<" - ID track already combined outside-in.");
                continue;
            }
            if (!passesPreselection(*tag)) {
                continue;
            }
            ship.candidates.push_back(tag);
        }
        ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - "<<ship.candidates.size()<<" out of "
                      <<segTags->size()<<" segment tags selected for the inside-out fit.");

        ATH_CHECK(ship.outputTags.record(m_outTagKey, ctx));
        ATH_CHECK(ship.cmbParticles.record(m_particleKey, ctx));
        ship.calContext = m_ctxProvider.getCalibrationContext(ctx);
        ship.mfContext = m_ctxProvider.getMagneticFieldContext(ctx);
        ship.tgContext = m_ctxProvider.getGeometryContext(ctx);
        return StatusCode::SUCCESS;
    }

    StatusCode InsideOutCombinedFitAlg::execute(const EventContext& ctx) const {
        DataShip ship{};
        ATH_CHECK(prepareDataShip(ctx, ship));
        for (const MuonR4::MuonTag* candidate : ship.candidates) {
            ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Inside-out fit of "<<print(*candidate->idTrack())
                          <<" with "<<candidate->segments().size()<<" tagged segments.");
            if (!fitCandidate(*candidate, ship)) {
                ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Candidate rejected.");
            }
        }
        ATH_CHECK(writeTracks(ctx, ship));
        return StatusCode::SUCCESS;
    }

    std::vector<Acts::SourceLink>
        InsideOutCombinedFitAlg::idMeasurements(const xAOD::TrackParticle& idTrack) const {
        std::vector<Acts::SourceLink> measurements{};
        auto track = ActsTrk::getActsTrack(idTrack);
        if (!track) {
            ATH_MSG_WARNING(__func__<<"() "<<__LINE__<<" - No Acts track behind "<<print(idTrack));
            return measurements;
        }
        for (const auto state : track->trackStates()) {
            if (!state.hasUncalibratedSourceLink()) {
                continue;
            }
            Acts::SourceLink sl = state.getUncalibratedSourceLink();
            /** Skip auxiliary pseudo measurements (e.g. beam spot constraints) */
            if (MeasCalib_t::unpack(sl)->type() == xAOD::UncalibMeasType::Other) {
                continue;
            }
            measurements.push_back(std::move(sl));
        }
        return measurements;
    }

    std::vector<Acts::SourceLink>
        InsideOutCombinedFitAlg::msMeasurements(const Acts::GeometryContext& tgContext,
                                                const MuonR4::MuonTag& tag) const {
        std::vector<Acts::SourceLink> measurements{};
        std::unordered_set<const xAOD::UncalibratedMeasurement*> added{};
        for (const xAOD::MuonSegment* segment : tag.segments()) {
            /** Resolve the MDT left-right ambiguity from the segment fit. 
             *  @note This writes a decoration onto the shared measurement container. */
            m_calibTool->stampSignsOnMeasurements(tgContext, *segment);
            for (std::size_t m = 0; m < MuonR4::nMeasurements(*segment); ++m) {
                const xAOD::UncalibratedMeasurement* meas = MuonR4::getMeasurement(*segment, m);
                if (meas->type() == xAOD::UncalibMeasType::Other ||
                    MuonR4::isOutlierMeasurement(*segment, m)) {
                    continue;
                }
                /** The same hit may be shared between two tagged segments */
                if (!added.insert(meas).second) {
                    continue;
                }
                measurements.push_back(MeasCalib_t::pack(meas));
            }
        }
        return measurements;
    }

    bool InsideOutCombinedFitAlg::passesFitQuality(const ActsTrk::MutableTrackContainer::TrackProxy& fitted,
                                                   const xAOD::TrackParticle& idTrack,
                                                   const std::size_t nTagStations) const {
        const double redChi2 = fitted.chi2() / std::max(1., static_cast<double>(fitted.nDoF()));
        const double maxRedChi2 = (nTagStations > 1 && m_maxRedChi2MultiStation > 0.) ?
                                  m_maxRedChi2MultiStation.value() : m_maxRedChi2.value();
        if (redChi2 > maxRedChi2) {
            ATH_MSG_VERBOSE(__func__<<"() "<<__LINE__<<" - Fit chi2/nDoF "<<redChi2<<" above "<<maxRedChi2
                            <<" for "<<nTagStations<<" tagged station(s).");
            return false;
        }
        /** Loose sanity check: the combined momentum should be compatible with the ID one. Both
         *  are expressed on the ID reference surface. As the ID hits are shared, the ID error
         *  alone is used as the scale. */
        auto idActs = ActsTrk::getActsTrack(idTrack);
        if (idActs && m_maxQoverPPull > 0.) {
            const double idQoP = idActs->qOverP();
            const double idVar = idActs->covariance()(Acts::eBoundQOverP, Acts::eBoundQOverP);
            if (idVar > 0.) {
                const double pull = (fitted.qOverP() - idQoP) / std::sqrt(idVar);
                if (std::abs(pull) > m_maxQoverPPull) {
                    ATH_MSG_VERBOSE(__func__<<"() "<<__LINE__<<" - q/p pull w.r.t. ID "<<pull<<" too large.");
                    return false;
                }
            }
        }
        return true;
    }

    MuonR4::MuonTag* InsideOutCombinedFitAlg::fitCandidate(const MuonR4::MuonTag& tag, DataShip& ship) const {
        const xAOD::TrackParticle& idTrk{*tag.idTrack()};
        auto idActs = ActsTrk::getActsTrack(idTrk);
        if (!idActs) {
            ATH_MSG_WARNING(__func__<<"() "<<__LINE__<<" - No Acts track behind "<<print(idTrk));
            return nullptr;
        }
        std::vector<Acts::SourceLink> measurements = idMeasurements(idTrk);
        const std::size_t nId = measurements.size();
        measurements.append_range(msMeasurements(ship.tgContext, tag));
        if (nId == 0 || measurements.size() == nId) {
            ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Missing ID ("<<nId<<") or MS ("
                          <<(measurements.size() - nId)<<") measurements.");
            return nullptr;
        }
        /** Seed the fit with the ID parameters: the momentum is already well known which is the
         *  main asset of the inside-out approach. Express the result on the ID reference surface. */
        const Acts::BoundTrackParameters startPars = MuonR4::replaceHypothesis(idActs->createParametersAtReference(),
                                                                               Acts::ParticleHypothesis::muon());
        auto fitResult = m_trackFitTool->fit(measurements, startPars, ship.tgContext, ship.mfContext,
                                             ship.calContext, &startPars.referenceSurface());
        if (!fitResult || fitResult->size() == 0) {
            ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Fit failed.");
            return nullptr;
        }
        auto fitted = fitResult->getTrack(0);
        if (!passesFitQuality(fitted, idTrk, nStations(tag))) {
            return nullptr;
        }
        const EventContext& ctx{*ship.calContext.get<const EventContext*>()};
        const unsigned nFitStations = m_summaryTool->countMuonStations(ctx, fitted);
        if (nFitStations < m_minFitStations) {
            ATH_MSG_VERBOSE(__func__<<"() "<<__LINE__<<" - Only "<<nFitStations<<" MS stations left after fit.");
            return nullptr;
        }
        /** Copy the fit result to the output container */
        ship.actsTracks.ensureDynamicColumns(*fitResult);
        auto destProxy = ship.actsTracks.getTrack(ship.actsTracks.addTrack());
        destProxy.copyFrom(fitted);

        auto* cmbParticle = ship.cmbParticles->push_back(std::make_unique<xAOD::TrackParticle>());
        auto* outTag = ship.outputTags->push_back(std::make_unique<MuonR4::MuonTag>());
        outTag->setAuthor(MuonR4::MuonTag::Author::MuGirl);
        outTag->setIdTrack(&idTrk);
        outTag->setCbTrack(cmbParticle);
        outTag->setSegments(tag.segments());
        /** Propagate the segment-tagging matching variables */
        using enum MuonR4::MuonTag::ParamDef;
        for (const auto par : {segmentDeltaEta, segmentDeltaPhi, segmentChi2OverDoF}) {
            if (auto val = tag.parameter<MuonR4::MuonTag::ParamData_t>(par)) {
                outTag->setParameter(par, *val);
            }
        }
        ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Inside-out combined track: q/p "<<destProxy.qOverP()
                      <<", chi2/nDoF "<<destProxy.chi2()<<"/"<<destProxy.nDoF()<<", MS stations "<<nFitStations);
        return outTag;
    }

    StatusCode InsideOutCombinedFitAlg::writeTracks(const EventContext& ctx, DataShip& ship) const {
        Acts::ConstVectorTrackContainer trkBackend{std::move(ship.actsTracks.container())};
        Acts::ConstVectorMultiTrajectory stateBackend{std::move(ship.actsTracks.trackStateContainer())};
        auto ctc = std::make_unique<ActsTrk::TrackContainer>(std::move(trkBackend), std::move(stateBackend));

        SG::WriteHandle writeHandle{m_trackKey, ctx};
        ATH_CHECK(writeHandle.record(std::move(ctc)));

        xAOD::ContainerDecorator dec_trackLink{m_trackLinkKey, ctx, ElementLink<ActsTrk::TrackContainer>{}};
        xAOD::TrackParticleContainer& particles{*ship.cmbParticles};
        for (std::size_t trk = 0; trk < particles.size(); ++trk) {
            const ActsTrk::TrackContainer::ConstTrackProxy convMe = writeHandle->getTrack(trk);
            xAOD::TrackParticle* convTo = particles.at(trk);
            ATH_CHECK(m_cnvTool->convert(*convTo, ctx, convMe, convMe.referenceSurface()));
            dec_trackLink(*convTo) = ElementLink<ActsTrk::TrackContainer>(*writeHandle, convMe.index(), ctx);
        }
        return StatusCode::SUCCESS;
    }
}
