/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef INDETQUIRKTRACKING_QUIRKSCANFITTOOL_H
#define INDETQUIRKTRACKING_QUIRKSCANFITTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "InDetQuirkTracking/IQuirkTrackFinderTool.h"

namespace InDet {

  /**
   * Fits the two momenta and log10 of the string tension to two sets of space
   * points, with the mass held fixed.
   *
   * Starting points come from the principal axes of the space point positions
   * and a scan of sigma/m over [LogSigmaOverMassLo, LogSigmaOverMassHi], so
   * no momentum seed and no value of the tension are required. The mass and
   * the vertex are inputs and are not fitted.
   */
  class QuirkScanFitTool : public extends<AthAlgTool, IQuirkTrackFinderTool> {
  public:
    using extends::extends;
    virtual ~QuirkScanFitTool() = default;

    virtual StatusCode findQuirkTracks(const std::vector<QuirkSpacePoint>& sp1,
                                       const std::vector<QuirkSpacePoint>& sp2,
                                       const Amg::Vector3D& vertexMm,
                                       QuirkFitResult& result) const override;

  private:
    Gaudi::Property<double> m_massGeV{this, "QuirkMassGeV", 100.,
        "Quirk mass the fit uses, held fixed. Sets the scale of p and Lambda"};

    Gaudi::Property<double> m_logSigmaOverMassLo{this, "LogSigmaOverMassLo", -3.2,
        "Lower end of the tension scan, log10(sigma/m) with sigma in MeV/mm and m in MeV"};
    Gaudi::Property<double> m_logSigmaOverMassHi{this, "LogSigmaOverMassHi", -0.8,
        "Upper end of the tension scan, log10(sigma/m)"};
    Gaudi::Property<int> m_nSigma{this, "NSigmaRungs", 8,
        "Tension rungs, walked warm started"};
    Gaudi::Property<std::vector<double>> m_gbList{this, "BoostSeeds",
        {0.4, 0.8, 1.6}, "gamma*beta values used to build starting points"};
    Gaudi::Property<std::vector<double>> m_phiList{this, "PhaseSeeds",
        {0.5, 1.1, 1.7, 2.3}, "Oscillation phases used to build starting points"};
    Gaudi::Property<int> m_nKeep{this, "NKeep", 2,
        "Starting points carried from the coarse scan into the fine fit"};
    Gaudi::Property<int> m_maxNfev{this, "MaxNfevCoarse", 10,
        "Iteration budget per coarse annealing stage"};
    Gaudi::Property<int> m_maxNfevFine{this, "MaxNfevFine", 200,
        "Iteration budget per fine annealing stage"};
    Gaudi::Property<double> m_coarseStepMm{this, "CoarseStepMm", 10.0,
        "Sampling step along the path in the coarse scan"};
    Gaudi::Property<double> m_fineStepMm{this, "FineStepMm", 2.0,
        "Sampling step along the path in the fine fit"};

    Gaudi::Property<double> m_rMaxMm{this, "VolumeRMaxMm", 1150.,
        "Follow the pair until it has left this radius"};
    Gaudi::Property<double> m_zMaxMm{this, "VolumeZMaxMm", 3000.,
        "Follow the pair until it has left this |z|"};
    Gaudi::Property<double> m_normalSigmaMm{this, "NormalSigmaMm", 1.0,
        "Resolution along the sensor normal in the closest approach metric"};
    Gaudi::Property<double> m_minSigmaMm{this, "MinSigmaMm", 0.01,
        "Floor on a per hit sigma. Some pixel covariances are exactly zero"};
    Gaudi::Property<unsigned int> m_minHits{this, "MinHitsPerQuirk", 4,
        "Give up below this many space points on either quirk"};
  };

}  // namespace InDet

#endif
