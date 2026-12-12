// -*- C++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ATHENASERVICES_ATHENAHIVEREPLAYEVENTLOOPMGR_H
#define ATHENASERVICES_ATHENAHIVEREPLAYEVENTLOOPMGR_H

// Base class headers
#include "AthenaServices/AthenaHiveEventLoopMgr.h"

// Athena headers
#include "AthAllocators/Arena.h"
#include "AthenaKernel/DataObjectSharedPtr.h"

// Gaudi headers
#include "Gaudi/Property.h"
#include "GaudiKernel/DataObject.h"
#include "GaudiKernel/EventIDBase.h"
#include "GaudiKernel/IClassIDSvc.h"
#include "GaudiKernel/ServiceHandle.h"

// Standard includes
#include <memory>
#include <span>
#include <string>
#include <vector>

/** @class AthenaHiveReplayEventLoopMgr
    @brief Read a fixed number of input events into memory, then process them
    over and over without touching the input file.

    @details Meant for throughput measurements of the event processing itself,
    for instance of GPU pipelines, which must not be limited by reading input.

    Before the first event is processed, @c preloadEvents reads events through
    the usual event selector. The objects listed in @c "PreloadItems" are read
    into memory for each of them. They are read into a private memory arena,
    with @c DataPool-s and similar being handled as correctly as possible.
    The event loop then cycles over the cached events. Recording the cached
    objects as constant objects into the event store before the event processing.

    Objects which are not in @c "PreloadItems" are not available to the replayed
    events, so algorithms reading them would fail loudly instead of silently
    reading from the input.
*/
class AthenaHiveReplayEventLoopMgr : public AthenaHiveEventLoopMgr {
public:
  // Inherit the base class's constructor(s)
  using AthenaHiveEventLoopMgr::AthenaHiveEventLoopMgr;

  /// Implementation of @c IAppMgrUI::finalize
  virtual StatusCode finalize() override;
  /// Implementation of @c IAppMgrUI::nextEvent
  virtual StatusCode nextEvent(int maxevt) override;
  /// Implementation of @c AthenaHiveEventLoopMgr::loadEvent
  virtual StatusCode loadEvent(EventContext& ctx, bool& stop) override;

private:
  /// One input event held in memory
  struct CachedEvent {
    /// Event identifier variables
    EventIDBase m_eventID;
    /// Run number of the conditions data for this event, which may differ from the event's run number
    unsigned int m_conditionsRun{0};
    /// Shared payload, recorded into every slot replaying this event
    std::vector<std::pair<std::string, SG::DataObjectSharedPtr<DataObject>>> m_objects;
  };

  /// Read the events to replay from the input
  StatusCode preload();
  /// Read the current input event into the cache
  StatusCode cacheEvent(CachedEvent& event, std::span<const std::pair<CLID, std::string>> items,
                        const EventContext& ctx);
  /// Connect xAOD interface objects with their auxiliary stores
  StatusCode setAuxStores(CachedEvent& event);

  /// @name Properties
  /// @{

  /// @property Number of input events to keep in memory
  Gaudi::Property<unsigned int> m_preloadEvents{this, "PreloadEvents", 100, "Number of input events to keep in memory"};
  /// @property Event data replayed, as "TypeName#Key"
  Gaudi::Property<std::vector<std::string>> m_items{
      this, "PreloadItems", {}, "Event data replayed, as \"TypeName#Key\""};
  /// @property Key of the xAOD::EventInfo, copied for every event
  Gaudi::Property<std::string> m_eventInfoKey{this, "EventInfoKey", "EventInfo",
                                              "Key of the xAOD::EventInfo, copied for every event"};

  /// @c IClassIDSvc handle
  ServiceHandle<IClassIDSvc> m_clidSvc{this, "ClassIDSvc", "ClassIDSvc", "The Class ID service"};

  /// @}

  /// Memory of the cached objects allocated from DataPools, e.g. the RDOs.
  /// The arena of an event slot is reset when the slot is cleared, so they
  /// are read into this one, which lives as long as the cache.
  std::unique_ptr<SG::Arena> m_arena;
  /// The events replayed
  std::vector<CachedEvent> m_cache;

};  // class AthenaHiveReplayEventLoopMgr

#endif  // ATHENASERVICES_ATHENAHIVEREPLAYEVENTLOOPMGR_H
