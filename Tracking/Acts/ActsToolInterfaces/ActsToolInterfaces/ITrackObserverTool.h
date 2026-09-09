/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifndef ACTSTRK_ITRACKFINDINGMONITORTOOL_H
#define ACTSTRK_ITRACKFINDINGMONITORTOOL_H

#include "GaudiKernel/IAlgTool.h"
#include "GaudiKernel/EventContext.h"
#include "ActsEvent/TrackContainer.h"
#include "ActsEvent/SeedContainer.h"
#include "xAODMeasurementBase/UncalibratedMeasurementContainer.h"
#include "ActsGeometryInterfaces/GeometryContext.h"

#include "Acts/EventData/VectorTrackContainer.hpp"
#include "Acts/EventData/TrackContainer.hpp"
#include "Acts/EventData/TrackProxy.hpp"

#include "Acts/Utilities/Any.hpp"

#include <string>

namespace ActsTrk {
/// @brief Interface of a validation tool which is optionally called during track finding at various stages.
/// The tool will be called (optionally) for new seeds, when new track states or new tracks have been added.
class ITrackObserverTool : virtual public IAlgTool
{
  public:
    DeclareInterfaceID(ITrackObserverTool, 1, 0);

    /// Will be called once per event with the lists of all considered measurements
    /// @param ctx the current event context
    /// @param clusterContainers list of cluster containers which are considered during track finding
    /// @param offsets index offset added to the index of a measurement of a certain container to form a unique index
    virtual void measurements(const EventContext &ctx,
                              const std::vector<const xAOD::UncalibratedMeasurementContainer *> &clusterContainers,
                              const std::vector<size_t> &offsets) const = 0;

    /// Will be called once per event after measurements.
    virtual void newEvent(const EventContext &ctx,
                          const Acts::GeometryContext &tgContext) const = 0;

    /// Will be called for every new seed collection.
    /// @param tgContext the Acts::GeometryContext.
    /// @param seedContainer the current seed container.
    /// @param seedType name of the seedType e.g. PPP.
    virtual void
    newSeedCollection(const Acts::GeometryContext &tgContext,
                      const ActsTrk::SeedContainer &seeds,
                      std::string_view seedType) const = 0;

    /// Will be called for every new seed considered during track finding if the parameter estimation was successful
    /// @param tgContext the Acts::GeometryContext
    /// @param seed the current seed
    /// @param initialParameters initial parameters estimated for the current seed
    /// @param iseed the index of the seed in the current seed container
    /// @param isKF true if called by a fitter.
    virtual void
    newSeed(const Acts::GeometryContext &tgContext,
            const ActsTrk::Seed &seed,
            const Acts::BoundTrackParameters &initialParameters,
            unsigned int iseed,
            bool isKF) const = 0;

    using TrackContainer_t = Acts::TrackContainer<Acts::VectorTrackContainer,
                                                  Acts::VectorMultiTrajectory>;

    enum ETrackStatus {
       /// The track is in the progress of being extended by the (C)KF
       kTrackInProgress=0,
       /// Track finding has finished for this track
       kTrackIsFinal=1,
       /// The track failed the pt cut
       kTrackFailedPtCut=2,
       /// The track failed the eta cut
       kTrackFailedEtaCut=4,
       /// The track failed the hole cut
       kTrackFailedHoleCut=8,
       /// The track failed the minimum number of hits cut
       kTrackFailedHitCut=16,
       /// The track failed the outlier cut
       kTrackFailedOutlierCut=32,
       /// The track has been rejected
       kTrackFailedMarkedRejected=64,
       /// The track failed the track selection
       kTrackFailedInvalidTrack=128,
       /// The track failed the shared hit cut (ambiguity solver during track finding only)
       kTrackFailedSharedHitCut=256,
       /// The extrapolation to the perigee failed for this track
       kTrackFailedExtrapolationToPerigee=512
    };
    static constexpr unsigned int gDroppedMask = ( kTrackFailedPtCut|kTrackFailedEtaCut|kTrackFailedHoleCut
                                                  |kTrackFailedHitCut|kTrackFailedOutlierCut|kTrackFailedMarkedRejected
                                                  |kTrackFailedInvalidTrack|kTrackFailedSharedHitCut|kTrackFailedExtrapolationToPerigee);

    /// Test whether the track status is "rejected".
    /// @param status the status of the track
    /// @return true if the track is rejected.
    static constexpr bool isRejected(unsigned int status) {
       return (status & gDroppedMask) != 0u;
    }

    /// Will be called for every new track being added after a successful execution of the CKF.
    /// @param tgContext the Acts::GeometryContext
    /// @param tracks the container which contains the track
    /// @param track the track proxy
    /// @param status a bit mask which tells the status of this track
    virtual void
    newTrack(const Acts::GeometryContext &tgContext,
             const TrackContainer_t &tracks,
             const TrackContainer_t::TrackProxy &track,
             unsigned int status = 0) const = 0;

   enum EParameterSuggestion {
      kUseFilteredParameters,
      kUseBestParameters
   };

    /// Will be called for every new track stack after a successful filtering step
    /// @param tgContext the Acts::GeometryContext
    /// @param tracks the container which contains the track
    /// @param track the track proxy
    /// @param status a bit mask which tells the status of this track
    /// @param useFiltered true if the "filtered" parameters should be used rather than the "best" parameters.
    virtual bool
    newTrackState(const Acts::GeometryContext &tgContext,
                  const TrackContainer_t &track_container,
                  const TrackContainer_t::TrackProxy &track,
                  const TrackContainer_t::TrackStateProxy &state,
                  unsigned int status,
                  EParameterSuggestion parametersToUse = kUseBestParameters) const = 0;

   /// @param will be called once per event after track finding including ambiguity resolution.
   /// @param ctx the current event context.
   virtual void finalizeEvent(const EventContext &ctx) const = 0;
};
}
#endif
