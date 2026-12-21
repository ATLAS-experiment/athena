/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef DECORATOR_ALG_H
#define DECORATOR_ALG_H

#include "FlavorTagInference/InputDependency.h"

#include "AthenaBaseComps/AthReentrantAlgorithm.h"

#include "xAODEgamma/ElectronContainer.h"
#include "xAODMuon/MuonContainer.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODBase/IParticleContainer.h"

#include "StoreGate/WriteDecorHandleKey.h"
#include "StoreGate/ReadDecorHandleKey.h"

namespace FlavorTagInference {
  template <typename CONTAINER, typename DECORATOR, typename CONSTITUENTS>
  class DecoratorAlg : public AthReentrantAlgorithm
  {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;
    using ExtraDependencies = std::set<std::string>;
    virtual StatusCode initialize() override;
    virtual StatusCode initializeInternal(ExtraDependencies = {});
    virtual StatusCode execute(const EventContext& cxt) const override;
    virtual StatusCode finalize() override;
  protected:
    SG::ReadHandleKey<CONTAINER> m_containerKey {
      this, "container", "", "Key for the input collection"};
    InputDependency<CONSTITUENTS> m_constituents{
      this, "constituentContainer", "Key for track inputs container"};
    InputDependency<xAOD::ElectronContainer> m_electrons{
      this, "electronContainer", "key for input electron container"};
    InputDependency<xAOD::MuonContainer> m_muons{
      this, "muonContainer", "key for input muon container"};
    InputDependency<xAOD::TrackParticleContainer> m_muonTracks{
      this, "muonTrackContainer", "key for the container of the muons' ID tracks"};
    // same type as CaloChargedFlowDecoratorAlg writes
    InputDependency<xAOD::IParticleContainer> m_caloClusters{
      this, "caloClusterContainer", "key for input calo cluster container"};
    Gaudi::Property<std::vector<std::string>> m_undeclaredReadDecorKeys {
      this, "undeclaredReadDecorKeys", {},
      "List of read handles that we don't read, e.g. static variables" };

    ToolHandle<DECORATOR> m_decorator{
      this, "decorator", "", "Decorator tool"};

    // Keys to keep track of the inputs / outputs
    std::vector<SG::ReadDecorHandleKey<CONTAINER>> m_aux;
    std::vector<SG::WriteDecorHandleKey<CONTAINER>> m_decor;

    // aux ids (to lock)
    std::vector<SG::auxid_t> m_auxids;
  };
}

#include "DecoratorAlg.icc"

#endif
