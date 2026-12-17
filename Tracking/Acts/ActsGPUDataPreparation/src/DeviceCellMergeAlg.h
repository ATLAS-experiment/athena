/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ACTSGPUDATAPREPARATION_DEVICECELLMERGEALG_H
#define ACTSGPUDATAPREPARATION_DEVICECELLMERGEALG_H

/**
 * @file DeviceCellMergeAlg.h
 * @brief Several traccc cell collections merged into one in device memory,
 *        for the device clusterization.
 *
 * Clusterization reads one cell collection. When the cells come from more than
 * one place -- e.g. pixel cells decoded from bytestream on the GPU and strip
 * cells converted on the host (or, later, decoded on the GPU as well) -- this
 * fills one collection at the sum of them, column by column: the DeviceInputs
 * with device-to-device copies, the HostInputs with host-to-device copies, in
 * the order given.
 *
 * The cells are not sorted. Clusterization needs the cells of each module
 * together, and sorts them within the module itself (Acts.Device.doCellSorting).
 * Every input comes grouped by module and no two inputs share a module (pixel
 * and strip cells), so the concatenation is grouped by module as well.
 *
 * Only copies through the device copy tools, so it does not depend on the
 * device backend.
 */

#include "AthDeviceInterfaces/ICopiesTool.h"
#include "AthDeviceInterfaces/IMemoryResourceTool.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandleKeyArray.h"
#include "StoreGate/WriteHandleKey.h"

#include "ActsGPUEvent/TracccSiliconCellCollection.h"

#include <traccc/edm/silicon_cell_collection.hpp>

namespace ActsTrk {

class DeviceCellMergeAlg final : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute( const EventContext& ctx ) const override;

private:
  using Cells = traccc::edm::silicon_cell_collection;

  SG::ReadHandleKeyArray<Cells::buffer> m_deviceInputs{
      this, "DeviceInputs", {}, "Cell collections in device memory"};
  SG::ReadHandleKeyArray<Cells::buffer> m_hostInputs{
      this, "HostInputs", {}, "Cell collections in host memory"};
  SG::WriteHandleKey<Cells::buffer> m_output{
      this, "Output", "", "All of them, in device memory"};

  ToolHandle<AthDevice::IMemoryResourceTool> m_deviceMR{
      this, "DeviceMR", "", "Memory resource of the output"};
  ToolHandle<AthDevice::ICopiesTool> m_copies{
      this, "CopiesTool", "", "Provides the device copies"};
};

}  // namespace ActsTrk

#endif  // ACTSGPUDATAPREPARATION_DEVICECELLMERGEALG_H
