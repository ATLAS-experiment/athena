/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "DeviceMeasurementToXAODConverterAlg.h"

#include "AthAllocators/DataPool.h"
#include "AthContainers/Accessor.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"
#include "xAODInDetMeasurement/ArrayFloat3.h"
#include "xAODInDetMeasurement/PixelClusterAuxContainer.h"
#include "xAODInDetMeasurement/StripClusterAuxContainer.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <memory>

namespace {
  // The aux variables TracccMeasurementDeviceConverterAlg fills, filled the
  // same way here
  const SG::Accessor<unsigned long> s_acc_id("identifier");
  const SG::Accessor<unsigned int> s_acc_id_hash("identifierHash");
  const SG::Accessor<std::array<float, 1>> s_acc_loc_pos_x("localPositionDim1");
  const SG::Accessor<std::array<float, 1>> s_acc_loc_cov_x("localCovarianceDim1");
  const SG::Accessor<std::array<float, 2>> s_acc_loc_pos_xy("localPositionDim2");
  const SG::Accessor<std::array<float, 4>> s_acc_loc_cov_xy("localCovarianceDim2");
  const SG::Accessor<xAOD::ArrayFloat3> s_acc_global_pos("globalPosition");

  // Columns that are copied as bytes into aux variables of another type
  static_assert(sizeof(xAOD::ArrayFloat3) == sizeof(std::array<float, 3>));
  static_assert(sizeof(std::array<float, 1>) == sizeof(float));

  constexpr unsigned int s_noIndex = std::numeric_limits<unsigned int>::max();
}

