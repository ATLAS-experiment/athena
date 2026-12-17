/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ITKPIXELBYTESTREAMCNV_DECODINGTRACCCCELLALG_H
#define ITKPIXELBYTESTREAMCNV_DECODINGTRACCCCELLALG_H

/**
 * @brief ITk Pixel byte stream CPU decoding alg for Traccc EDM
 * This algorithm converts the Pixel byte streams into Traccc cells, used by GPU
 * track reconstruction. The conversion is done on CPU, using itksw Endec,
 * and the cells are then copied to GPU memory. The final container is register
 * in StoreGate and only contains the cells corresponding to the Pixel hits.
 *
 * @author Fabrice Le Goff
 */

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/WriteHandleKey.h"
#include "AthDeviceInterfaces/IMemoryResourcesTool.h"
#include "AthDeviceInterfaces/ICopiesTool.h"
#include "ActsGPUEvent/GeometryIdMapping.h"
#include "ActsGPUEvent/TracccSiliconCellCollection.h"
#include "ITkPixelDecodingTool.h"

class ITkPixelDecodingTracccCellAlg : public AthReentrantAlgorithm
{
  public:

    using AthReentrantAlgorithm::AthReentrantAlgorithm;

    virtual StatusCode initialize() override;
    virtual StatusCode execute (const EventContext& ctx) const override;

  private:

    ToolHandle<ITkPixelDecodingTool> m_decodingTool{this,
        "PixelDecodingTool", "ITkPixelDecodingTool", "The decoding tool"};
    SG::WriteHandleKey<traccc::edm::silicon_cell_collection::buffer> m_tracccCellsKey
        {this, "TracccCells", "TracccCells", "Output traccc cell collection"};
    // GPU resources: memory management and host<->device copy
    ToolHandle<AthDevice::IMemoryResourcesTool> m_mrTool{
        this, "MemoryResourcesTool", "", "Tool that provides host and device memory resources"};
    ToolHandle<AthDevice::ICopiesTool> m_copiesTool{
        this, "CopiesTool", "", "Tool that provides host and device copy objects"};
    // Conversion of IDs between Athena, Acts, and Detray
    Gaudi::Property<std::string> m_geoIdMappingObjectName{
        this, "GeoIdMappingObjectName", "",
        "Detray/Acts/Athena geometry ID mapping"};
    const ActsTrk::GeometryIdMapping* m_geoIdMapping{nullptr};

    Gaudi::Property<bool> m_useToTForActivation{this,
        "UsePixelToTForCellActivation", true,
        "Cell activation is ToT + 1 if true, 1 otherwise (digital clustering)"};

    // Along the same idea as ITkPixelDecodingPhaseIIRDOAlg, where this is
    // necessary, here we simply use it to reserve the capacity of the cell
    // collection on host.
    const Gaudi::Property<uint32_t> m_n_rdos_est{
        this, "nRDOs", 1200000, "Estimated number of RDOs per event"};

    StatusCode moduleIdToDetrayIndex(uint32_t module_id, uint32_t & detray_index) const;
};

#endif // ITKPIXELBYTESTREAMCNV_DECODINGTRACCCCELLALG_H
