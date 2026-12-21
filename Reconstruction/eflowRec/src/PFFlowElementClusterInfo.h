/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EFLOWREC_PFFLOWELEMENTCLUSTERINFO_H
#define EFLOWREC_PFFLOWELEMENTCLUSTERINFO_H

#include "AthContainers/Accessor.h"
#include "xAODCaloEvent/CaloCluster.h"
#include "xAODPFlow/FEHelpers.h"
#include "xAODPFlow/FlowElement.h"

#include <array>

namespace PFFlowElementClusterInfo {

  /** Multiply the energy-valued cluster decorations of a FlowElement by a
      factor. Of what addNeutralClusterInformation (below) writes, these are
      the 28 sampling energies LAYERENERGY_<sampling>, LAYERENERGY_TILE0
      (TileBar0 + TileExt0), and the moments ENG_POS, ENG_BAD_CELLS and
      ENG_CALIB_TOT. Its other entries (positions, widths, counts, fractions,
      qualities, EM_PROBABILITY, timing) do not scale with the energy and are
      left as they are. The list follows from what is written, not from a
      model: it is for any FlowElement that carries a share of its cluster. */
  inline void scaleClusterEnergies(xAOD::FlowElement& thisFE, float factor) {
    using Acc = SG::Accessor<float>;
    static const std::array<Acc, 32> energies{{
      // the samplings of FEHelpers::FillNeutralFlowElements::addStandardSamplingEnergies
      Acc("LAYERENERGY_PreSamplerB"), Acc("LAYERENERGY_EMB1"), Acc("LAYERENERGY_EMB2"), Acc("LAYERENERGY_EMB3"),
      Acc("LAYERENERGY_PreSamplerE"), Acc("LAYERENERGY_EME1"), Acc("LAYERENERGY_EME2"), Acc("LAYERENERGY_EME3"),
      Acc("LAYERENERGY_HEC0"), Acc("LAYERENERGY_HEC1"), Acc("LAYERENERGY_HEC2"), Acc("LAYERENERGY_HEC3"),
      Acc("LAYERENERGY_TileBar0"), Acc("LAYERENERGY_TileBar1"), Acc("LAYERENERGY_TileBar2"),
      Acc("LAYERENERGY_TileGap1"), Acc("LAYERENERGY_TileGap2"), Acc("LAYERENERGY_TileGap3"),
      Acc("LAYERENERGY_TileExt0"), Acc("LAYERENERGY_TileExt1"), Acc("LAYERENERGY_TileExt2"),
      Acc("LAYERENERGY_FCAL0"), Acc("LAYERENERGY_FCAL1"), Acc("LAYERENERGY_FCAL2"),
      Acc("LAYERENERGY_MINIFCAL0"), Acc("LAYERENERGY_MINIFCAL1"), Acc("LAYERENERGY_MINIFCAL2"),
      Acc("LAYERENERGY_MINIFCAL3"),
      // TileBar0 + TileExt0, written below
      Acc("LAYERENERGY_TILE0"),
      // the energy-valued moments of addStandardMoments and addStandardCalHitMoments
      Acc("ENG_POS"), Acc("ENG_BAD_CELLS"), Acc("ENG_CALIB_TOT")
    }};
    for (const SG::Accessor<float>& energy : energies) {
      if (energy.isAvailable(thisFE)) energy(thisFE) *= factor;
    }
  }

  /** Decorate a neutral FlowElement with the moments, sampling energies, tile0
      energy and timing of its cluster. Shared by the algorithms that make
      neutral FlowElements, so they all carry the same cluster information.
      energyScale multiplies the energy-valued ones (see scaleClusterEnergies):
      the share of the cluster's energy the FlowElement carries, so that
      FlowElements sharing a cluster do not count its energy twice. */
  inline void addNeutralClusterInformation(xAOD::FlowElement& thisFE,
                                           const xAOD::CaloCluster& cluster,
                                           bool useCalibHitTruth,
                                           float energyScale = 1.f) {
    FEHelpers::FillNeutralFlowElements FEFiller;
    FEFiller.addStandardMoments(thisFE,cluster);

    if (useCalibHitTruth) FEFiller.addStandardCalHitMoments(thisFE,cluster);

    FEFiller.addStandardSamplingEnergies(thisFE,cluster);

    float layerEnergy_TileBar0 = cluster.eSample(xAOD::CaloCluster::CaloSample::TileBar0);
    float layerEnergy_TileExt0 = cluster.eSample(xAOD::CaloCluster::CaloSample::TileExt0);
    const static SG::Accessor<float> accFloatTIle0E("LAYERENERGY_TILE0");
    accFloatTIle0E(thisFE) = layerEnergy_TileBar0 + layerEnergy_TileExt0;

    const static SG::Accessor<float> accFloatTiming("TIMING");
    accFloatTiming(thisFE) = cluster.time();

    if (energyScale != 1.f) scaleClusterEnergies(thisFE, energyScale);
  }

}

#endif