namespace ActsTrk {

StatusCode DeviceMeasurementToXAODConverterAlg::initialize()
{
  ATH_CHECK(m_inputPixelKey.initialize());
  ATH_CHECK(m_inputStripKey.initialize());
  ATH_CHECK(m_outputPixelKey.initialize());
  ATH_CHECK(m_outputStripKey.initialize());
  ATH_CHECK(m_outputMeasToPixelKey.initialize(!m_outputMeasToPixelKey.empty()));
  ATH_CHECK(m_outputMeasToStripKey.initialize(!m_outputMeasToStripKey.empty()));
  return StatusCode::SUCCESS;
}

StatusCode DeviceMeasurementToXAODConverterAlg::execute(const EventContext& ctx) const
{
  // ---- Read input
  auto pixelHandle = SG::makeHandle(m_inputPixelKey, ctx);
  ATH_CHECK(pixelHandle.isValid());
  auto stripHandle = SG::makeHandle(m_inputStripKey, ctx);
  ATH_CHECK(stripHandle.isValid());

  const DevicePixelMeasurementContainer::const_view pixel_view{*pixelHandle};
  const DeviceStripMeasurementContainer::const_view strip_view{*stripHandle};
  const DevicePixelMeasurementContainer::const_device pixels{pixel_view};
  const DeviceStripMeasurementContainer::const_device strips{strip_view};

  const std::size_t n_pixels = pixels.size();
  const std::size_t n_strips = strips.size();

  // ---- Create output containers
  auto pixel_cont = std::make_unique<xAOD::PixelClusterContainer>(
      SG::VIEW_ELEMENTS, SG::ALWAYS_TRACK_INDICES);
  auto strip_cont = std::make_unique<xAOD::StripClusterContainer>(
      SG::VIEW_ELEMENTS, SG::ALWAYS_TRACK_INDICES);
  auto pixel_aux = std::make_unique<xAOD::PixelClusterAuxContainer>();
  auto strip_aux = std::make_unique<xAOD::StripClusterAuxContainer>();
  pixel_cont->setStore(pixel_aux.get());
  strip_cont->setStore(strip_aux.get());

  DataPool<xAOD::PixelCluster> pixel_pool(ctx, n_pixels);
  DataPool<xAOD::StripCluster> strip_pool(ctx, n_strips);
  pixel_cont->push_new(n_pixels, [&pixel_pool]() {
    return pixel_pool.nextElementPtr(); });
  strip_cont->push_new(n_strips, [&strip_pool]() {
    return strip_pool.nextElementPtr(); });

  // ---- Copy the columns into the aux variables
  if (n_pixels > 0) {
    auto span_id = s_acc_id.getDataSpan(*pixel_cont);
    auto span_id_hash = s_acc_id_hash.getDataSpan(*pixel_cont);
    auto span_local_pos = s_acc_loc_pos_xy.getDataSpan(*pixel_cont);
    auto span_local_cov = s_acc_loc_cov_xy.getDataSpan(*pixel_cont);
    auto span_global_pos = s_acc_global_pos.getDataSpan(*pixel_cont);
    std::copy_n(pixels.identifier().data(), n_pixels, span_id.data());
    std::copy_n(pixels.local_position().data(), n_pixels, span_local_pos.data());
    std::copy_n(pixels.local_variance().data(), n_pixels, span_local_cov.data());
    std::memcpy(static_cast<void*>(span_global_pos.data()),
                pixels.global_position().data(),
                n_pixels * sizeof(xAOD::ArrayFloat3));
    std::copy_n(pixels.module_id_hash().data(), n_pixels, span_id_hash.data());
  }
  if (n_strips > 0) {
    auto span_id = s_acc_id.getDataSpan(*strip_cont);
    auto span_id_hash = s_acc_id_hash.getDataSpan(*strip_cont);
    auto span_local_pos = s_acc_loc_pos_x.getDataSpan(*strip_cont);
    auto span_local_cov = s_acc_loc_cov_x.getDataSpan(*strip_cont);
    std::copy_n(strips.identifier().data(), n_strips, span_id.data());
    std::memcpy(static_cast<void*>(span_local_pos.data()),
                strips.local_position().data(), n_strips * sizeof(float));
    std::memcpy(static_cast<void*>(span_local_cov.data()),
                strips.local_variance().data(), n_strips * sizeof(float));
    std::copy_n(strips.module_id_hash().data(), n_strips, span_id_hash.data());
  }

  // ---- traccc measurement index -> cluster index
  // Every traccc measurement became exactly one pixel or one strip cluster,
  // whose identifier is its traccc index.
  if (!m_outputMeasToPixelKey.empty() || !m_outputMeasToStripKey.empty()) {
    const std::size_t n_meas = n_pixels + n_strips;
    auto measToPixel = std::make_unique<std::vector<unsigned int>>(n_meas, s_noIndex);
    auto measToStrip = std::make_unique<std::vector<unsigned int>>(n_meas, s_noIndex);
    for (std::size_t j = 0; j < n_pixels; ++j) {
      const unsigned long index = pixels.identifier()[j];
      if (index >= n_meas) {
        ATH_MSG_ERROR("Pixel measurement " << j << " has traccc index " << index
                      << ", but there are only " << n_meas << " measurements");
        return StatusCode::FAILURE;
      }
      (*measToPixel)[index] = j;
    }
    for (std::size_t j = 0; j < n_strips; ++j) {
      const unsigned long index = strips.identifier()[j];
      if (index >= n_meas) {
        ATH_MSG_ERROR("Strip measurement " << j << " has traccc index " << index
                      << ", but there are only " << n_meas << " measurements");
        return StatusCode::FAILURE;
      }
      (*measToStrip)[index] = j;
    }
    if (!m_outputMeasToPixelKey.empty()) {
      SG::WriteHandle<std::vector<unsigned int>> handle{m_outputMeasToPixelKey, ctx};
      ATH_CHECK(handle.record(std::move(measToPixel)));
    }
    if (!m_outputMeasToStripKey.empty()) {
      SG::WriteHandle<std::vector<unsigned int>> handle{m_outputMeasToStripKey, ctx};
      ATH_CHECK(handle.record(std::move(measToStrip)));
    }
  }

  // ---- Register to SG
  SG::WriteHandle<xAOD::PixelClusterContainer> pixelOut{m_outputPixelKey, ctx};
  ATH_CHECK(pixelOut.record(std::move(pixel_cont), std::move(pixel_aux)));
  SG::WriteHandle<xAOD::StripClusterContainer> stripOut{m_outputStripKey, ctx};
  ATH_CHECK(stripOut.record(std::move(strip_cont), std::move(strip_aux)));

  ATH_MSG_DEBUG("Converted " << n_pixels << " pixel clusters, "
                << n_strips << " strip clusters");
  m_nPix += n_pixels;
  m_nStrip += n_strips;
  return StatusCode::SUCCESS;
}

StatusCode DeviceMeasurementToXAODConverterAlg::finalize()
{
  ATH_MSG_INFO("Converted " << m_nPix << " pixel and " << m_nStrip
               << " strip clusters");
  return StatusCode::SUCCESS;
}

}  // namespace ActsTrk
