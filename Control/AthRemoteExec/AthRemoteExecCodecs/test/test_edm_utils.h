
/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ATHREMOTEEXECCODECS_TEST_EDM_UTILS_H
#define ATHREMOTEEXECCODECS_TEST_EDM_UTILS_H

/**
 * @file test_xaod_utils.h
 * @brief Everything that's needed to test xAOD codec implemented in this package.
 */

#include <AthContainers/DataVector.h>
#include <AthLinks/ElementLink.h>
#include <AthRemoteExecCodecs/RawEventCache.h>
#include <AthRemoteExecCore/PayloadCodecBase.h>
#include <AthenaBaseComps/AthReentrantAlgorithm.h>
#include <AthenaKernel/CLASS_DEF.h>
#include <ByteStreamCnvSvcBase/IROBDataProviderSvc.h>
#include <Gaudi/Property.h>
#include <GaudiKernel/ServiceHandle.h>
#include <LArRawEvent/LArRawChannelContainer.h>
#include <SGTools/StlVectorClids.h>
#include <StoreGate/ReadHandleKey.h>
#include <StoreGate/WriteHandleKey.h>
#include <xAODTracking/TrackParticleAuxContainer.h>
#include <xAODTracking/TrackParticleContainer.h>
#include <xAODTruth/TruthParticle.h>

#include <atomic>
#include <string>
#include <vector>

// The HLT serialiser needs a CLID for every dynamic aux variable type it streams.
CLASS_DEF(std::vector<ElementLink<DataVector<Trk::Track>>>, 132481099, 1);

namespace AthRemoteExec {

/// Server side: deep-copy the deserialised container and decorate every track
/// with its pt expressed in GeV. The decoration exists nowhere in the input
/// file, so seeing it on the client proves the dynamic auxiliary data crossed
/// the wire.
class test_TrackParticleDecorateAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  SG::WriteHandleKey<xAOD::TrackParticleContainer> m_copy{this, "Copy", "InDetTrackParticlesCopy",
                                                          "The decorated deep copy"};
  SG::WriteHandleKey<xAOD::TrackParticleAuxContainer> m_copyAux{this, "CopyAux", "InDetTrackParticlesCopyAux.",
                                                                "Aux store of the decorated deep copy"};
  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_original{this, "Original", "InDetTrackParticles",
                                                             "The deserialised container to copy"};
  Gaudi::Property<std::string> m_decoration{this, "Decoration", "TrackPtGeV", "Name of the pt-in-GeV decoration"};
};

/// Client side: verify the container that came back. The decorated copy must
/// carry the decoration on every track, with values matching the original's pt,
/// and as many tracks as the original container.
class test_TrackParticleVerifyAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;
  virtual StatusCode finalize() override;

private:
  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_original{this, "Original", "InDetTrackParticles",
                                                             "The original container from the input"};
  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_copy{this, "Copy", "InDetTrackParticlesCopy",
                                                         "The decorated copy that came back"};
  Gaudi::Property<std::string> m_decoration{this, "Decoration", "TrackPtGeV", "Name of the pt-in-GeV decoration"};

  mutable std::atomic<size_t> m_checked{0};
};

/// Client side: verify the container that came back. Every channel must match
/// the original's identifier, energy, time, quality, provenance and gain
/// exactly, and the containers must have the same size.
class test_LArRawChannelsVerifyAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;
  virtual StatusCode finalize() override;

private:
  SG::ReadHandleKey<LArRawChannelContainer> m_original{this, "Original", "LArRawChannels",
                                                       "The original container from the input"};
  SG::ReadHandleKey<LArRawChannelContainer> m_returned{this, "Returned", "Returned_LArRawChannels",
                                                       "The container that came back"};

  mutable std::atomic<size_t> m_checked{0};
};
}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECCODECS_TEST_EDM_UTILS_H
