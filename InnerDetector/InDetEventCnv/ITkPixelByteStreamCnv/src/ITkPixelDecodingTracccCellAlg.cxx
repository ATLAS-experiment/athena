/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "ITkPixelDecodingTracccCellAlg.h"
#include "AthenaBaseComps/AthCheckMacros.h"
#include "AthenaBaseComps/AthMsgStreamMacros.h"
#include "Identifier/Identifier.h"
#include "ITkPixelDecodingStreamInfo.h"
#include "ITkPixelDecodingCallback.h"
#include <GaudiKernel/StatusCode.h>
#include <detray/geometry/identifier.hpp>
#include <vecmem/edm/details/types.hpp>
#include <itksw/pix/endec/DecCore.hpp>
#include <stdexcept>
#include <cstddef>
#include <cstdint>

StatusCode ITkPixelDecodingTracccCellAlg::initialize()
{
    ATH_CHECK(m_decodingTool.retrieve());
    ATH_CHECK(m_tracccCellsKey.initialize());
    ATH_CHECK(m_mrTool.retrieve());
    ATH_CHECK(m_copiesTool.retrieve());
    ATH_CHECK(detStore()->retrieve(m_geoIdMapping, m_geoIdMappingObjectName.value()));
    return StatusCode::SUCCESS;
}

StatusCode ITkPixelDecodingTracccCellAlg::execute(const EventContext& ctx) const
{
    // ---- Create host-resident cell container
    auto & host_mr = *m_mrTool->hostMR();
    traccc::edm::silicon_cell_collection::host traccc_cells_host{host_mr};
    traccc_cells_host.reserve(m_n_rdos_est);

    std::vector<uint64_t> bytestream_data;
    std::vector<ITkPixelDecodingStreamInfo> streams_info;
    try {
        ATH_CHECK(m_decodingTool->aggregateData(ctx, bytestream_data, streams_info,
            std::function<StatusCode (uint32_t, uint32_t&)>{
                [this](uint32_t module_id, uint32_t& detray_index) {
                    return moduleIdToDetrayIndex(module_id, detray_index);
                }}));
    } catch (std::runtime_error const & exc) {
        ATH_MSG_ERROR("aggregateData error: " << exc.what());
        return StatusCode::FAILURE;
    }

    ITkPixelDecodingCallback::TracccCellCallback cb(msg(), traccc_cells_host);
    ATH_CHECK(m_decodingTool->decodeData(bytestream_data, streams_info, cb));

    // ---- The host-resident traccc cell collection is ready: upload cells to
    // the GPU and register the resulting GPU-resident container to StoreGate
    auto device_copy = m_copiesTool->deviceCopy(ctx);

    auto traccc_cells_gpu_buffer = std::make_unique<
        traccc::edm::silicon_cell_collection::buffer>(
        traccc_cells_host.size(), m_mrTool->mainMR());

    // We ignore() the setup and wait() on the copy to allow parallelism.
    device_copy->setup(*traccc_cells_gpu_buffer)->ignore();
    (*device_copy)(vecmem::get_data(traccc_cells_host),
        *traccc_cells_gpu_buffer)->wait();

    auto outputTracccCells = SG::makeHandle(m_tracccCellsKey, ctx);
    ATH_CHECK(outputTracccCells.record(std::move(traccc_cells_gpu_buffer)));

    ATH_MSG_DEBUG("nb cells created from Pixels: " << traccc_cells_host.size());

    return StatusCode::SUCCESS;
}

StatusCode ITkPixelDecodingTracccCellAlg::moduleIdToDetrayIndex(
    uint32_t module_id, uint32_t & detray_index) const
{
    const std::optional<size_t> module_index_opt =
        m_geoIdMapping->athenaToDetDescIndex(Identifier(module_id));
    if (!module_index_opt.has_value()) {
        ATH_MSG_ERROR("no module index for " << Identifier(module_id));
        return StatusCode::FAILURE;
    }
    detray_index = module_index_opt.value();
    return StatusCode::SUCCESS;
}
