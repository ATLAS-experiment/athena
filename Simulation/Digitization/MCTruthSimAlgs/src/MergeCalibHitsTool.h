/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MCTRUTHSIMALGS_MERGECALIBHITSTOOL_H
#define MCTRUTHSIMALGS_MERGECALIBHITSTOOL_H

#include "PileUpTools/PileUpToolBase.h"

#include "GaudiKernel/ServiceHandle.h"
#include "PileUpTools/PileUpMergeSvc.h"
#include "CaloSimEvent/CaloCalibrationHitContainer.h"
#include "AtlasHepMC/GenEvent_fwd.h"

#include <memory>
#include <vector>
#include <string>

/** @class MergeCalibHitsTool
 *  @brief an algorithm to copy in the overlayed store the calib hits from the signal event
 *
 *  Optionally (KeepPileUpHits) the calib hits of the in-time pile-up collisions, except
 *  dead material, are copied into separate containers <name>_PU, with particle ID
 *  unique ID + k * PileUpIdStride, k being the position of the collision in the merged
 *  McEventCollection. The collision number is kept in the particle ID because the
 *  persistent format has no event index. Pile-up hits below the energy thresholds
 *  are not copied.
 *
 *  $Id:
 *  @author Guillaume Unal (from Paolo's MergeMcEventCollection)
 *
 */
class MergeCalibHitsTool : public PileUpToolBase {
public:
  MergeCalibHitsTool(const std::string& type,
                     const std::string& name,
                     const IInterface* parent);
  ///called before the event loop
  virtual StatusCode initialize() override final;
  ///called before the subevts loop. Not (necessarily) able to access
  ///SubEvents
  virtual StatusCode prepareEvent(const EventContext& ctx, unsigned int nInputEvents) override final;
  ///called at the end of the subevts loop. Not (necessarily) able to access
  ///SubEvents
  virtual StatusCode mergeEvent(const EventContext& ctx) override final;
  ///called for each active bunch-crossing to process current SubEvents
  /// bunchXing is in ns
  virtual StatusCode processBunchXing(int bunchXing,
                                      SubEventIterator bSubEvents,
                                      SubEventIterator eSubEvents) override final;
  /// return false if not interested in  certain xing times (in ns)
  /// implemented by default in PileUpToolBase as FirstXing<=bunchXing<=LastXing
  // virtual bool toProcess(int bunchXing) const;

  /**  @brief Propagate the Calib Hit Containers to the output
       StoreGate
  */
  virtual StatusCode processAllSubEvents(const EventContext& ctx) override final;

private:
  /// Particle ID stored for a pile-up hit of collision k, from the particle's unique ID in genEvt;
  /// hits without truth link are unchanged
  int encodePileUpId(int barcode, unsigned int k, const HepMC::GenEvent* genEvt);

  Gaudi::Property<bool> m_oldFormat{this, "OldFormat", false, ""};
  Gaudi::Property<bool> m_keepPileUp{this, "KeepPileUpHits", false,
      "Also copy the in-time pile-up calibration hits (except dead material) into <name>_PU containers"};
  Gaudi::Property<unsigned int> m_pileUpIdStride{this, "PileUpIdStride", 1000000,
      "Pile-up hits store unique ID + k * PileUpIdStride for in-time pile-up collision k"};
  Gaudi::Property<std::string> m_truthCollInputKey{this, "TruthCollInputKey", "TruthEvent",
      "Truth collection of the pile-up events, used to find the unique IDs of the pile-up particles"};
  Gaudi::Property<double> m_puActiveThreshold{this, "PileUpActiveHitEnergyThreshold", 0.,
      "Minimum visible (EM + nonEM) energy of a pile-up hit in an active container to be kept"};
  Gaudi::Property<double> m_puInactiveThreshold{this, "PileUpInactiveHitEnergyThreshold", 0.,
      "Minimum visible (EM + nonEM) energy of a pile-up hit in an inactive container to be kept"};
  ServiceHandle<PileUpMergeSvc> m_pMergeSvc{this, "PileUpMergeSvc", "PileUpMergeSvc", ""};
  bool m_firstSubEvent{true};
  std::vector<std::unique_ptr<CaloCalibrationHitContainer>> m_outputContainers;
  /// Output containers for the in-time pile-up hits
  std::vector<std::unique_ptr<CaloCalibrationHitContainer>> m_outputContainersPU;
  std::vector<std::string> m_CalibrationHitContainer;
  /// Dead-material containers (not copied for pile-up)
  std::vector<bool> m_isDeadMaterial;
  /// Energy threshold for pile-up hits, per container
  std::vector<double> m_puThreshold;
  /// In-time pile-up collisions seen in the current event
  unsigned int m_nPileUpSeen{0};
  /// Pile-up hits without a particle with a unique ID below PileUpIdStride in the current event
  unsigned int m_nBadPileUpIds{0};
  /// Largest container the persistent format can store (25-bit float count, 4 floats per hit)
  static constexpr std::size_t s_maxHitsPerContainer = ((std::size_t{1} << 25) - 1) / 4;
};
#endif //MCTRUTHSIMALGS_MERGECALIBHITSTOOL_H
