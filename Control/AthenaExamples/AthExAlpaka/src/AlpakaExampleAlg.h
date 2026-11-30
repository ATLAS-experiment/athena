// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#ifndef ATHEXALPAKA_ALPAKAEXAMPLEALG_H
#define ATHEXALPAKA_ALPAKAEXAMPLEALG_H

// Framework include(s).
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/IAlpakaQueueTool.h"

// AthDevice include(s).
#include "AthDeviceInterfaces/IMemoryResourcesTool.h"

/**
 * @class AlpakaExampleAlg
 * @brief Example algorithm demonstrating Alpaka usage within Athena.
 *
 * This algorithm illustrates:
 *  - Retrieving slot-aware Alpaka queues via AthAlpaka::IAlpakaQueueTool.
 *  - Taking the native Alpaka queue out of the type-erased AthAlpaka::QueueHandle.
 *  - Managing device allocations using AthDevice::IMemoryResourcesTool.
 *  - Wrapping host and device pointers in non-owning alpaka::ViewPlainPtr views, so that
 *    Alpaka can use the memory allocated without allocating or copying it.
 *  - Dispatching an Alpaka kernel and validating results against host memory.
 *  - Providing seamless fallback to local queues and buffers for standalone testing.
 */
class AlpakaExampleAlg : public AthReentrantAlgorithm {

  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;

    virtual StatusCode initialize() override;
    virtual StatusCode execute( const EventContext& ctx ) const override;

  private:
    /// The Alpaka queue provider tool
    ToolHandle< AthAlpaka::IAlpakaQueueTool > m_queueTool{
        this, "QueueTool", "", "Alpaka queue provider tool" };

    /// The memory resources tool providing host and device PMR resources
    ToolHandle< AthDevice::IMemoryResourcesTool > m_mrs{
        this, "MemoryResourcesTool", "",
        "Memory resources tool providing host and device PMR resources" };

    /// The number of synthetic elements to process per event.
    Gaudi::Property< unsigned int > m_nElements{
        this, "NElements", 8,
        "Number of synthetic elements to process per event" };

};  // class AlpakaExampleAlg

#endif  // ATHEXALPAKA_ALPAKAEXAMPLEALG_H
