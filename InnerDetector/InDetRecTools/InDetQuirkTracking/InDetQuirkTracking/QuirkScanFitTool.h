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
   * points.
   *
   * Starting points come from the principal axes of the space point positions
   * and a scan of the tension over [LogSigmaLo, LogSigmaHi], so no momentum
   * seed and no value of the tension are required. The vertex is an input and
   * is not fitted.
   */
  class QuirkScanFitTool : public extends<AthAlgTool, IQuirkTrackFinderTool> {
  public:
    using extends::extends;
    virtual ~QuirkScanFitTool() = default;

    virtual StatusCode initialize() override;

    virtual StatusCode findQuirkTracks(const std::vector<QuirkSpacePoint>& sp1,
                                       const std::vector<QuirkSpacePoint>& sp2,
                                       const Amg::Vector3D& vertexMm,
                                       int pdgId1, int pdgId2,
                                       xAOD::TrackParticleContainer& container,
                                       QuirkFitResult& result) const override;

    virtual StatusCode sampleTrajectories(const Amg::Vector3D& p1MeV,
                                          const Amg::Vector3D& p2MeV,
                                          const Amg::Vector3D& vertexMm,
                                          std::vector<Amg::Vector3D>& path1,
                                          std::vector<Amg::Vector3D>& path2) const override;

  private:
    // Without a field the trajectory depends only on Lambda^2/m and the mass
    // is a choice of units. The field breaks that scaling.
    Gaudi::Property<double> m_massGeV{this, "QuirkMassGeV", 100.,
        "starting value of the fitted mass, or the unit mass when the field "
        "is zero"};
    Gaudi::Property<bool> m_fitMass{this, "FitMass", true,
        "fit log10(m) as an eighth parameter. Requires a non-zero field"};

    Gaudi::Property<double> m_logSigmaLo{this, "LogSigmaLo", 1.8,
        "Low end of the tension bracket, log10(sigma / MeV per mm)"};
    Gaudi::Property<double> m_logSigmaHi{this, "LogSigmaHi", 4.2,
        "High end of the tension bracket"};
    Gaudi::Property<int> m_nSigma{this, "NSigmaRungs", 8,
        "Tension rungs, walked warm started"};
    Gaudi::Property<int> m_nSigmaEscalate{this, "NSigmaEscalate", 48,
        "Rungs for a second pass, run only above EscalateChi2. 0 disables it"};
    Gaudi::Property<double> m_escalateChi2{this, "EscalateChi2", 2.0,
        "First pass chi2/ndof above which the second pass runs"};

    Gaudi::Property<std::vector<double>> m_gbList{this, "BoostSeeds",
        {0.4, 0.8, 1.6}, "gamma*beta values used to build starting points"};
    Gaudi::Property<std::vector<double>> m_phiList{this, "PhaseSeeds",
        {0.5, 1.1, 1.7, 2.3}, "Oscillation phases used to build starting points"};
    Gaudi::Property<int> m_nKeep{this, "NKeep", 4,
        "Starting points carried from the coarse scan into the fine fit"};

    Gaudi::Property<double> m_bz{this, "SolenoidTesla", 2.0,
        "Constant axial field over the tracking volume. Zero uses the field "
        "free closed form"};
    Gaudi::Property<bool> m_coarseFieldFree{this, "CoarseFieldFree", true,
        "Run the multistart field free and switch the field on for the fine fit"};
    Gaudi::Property<double> m_coarseDtField{this, "CoarseFieldStepMm", 1.0,
        "Integration step for the coarse scan when the field is on"};
    Gaudi::Property<double> m_fineDtField{this, "FineFieldStepMm", 0.2,
        "Integration step for the fine fit when the field is on"};

    // Crossings are solved for, so the chi2 does not depend on these.
    Gaudi::Property<double> m_coarseBracketMm{this, "CoarseBracketMm", 10.0,
        "Bracketing step for the coarse crossing solver"};
    Gaudi::Property<double> m_fineBracketMm{this, "FineBracketMm", 2.0,
        "Bracketing step for the fine crossing solver"};
    Gaudi::Property<int> m_maxNfev{this, "MaxNfevCoarse", 40,
        "Iteration budget per coarse starting point"};
    Gaudi::Property<int> m_maxNfevFine{this, "MaxNfevFine", 400,
        "Iteration budget for the fine fit"};

    Gaudi::Property<double> m_rMaxMm{this, "VolumeRMaxMm", 1150.,
        "Trace until the pair has left this radius"};
    Gaudi::Property<double> m_zMaxMm{this, "VolumeZMaxMm", 3000.,
        "Trace until the pair has left this |z|"};
    Gaudi::Property<double> m_minSigmaMm{this, "MinSigmaMm", 0.01,
        "Floor on a per hit sigma. Some pixel covariances are exactly zero"};
    Gaudi::Property<double> m_stripSigmaInflate{this, "StripSigmaInflateMm", 0.,
        "Extra sigma in quadrature on the z error of a strip space point"};
    Gaudi::Property<unsigned int> m_minHits{this, "MinHitsPerQuirk", 4,
        "Give up below this many space points on either quirk"};
  };

}  // namespace InDet

#endif
