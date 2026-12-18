/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONNSW_CNVTOOLSR4_RDOCONTAINERHELPERS_H
#define MUONNSW_CNVTOOLSR4_RDOCONTAINERHELPERS_H

#include <cstddef>
#include <memory>
#include <utility>

#include "AthAllocators/DataPool.h"
#include "AthContainers/DataVector.h"
#include "GaudiKernel/EventContext.h"

namespace MuonR4 {
    /// @brief Creates an xAOD container with n default RDOs and its aux store. The elements come from a DataPool
    ///        and the aux store is resized once, instead of once per push_back (same as TracccMeasurementConverterAlg).
    template <typename RdoT, typename AuxT>
    std::pair<std::unique_ptr<DataVector<RdoT>>, std::unique_ptr<AuxT>> makeRdoContainer(const EventContext& ctx,
                                                                                         std::size_t n) {
        DataPool<RdoT> pool{ctx};
        auto rdos = std::make_unique<DataVector<RdoT>>(SG::VIEW_ELEMENTS, SG::ALWAYS_TRACK_INDICES);
        auto aux = std::make_unique<AuxT>();
        pool.reserve(n);
        rdos->push_new(n, [&pool]() { return pool.nextElementPtr(); });
        aux->resize(rdos->size());
        rdos->setStore(aux.get());
        return {std::move(rdos), std::move(aux)};
    }
}  // namespace MuonR4
#endif
