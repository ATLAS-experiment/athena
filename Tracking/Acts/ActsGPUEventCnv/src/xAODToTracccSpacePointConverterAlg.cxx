/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODToTracccSpacePointConverterAlg.h"

#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"

#include "xAODInDetMeasurement/SpacePoint.h"
#include "xAODMeasurementBase/MeasurementDefs.h"
#include "Acts/Surfaces/Surface.hpp"

#include <limits>
#include <memory>

namespace ActsTrk {

StatusCode xAODToTracccSpacePointConverterAlg::initialize()
{
  ATH_MSG_DEBUG("Initializing.");

  if (m_inputSpacePointKeys.empty()) {
    ATH_MSG_FATAL("No input space point containers configured");
    return StatusCode::FAILURE;
  }

  ATH_CHECK(m_inputSpacePointKeys.initialize());
  ATH_CHECK(m_inputMeasToClusterKey.initialize());

  ATH_CHECK(m_outputSPKey.initialize());
  ATH_CHECK(m_outputStripCalibKey.initialize(not m_outputStripCalibKey.empty()));
  ATH_CHECK(m_outputSPContainerKey.initialize());
  ATH_CHECK(m_outputSPIndexKey.initialize());

  ATH_CHECK(m_MRs.retrieve());
  ATH_CHECK(m_copiesTool.retrieve());

  ATH_CHECK(m_trackingGeometrySvc.retrieve());
  m_surfaceAccessor = detail::xAODUncalibMeasSurfAcc(m_trackingGeometrySvc.get());
  ATH_CHECK(m_ctxProvider.initialize());
  const auto pixelModel = pixelVarianceModelFromName(m_pixelVarianceModel.value());
  if (not pixelModel) {
    ATH_MSG_FATAL("Unknown PixelVarianceModel " << m_pixelVarianceModel.value());
    return StatusCode::FAILURE;
  }
  m_varianceCfg.pixelModel = *pixelModel;
  m_varianceCfg.useMaxVariance = m_useMaxVariance;
  m_varianceCfg.maxVarianceZ = m_maxVarianceZ;
  m_varianceCfg.maxVarianceR = m_maxVarianceR;

  ATH_MSG_DEBUG("Successfully initialized");
  return StatusCode::SUCCESS;
}

StatusCode xAODToTracccSpacePointConverterAlg::execute(const EventContext& ctx) const
{
  using size_type = traccc::edm::spacepoint_collection::buffer::size_type;
  constexpr unsigned int invalidIndex = std::numeric_limits<unsigned int>::max();

  auto measToCluster = SG::makeHandle(m_inputMeasToClusterKey, ctx);
  ATH_CHECK(measToCluster.isValid());

  std::vector<unsigned int> clusterToMeas;
  for (unsigned int measIdx = 0; measIdx < measToCluster->size(); ++measIdx) {
    const unsigned int clusterIdx = (*measToCluster)[measIdx];
    if (clusterIdx == invalidIndex) continue;
    if (clusterIdx >= clusterToMeas.size()) clusterToMeas.resize(clusterIdx + 1, invalidIndex);
    clusterToMeas[clusterIdx] = measIdx;
  }

  const Acts::GeometryContext gctx = m_ctxProvider.getGeometryContext(ctx);

  std::vector<SG::ReadHandle<xAOD::SpacePointContainer>> spacePointHandles =
      m_inputSpacePointKeys.makeHandles(ctx);
  size_type nSpacePoints = 0;
  for (auto& handle : spacePointHandles) {
    ATH_CHECK(handle.isValid());
    nSpacePoints += handle->size();
  }
  ATH_MSG_DEBUG("Found " << nSpacePoints << " space points in "
                << spacePointHandles.size() << " containers");

  std::pmr::memory_resource* hostMR = m_MRs->hostMR();
  auto hostCopy = m_copiesTool->hostCopy(ctx);
  auto spHostBuffer = std::make_unique<traccc::edm::spacepoint_collection::buffer>(
      nSpacePoints, hostMR ? *hostMR : m_MRs->mainMR());
  hostCopy->setup(*spHostBuffer)->wait();

  // Create a "device" collection around the buffer to work on it
  traccc::edm::spacepoint_collection::device spacepoints{*spHostBuffer};

  // The strip calibrations are produced only when a consumer asks for them.
  const bool writeStripCalibrations = not m_outputStripCalibKey.empty();
  std::unique_ptr<traccc::strip_spacepoint_calibration_collection_types::buffer>
      calibHostBuffer;
  if (writeStripCalibrations) {
    calibHostBuffer = std::make_unique<
        traccc::strip_spacepoint_calibration_collection_types::buffer>(
        nSpacePoints, hostMR ? *hostMR : m_MRs->mainMR());
    hostCopy->setup(*calibHostBuffer)->wait();
  }
  traccc::strip_spacepoint_calibration_collection_types::view calibView{};
  if (writeStripCalibrations) {
    calibView = *calibHostBuffer;
  }
  traccc::strip_spacepoint_calibration_collection_types::device calibrations{
      calibView};

  auto spToContainer = std::make_unique<std::vector<unsigned int>>(nSpacePoints, invalidIndex);
  auto spToIndex = std::make_unique<std::vector<unsigned int>>(nSpacePoints, invalidIndex);

  // The traccc buffers are not default initialized: all members must be set.
  auto measurementIndexOf = [&](const xAOD::UncalibratedMeasurement* m) -> unsigned int {
    if (m == nullptr || m->index() >= clusterToMeas.size()) return invalidIndex;
    return clusterToMeas[m->index()];
  };

  xAOD::UncalibMeasType spacePointType = xAOD::UncalibMeasType::Other;
  size_type spIndex = 0;
  for (unsigned int c = 0; c < spacePointHandles.size(); ++c) {
    const xAOD::SpacePointContainer& container = *spacePointHandles[c];
    for (unsigned int j = 0; j < container.size(); ++j) {
      const xAOD::SpacePoint* xsp = container[j];
      const auto& xmeas = xsp->measurements();
      if (xmeas.empty() || xmeas.front() == nullptr) {
        ATH_MSG_FATAL("Space point " << j << " in '" << m_inputSpacePointKeys[c].key()
                      << "' has no associated measurements");
        return StatusCode::FAILURE;
      }

      const xAOD::UncalibMeasType type = xmeas.front()->type();
      if (spacePointType == xAOD::UncalibMeasType::Other) {
        spacePointType = type;
      } else if (type != spacePointType) {
        ATH_MSG_FATAL("Space point " << j << " in '" << m_inputSpacePointKeys[c].key()
                      << "' is of a different type than the previous space points, "
                      << "all input space points must be either pixel or strip");
        return StatusCode::FAILURE;
      }

      const unsigned int idx1 = measurementIndexOf(xmeas[0]);
      const unsigned int idx2 = (xmeas.size() > 1) ? measurementIndexOf(xmeas[1])
          : traccc::edm::spacepoint_collection::device::INVALID_MEASUREMENT_INDEX;
      if (idx1 == invalidIndex || (xmeas.size() > 1 && idx2 == invalidIndex)) {
        ATH_MSG_FATAL("Space point " << j << " in '" << m_inputSpacePointKeys[c].key()
                      << "' references a cluster not covered by '" << m_inputMeasToClusterKey.key() << "'");
        return StatusCode::FAILURE;
      }

      auto sp = spacepoints.at(spIndex);
      sp.measurement_index_1() = idx1;
      sp.measurement_index_2() = idx2;
      sp.global() = {xsp->x(), xsp->y(), xsp->z()};
      const Acts::Surface* surface = m_surfaceAccessor.get(xmeas.front());
      if (surface == nullptr) {
        ATH_MSG_FATAL("No ACTS surface for the measurement with identifier hash "
                      << xmeas.front()->identifierHash());
        return StatusCode::FAILURE;
      }
      // position and direction are unused by plane and disc surfaces
      const Acts::Vector2 varianceZR = spacePointVarianceZR(
          *xsp, surface->referenceFrame(gctx, Acts::Vector3::Zero(), Acts::Vector3::Zero()), m_varianceCfg);
      sp.z_variance() = static_cast<float>(varianceZR[0]);
      sp.radius_variance() = static_cast<float>(varianceZR[1]);
      if (writeStripCalibrations) {
        if (type == xAOD::UncalibMeasType::StripClusterType) {
          // Strip geometry for the strip aware triplet finding, in the global
          // frame of the space point position
          const Eigen::Vector3f outerCenter = xsp->topStripCenter();
          const Eigen::Vector3f innerHalfVector =
              xsp->bottomHalfStripLength() * xsp->bottomStripDirection();
          const Eigen::Vector3f outerHalfVector =
              xsp->topHalfStripLength() * xsp->topStripDirection();
          const Eigen::Vector3f separation = xsp->stripCenterDistance();
          calibrations[spIndex] = traccc::make_strip_spacepoint_calibration(
              {outerCenter.x(), outerCenter.y(), outerCenter.z()},
              {outerHalfVector.x(), outerHalfVector.y(), outerHalfVector.z()},
              {innerHalfVector.x(), innerHalfVector.y(), innerHalfVector.z()},
              {separation.x(), separation.y(), separation.z()});
        } else {
          // Pixel space points are not formed from a strip pair
          calibrations[spIndex] = {};
        }
      }

      (*spToContainer)[spIndex] = c;
      (*spToIndex)[spIndex] = j;
      ++spIndex;
    }
  }

  auto spHandle = SG::makeHandle(m_outputSPKey, ctx);
  if (hostMR) {
    auto deviceCopy = m_copiesTool->deviceCopy(ctx);
    auto spDeviceBuffer = std::make_unique<traccc::edm::spacepoint_collection::buffer>(
        spHostBuffer->capacity(), m_MRs->mainMR());

    // Ignore the setup event and wait() on the copy to allow parallelism.
    deviceCopy->setup(vecmem::ignore_event, *spDeviceBuffer);
    (*deviceCopy)(*spHostBuffer, *spDeviceBuffer)->wait();
    ATH_CHECK(spHandle.record(std::move(spDeviceBuffer)));
  } else {
    ATH_CHECK(spHandle.record(std::move(spHostBuffer)));
  }
  if (writeStripCalibrations) {
    auto calibHandle = SG::makeHandle(m_outputStripCalibKey, ctx);
    if (hostMR) {
      auto deviceCopy = m_copiesTool->deviceCopy(ctx);
      auto calibDeviceBuffer = std::make_unique<
          traccc::strip_spacepoint_calibration_collection_types::buffer>(
          calibHostBuffer->capacity(), m_MRs->mainMR());
      deviceCopy->setup(*calibDeviceBuffer)->ignore();
      (*deviceCopy)(*calibHostBuffer, *calibDeviceBuffer)->wait();
      ATH_CHECK(calibHandle.record(std::move(calibDeviceBuffer)));
    } else {
      ATH_CHECK(calibHandle.record(std::move(calibHostBuffer)));
    }
  }

  auto spToContainerHandle = SG::makeHandle(m_outputSPContainerKey, ctx);
  ATH_CHECK(spToContainerHandle.record(std::move(spToContainer)));
  auto spToIndexHandle = SG::makeHandle(m_outputSPIndexKey, ctx);
  ATH_CHECK(spToIndexHandle.record(std::move(spToIndex)));

  m_nSpacePoints += nSpacePoints;

  ATH_MSG_DEBUG("Wrote " << nSpacePoints << " spacepoints to '"
                << m_outputSPKey.key() << "'");
  return StatusCode::SUCCESS;
}

StatusCode xAODToTracccSpacePointConverterAlg::finalize()
{
  ATH_MSG_DEBUG("Finalizing.");

  ATH_MSG_INFO("Converted total number of space points = " << m_nSpacePoints);

  return StatusCode::SUCCESS;
}

} // namespace ActsTrk
