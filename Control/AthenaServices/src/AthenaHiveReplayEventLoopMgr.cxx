/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Local include(s).
#include "AthenaHiveReplayEventLoopMgr.h"

// Athena headers
#include "AthContainers/AuxElement.h"
#include "AthContainers/AuxVectorBase.h"
#include "AthContainersInterfaces/IConstAuxStore.h"
#include "AthenaBaseComps/AthCheckMacros.h"
#include "AthenaKernel/ExtendedEventContext.h"
#include "AthenaKernel/StorableConversions.h"
#include "PersistentDataModel/AthenaAttributeList.h"
#include "SGTools/DataProxy.h"
#include "StoreGate/StoreGateSvc.h"

// Standard Library
#include <set>

StatusCode AthenaHiveReplayEventLoopMgr::finalize() {

  // Release the shared payload while its converters and helpers still exist,
  // then the DataPool memory it may point to
  m_cache.clear();
  m_arena.reset();

  // Finalize the base class.
  ATH_CHECK(AthenaHiveEventLoopMgr::finalize());

  // Return gracefully.
  return StatusCode::SUCCESS;
}

StatusCode AthenaHiveReplayEventLoopMgr::nextEvent(int maxevt) {

  // Return right away if no events are requested.
  if (maxevt == 0) {
    return StatusCode::SUCCESS;
  }

  // Asking for a negative amount is a bug. Clients need to be explicit about
  // how many times they want to replay the cached events.
  if (maxevt < 0) {
    ATH_MSG_FATAL("Must specify a non-negative number of events to replay, not \"{}\"", maxevt);
    return StatusCode::FAILURE;
  }

  // Make sure that the cache is filled.
  if (m_cache.empty()) {
    ATH_CHECK(preload());
  }

  // Tell the user what's going to happen.
  ATH_MSG_INFO("Replaying {} events from {} events in memory", maxevt, m_cache.size());

  // Let the base class handle the event loop.
  ATH_CHECK(AthenaHiveEventLoopMgr::nextEvent(maxevt));

  // Return gracefully.
  return StatusCode::SUCCESS;
}

StatusCode AthenaHiveReplayEventLoopMgr::loadEvent(EventContext& ctx, bool& stop) {

  // We never instruct the event loop to stop gracefully from here.
  stop = false;

  // Select the cached event to use.
  const CachedEvent& event = m_cache[ctx.evt() % m_cache.size()];
  ctx.setEventID(event.m_eventID);
  Atlas::getExtendedEventContext(ctx).setConditionsRun(event.m_conditionsRun);

  // Record all cached objects into the event store.
  for (const auto& [key, object] : event.m_objects) {
    if (!m_eventStore->recordObject(object, key, false, false)) {
      ATH_MSG_ERROR("Could not record {}/{}", object->clID(), key);
      return StatusCode::FAILURE;
    }
    ATH_MSG_VERBOSE("Recorded cached {}/{}", object->clID(), key);
  }

  // Return gracefully.
  return StatusCode::SUCCESS;
}

StatusCode AthenaHiveReplayEventLoopMgr::preload() {

  // Resolve the type names into CLIDs.
  ATH_CHECK(m_clidSvc.retrieve());
  std::set<std::pair<CLID, std::string>> itemIDs;
  for (const std::string& item : m_items) {
    const auto hash = item.find('#');
    if (hash == std::string::npos) {
      ATH_MSG_ERROR("Item {} is not of the form TypeName#Key", item);
      return StatusCode::FAILURE;
    }
    const std::string type = item.substr(0, hash);
    CLID clid{};
    if (m_clidSvc->getIDOfTypeName(type, clid).isFailure()) {
      ATH_MSG_ERROR("Unknown type of item {}", item);
      return StatusCode::FAILURE;
    }
    if (itemIDs.empty()) {
      ATH_MSG_INFO("Preloading:");
    }
    if (itemIDs.insert({clid, item.substr(hash + 1)}).second) {
      ATH_MSG_INFO("  * {}/{} ({})", type, item.substr(hash + 1), clid);
    }
  }
  if (itemIDs.empty()) {
    ATH_MSG_WARNING("No items to preload");
  }

  // In addition, always cache "DataHeader#EventSelector". To give
  // conditions/metadata handling a chance during event replay. Even if this
  // is completely untested at the moment...
  static const CLID CLID_DataHeader = 222376821;
  itemIDs.insert({CLID_DataHeader, "EventSelector"});

  // A small sanity check.
  if (!m_evtContext) {
    ATH_MSG_ERROR("An event selector is needed to preload events");
    return StatusCode::FAILURE;
  }

  // Preload the events into memory.
  if (m_preloadEvents.value() == 0) {
    ATH_MSG_ERROR("PreloadEvents is set to 0");
    return StatusCode::FAILURE;
  }
  ATH_MSG_DEBUG("Preloading {} events into memory", m_preloadEvents.value());
  m_arena = std::make_unique<SG::Arena>(name() + "_Preload");
  std::set<size_t> usedSlots;
  m_cache.reserve(m_preloadEvents);
  for (unsigned int i = 0; i < m_preloadEvents; ++i) {
    EventContext ctx = allocateEventContext(i);
    if (!ctx.valid()) {
      ATH_MSG_ERROR("Could not allocate event context for event {}", i);
      return StatusCode::FAILURE;
    }
    usedSlots.insert(ctx.slot());
    Gaudi::Hive::setCurrentContext(ctx);

    // 1: event read, 0: end of input, -1: error
    const int read = declareEventRootAddress(ctx);
    if (read < 0) {
      ATH_MSG_ERROR("Could not declare the event root address");
      return StatusCode::FAILURE;
    } else if (read == 0) {
      ATH_MSG_WARNING("Reached end of input after {} events, failed to cache {} events", m_cache.size(),
                      m_preloadEvents.value());
      break;
    }
    CachedEvent event;
    ATH_CHECK(cacheEvent(event, std::vector(itemIDs.begin(), itemIDs.end()), ctx));
    ATH_CHECK(setAuxStores(event));
    m_cache.push_back(std::move(event));
    ATH_CHECK(m_whiteboard->clearStore(ctx.slot()));
    ATH_CHECK(clearWBSlot(ctx.slot()));
    Gaudi::Hive::setCurrentContext(EventContext());
  }

  // Drop the proxies pointing to the input file, so that replayed events can
  // not fall back to reading what is missing from Items
  for (size_t slot : usedSlots) {
    ATH_CHECK(m_whiteboard->selectStore(slot));
    ATH_CHECK(m_eventStore->clearStore(true));
  }

  // Return gracefully.
  return StatusCode::SUCCESS;
}

