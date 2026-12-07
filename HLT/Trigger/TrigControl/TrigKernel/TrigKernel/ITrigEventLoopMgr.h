/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRIGKERNEL_ITRIGEVENTLOOPMGR_H
#define TRIGKERNEL_ITRIGEVENTLOOPMGR_H

#include "GaudiKernel/IInterface.h"
#include <boost/property_tree/ptree.hpp>

/**@class ITrigEventLoopMgr
 * @brief Interface implemented by the HLT event loop manager
 *
 * Provides additional interfaces required for online running.
 *
 * @author  Frank Winklmeier
 */
class ITrigEventLoopMgr: virtual public IInterface {
public:
  /// Interface ID
  DeclareInterfaceID(ITrigEventLoopMgr, 21, 0);

  /**
   * invoked by athenaEF before calling start() on all components
   */
  virtual StatusCode prepareForStart (const boost::property_tree::ptree &) = 0;

  /**
   * invoked by athenaEF before the event loop (before forking)
   */
  virtual StatusCode prepareForRun() = 0;

  /**
   * update parameters if necessary after forking workers and issue incident
   */
  virtual StatusCode hltUpdateAfterFork(const boost::property_tree::ptree &) = 0;
};

#endif
