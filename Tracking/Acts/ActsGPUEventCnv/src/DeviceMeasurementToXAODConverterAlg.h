/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ACTSGPUEVENTCNV_DEVICEMEASUREMENTTOXAODCONVERTERALG_H
#define ACTSGPUEVENTCNV_DEVICEMEASUREMENTTOXAODCONVERTERALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "ActsGPUEvent/DeviceMeasurementContainersSG.h"
#include "xAODInDetMeasurement/PixelClusterContainer.h"
#include "xAODInDetMeasurement/StripClusterContainer.h"

#include <atomic>
#include <vector>

namespace ActsTrk {

/**
 * @class DeviceMeasurementToXAODConverterAlg
 *
 * @brief Makes xAOD clusters out of measurements that were already converted
 * on the device, and are in host memory.
 *
 * The host half of TracccMeasurementDeviceConverterAlg, for when the two halves
 * run in different jobs: the device job converts the traccc measurements into
 * DevicePixelMeasurementContainer / DeviceStripMeasurementContainer, whose
 * columns have the layout of the xAOD aux variables, and sends them over; this
 * algorithm copies them column by column into the xAOD containers. Nothing is
 * looked up per measurement, which is what makes it cheap compared with
 * TracccMeasurementConverterAlg.
 *
 * It also makes the two maps TracccTrackConverterAlg needs, from traccc
 * measurement index to pixel and to strip cluster index. The device conversion
 * keeps the measurement order within each type and stores the traccc index of
 * every measurement as its identifier, so the maps follow from the identifier
 * columns. No pixel space points are made: that is what TracccTrackConverterAlg
 * does not need, and what the device conversion does not provide.
 */
class DeviceMeasurementToXAODConverterAlg : public AthReentrantAlgorithm
{
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;
  virtual StatusCode finalize() override;

private:
  /// @name The converted measurements, in host memory
  /// @{
  SG::ReadHandleKey<DevicePixelMeasurementContainer::buffer> m_inputPixelKey{
      this, "InputPixelMeasurements", "ITkDevicePixelMeasurements",
      "Converted pixel measurements, in host memory"};
  SG::ReadHandleKey<DeviceStripMeasurementContainer::buffer> m_inputStripKey{
      this, "InputStripMeasurements", "ITkDeviceStripMeasurements",
      "Converted strip measurements, in host memory"};
  /// @}

  /// @name The xAOD clusters
  /// @{
  SG::WriteHandleKey<xAOD::PixelClusterContainer> m_outputPixelKey{
      this, "OutputPixelClusters", "ITkTracccPixelClusters",
      "Output xAOD pixel cluster container"};
  SG::WriteHandleKey<xAOD::StripClusterContainer> m_outputStripKey{
      this, "OutputStripClusters", "ITkTracccStripClusters",
      "Output xAOD strip cluster container"};
  /// @}

  /// @name traccc measurement index -> xAOD cluster index, as made by
  /// TracccMeasurementConverterAlg. Recorded when given a name.
  /// @{
  SG::WriteHandleKey<std::vector<unsigned int>> m_outputMeasToPixelKey{
      this, "OutputMeasToPixelSP", "",
      "Map from traccc measurement index to pixel cluster index"};
  SG::WriteHandleKey<std::vector<unsigned int>> m_outputMeasToStripKey{
      this, "OutputMeasToStripCl", "",
      "Map from traccc measurement index to strip cluster index"};
  /// @}

  /// The object counters for the summary in finalize
  /// @{
  mutable std::atomic<unsigned long> m_nPix = 0;
  mutable std::atomic<unsigned long> m_nStrip = 0;
  /// @}
};

}  // namespace ActsTrk

#endif  // ACTSGPUEVENTCNV_DEVICEMEASUREMENTTOXAODCONVERTERALG_H