StatusCode AthenaHiveReplayEventLoopMgr::cacheEvent(CachedEvent& event,
                                                    std::span<const std::pair<CLID, std::string>> items,
                                                    const EventContext& ctx) {

  // Save the basic event identifiers for the cached event.
  event.m_eventID = ctx.eventID();
  event.m_conditionsRun = ctx.eventID().run_number();
  if (!m_evtIdModSvc.isSet()) {
    const AthenaAttributeList* attr = m_eventStore->tryConstRetrieve<AthenaAttributeList>("Input");
    if (attr && attr->exists("ConditionsRun")) {
      event.m_conditionsRun = (*attr)["ConditionsRun"].data<unsigned int>();
    }
  }

  // Load all the items requested by the job.
  for (const auto& [clid, key] : items) {

    // Access the generic proxy for the object.
    SG::DataProxy* proxy = m_eventStore->proxy(clid, key);
    if ((proxy == nullptr) || (proxy->isValidAddress() == false)) {
      ATH_MSG_ERROR("No valid object {}/{} in input event {}", clid, key, ctx.eventID().event_number());
      return StatusCode::FAILURE;
    }
    // A private copy, not owned by the store being read, with any DataPool
    // elements allocated from our own arena
    std::unique_ptr<DataObject> object;
    {
      SG::Arena::Push push(*m_arena);
      object = proxy->readData();
    }
    if (!object) {
      ATH_MSG_ERROR("Could not read {}/{} of input event {}", clid, key, ctx.eventID().event_number());
      return StatusCode::FAILURE;
    }

    // Cache the read object.
    event.m_objects.emplace_back(key, SG::DataObjectSharedPtr<DataObject>(object.release()));
    ATH_MSG_VERBOSE("Cached {}/{} of input event {}", clid, key, ctx.eventID().event_number());
  }

  // Return gracefully.
  return StatusCode::SUCCESS;
}

StatusCode AthenaHiveReplayEventLoopMgr::setAuxStores(CachedEvent& event) {

  // Helper lambda for finding an auxiliary store among the cached objects
  auto findAuxStore = [&](const std::string& auxKey) -> const SG::IConstAuxStore* {
    for (auto& [key, object] : event.m_objects) {
      if (key != auxKey) {
        continue;
      }
      return SG::Storable_cast<SG::IConstAuxStore>(object.get());
    }
    return nullptr;
  };

  // Loop over all of the cached objects.
  for (auto& [key, object] : event.m_objects) {
    // Check if this may be an xAOD interface type.
    SG::AuxVectorBase* container = SG::Storable_cast<SG::AuxVectorBase>(object.get());
    SG::AuxElement* element = SG::Storable_cast<SG::AuxElement>(object.get());
    if ((container != nullptr) || (element != nullptr)) {
      // If so, check if there is an auxiliary store object also cached.
      const SG::IConstAuxStore* auxStore = findAuxStore(key + "Aux.");
      if (auxStore != nullptr) {
        // If so, associate the auxiliary store with the interface object.
        ATH_MSG_VERBOSE("Associating auxiliary store {} with object {}", key + "Aux.", key);
        if (container != nullptr) {
          container->setStore(auxStore);
        } else if (element != nullptr) {
          element->setStore(auxStore);
        } else {
          ATH_MSG_ERROR("Logic error detected in the code");
          return StatusCode::FAILURE;
        }
      }
    }
  }

  // Return gracefully.
  return StatusCode::SUCCESS;
}
