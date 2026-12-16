/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef INDETQUIRKTRACKING_QUIRKTRACKFINDERALG_H
#define INDETQUIRKTRACKING_QUIRKTRACKFINDERALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/WriteDecorHandleKey.h"
#include "StoreGate/WriteHandleKey.h"

#include "xAODTracking/TrackParticleContainer.h"

#include "InDetQuirkTracking/IQuirkCandidateSelectorTool.h"
#include "InDetQuirkTracking/IQuirkTrackFinderTool.h"
#include "InDetRecToolInterfaces/IInDetHardScatterSelectionTool.h"

namespace InDet {

  /**
   * Fits the quirk pair candidates of an event and records them as
   * TrackParticles.
   *
   * Candidates come from an IQuirkCandidateSelectorTool. The trajectory starts
   * at the primary vertex of the event.
   */
  class QuirkTrackFinderAlg : public AthReentrantAlgorithm {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;

    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    ToolHandle<IQuirkCandidateSelectorTool> m_selector{this, "CandidateSelector",
        "", "builds the quirk pair candidates of the event"};

    ToolHandle<IQuirkTrackFinderTool> m_finder{this, "QuirkTrackFinderTool",
        "InDet::QuirkScanFitTool/QuirkScanFitTool"};

    ToolHandle<IInDetHardScatterSelectionTool> m_hardScatter{this,
        "HardScatterSelectionTool",
        "InDet::InDetHardScatterSelectionTool/HardScatterSelectionTool",
        "selects the vertex the trajectory starts at"};

    SG::WriteHandleKey<xAOD::TrackParticleContainer> m_outKey{this,
        "OutputTracks", "InDetQuirkTrackParticles",
        "output quirk TrackParticle container"};

    // The defining parameters of a TrackParticle describe a helix and are not
    // meaningful for this trajectory, so what the fit determines is written as
    // decorations. A quirkPair prefix marks a property of the pair, written
    // identically on both tracks, which must not be summed over them.
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decLambda{this,
        "LambdaDecoration", m_outKey, "quirkPairLambda",
        "confinement scale, eV"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decMass{this,
        "MassDecoration", m_outKey, "quirkPairMass", "mass the fit used, GeV"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decLogSigma{this,
        "LogSigmaDecoration", m_outKey, "quirkPairLogSigma",
        "log10 of the string tension in MeV per mm"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decChi2{this,
        "Chi2Decoration", m_outKey, "quirkPairChi2", "chi2 of the pair fit"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNdof{this,
        "NdofDecoration", m_outKey, "quirkPairNdof", "degrees of freedom"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decChi2Own{this,
        "Chi2QuirkDecoration", m_outKey, "quirkChi2Own",
        "this quirk's share of the pair chi2"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNsp{this,
        "NSpacePointsDecoration", m_outKey, "quirkNSpacePoints",
        "space points assigned to this quirk"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNpix{this,
        "NPixelSpacePointsDecoration", m_outKey, "quirkNPixelSpacePoints",
        "pixel space points assigned to this quirk"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNstrip{this,
        "NStripSpacePointsDecoration", m_outKey, "quirkNStripSpacePoints",
        "strip space points assigned to this quirk"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decMeanResidual{this,
        "MeanResidualDecoration", m_outKey, "quirkMeanResidual",
        "mean 3D distance of this quirk's space points to its path, mm"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNstart{this,
        "NStartingPointsDecoration", m_outKey, "quirkPairNStartingPoints",
        "starting points the multistart search used"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decPartner{this,
        "PartnerDecoration", m_outKey, "quirkPartnerIndex",
        "index of the other quirk of the pair in this container"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decDriftPhi{this,
        "DriftPhiDecoration", m_outKey, "quirkPairDriftPhi",
        "phi of the pair drift axis from the space points"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decDriftEta{this,
        "DriftEtaDecoration", m_outKey, "quirkPairDriftEta",
        "eta of the pair drift axis from the space points"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNormalX{this,
        "NormalXDecoration", m_outKey, "quirkPairNormalX",
        "x of the unit normal to the pair plane"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNormalY{this,
        "NormalYDecoration", m_outKey, "quirkPairNormalY",
        "y of the unit normal to the pair plane"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decNormalZ{this,
        "NormalZDecoration", m_outKey, "quirkPairNormalZ",
        "z of the unit normal to the pair plane"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decAmplitude{this,
        "AmplitudeDecoration", m_outKey, "quirkPairAmplitude",
        "90% quantile of the excursion from the drift axis, mm"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decRmsDrift{this,
        "RmsDriftDecoration", m_outKey, "quirkPairRmsDrift",
        "RMS from the vertex along the drift axis, mm"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decRmsTransverse{this,
        "RmsTransverseDecoration", m_outKey, "quirkPairRmsTransverse",
        "RMS from the vertex across the drift axis in the plane, mm"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_decRmsNormal{this,
        "RmsNormalDecoration", m_outKey, "quirkPairRmsNormal",
        "RMS from the vertex along the plane normal, mm"};
  };

}  // namespace InDet

#endif
