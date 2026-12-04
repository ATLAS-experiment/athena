/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONBUCKETDUMP_TRACKCANDIDATEDUMPERALG_H
#define MUONBUCKETDUMP_TRACKCANDIDATEDUMPERALG_H

#include "AthenaBaseComps/AthHistogramAlgorithm.h"
#include "StoreGate/ReadHandleKey.h"

#include "ActsEvent/TrackContainer.h"
#include "ActsGeometryInterfaces/GeometryContext.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonInferenceInterfaces/SegmentEdgeGraphData.h"
#include "MuonInferenceInterfaces/TrackCandidateData.h"
#include "MuonInferenceInterfaces/TrackGraphBuilder.h"
#include "MuonReadoutGeometryR4/MuonDetectorManager.h"
#include "MuonRecToolInterfacesR4/ITrackSeedingTool.h"
#include "MuonTesterTree/MuonTesterTree.h"
#include "xAODMuon/MuonSegmentContainer.h"
#include "xAODMuonSimHit/MuonSimHit.h"

#include <atomic>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace MuonR4 {

/** @brief Dumps every track candidate (= one MlMsTrackSeed seed) as its own graph, built with the
 *         inference's TrackGraphBuilder from the edge-classifier graph, for the training of the
 *         track regressor. The graph is the classifier's: its node features, its candidate edges and
 *         (by default) the edge features the classifier model consumed, so a regressor trained on it
 *         reuses them at inference. One tree entry per event; a training sample is one candidate:
 *           - cand_*: one entry per candidate (labels, fit outcome, regressor prediction)
 *           - node_* / edge_*: the candidate graphs, concatenated; node_cand / edge_cand give the
 *             candidate, edge_src / edge_dst are node indices local to the candidate
 *           - truth_*: the truth particles that own a candidate, indexed by cand_truthIdx
 *  Labels: the owner is the truth particle with most segments if it has >= 2 of them (the
 *  regressor diagnostics' convention); purity = owner segments / candidate segments,
 *  completeness = owner segments in the candidate / owner segments in the segment container.
 *  Targets: q/pT, eta, phi at the production vertex and q/p at the owner's first MS sim hit (truth_*);
 *  per candidate, the owner's truth where the regressed q/p is used (cand_truthMs_*): at its earliest
 *  sim hit among the candidate's segments, i.e. at the seed's front segment where the start
 *  parameters of the fit are defined (q/p, q*pT, direction, position). Per node, the truth of the
 *  segment's own particle at its earliest sim hit in it (node_truth_*).
 *  Fit outcome: the candidate's private fit marker (see MuonML::TrackCandidate); the k-th fitted
 *  candidate is the k-th track of TrackKey.
 *  Sources (cand_source): 0 = the MlMsTrackSeeder seeds that MsTrackFindingAlg fits (fit outcome
 *  known); 1 = the seeds of StandardSeeder, a private copy of the standard seeder run on the same
 *  segments by this alg only (no fit: cand_fitted = 0; cand_duplicateOf = the source-0 candidate
 *  with the same segment set, -1 if none). Every candidate carries the standard seeder's start
 *  parameters (cand_start_*) and every edge the edge classifier's score (edge_classifierScore). */
class TrackCandidateDumperAlg : public AthHistogramAlgorithm {
public:
  using AthHistogramAlgorithm::AthHistogramAlgorithm;
  ~TrackCandidateDumperAlg() override = default;

  StatusCode initialize() override final;
  StatusCode execute(const EventContext& ctx) override final;
  StatusCode finalize() override final;

private:
  SG::ReadHandleKey<MuonML::TrackCandidateData> m_candidateKey{
      this, "CandidateKey", "MlTrackCandidates", "MlMsTrackSeeder.CandidateOutputKey"};
  SG::ReadHandleKey<MuonML::SegmentEdgeGraphData> m_graphKey{
      this, "SegmentGraphKey", "MlSegmentEdgeGraph", "SegmentEdgeInferenceAlg.GraphOutputKey"};
  SG::ReadHandleKey<xAOD::MuonSegmentContainer> m_segmentKey{
      this, "SegmentKey", "MsSegments", "Segments of the event (completeness denominator)"};
  SG::ReadHandleKey<ActsTrk::TrackContainer> m_trackKey{
      this, "TrackKey", "MuonMsTracks", "MsTrackFindingAlg output tracks (fit outcome)"};
  ActsTrk::GeoContextReadKey_t m_geoCtxKey{
      this, "AlignmentKey", "ActsAlignment", "Geometry context: global position/direction of the truth sim hits"};
  const MuonGMR4::MuonDetectorManager* m_detMgr{nullptr};

  Gaudi::Property<std::string> m_graphSpec{
      this, "GraphDefinition", "seed/classifier/0/0",
      "Candidate graph definition, as MlMsTrackSeeder.RegressorGraph"};
  Gaudi::Property<std::vector<std::string>> m_nodeFeatureNames{
      this, "NodeFeatureNames",
      {"segmentPositionX_m", "segmentPositionY_m", "segmentPositionZ_m",
       "segmentDirectionX", "segmentDirectionY", "segmentDirectionZ",
       "bucket_chamberIndex", "bucket_layers", "bucket_sector", "bucket_segments"},
      "Node feature order of the dump (= the regressor's x_feature_names); branches node_<name>"};
  Gaudi::Property<std::vector<std::string>> m_edgeFeatureNames{
      this, "EdgeFeatureNames",
      {"deltaR_m", "meanR_deltaPhi_m", "deltaPositionZ_m",
       "distance_m", "cos_opening_angle", "min_abs_cos_dir_displacement", "same_sector"},
      "The 7 edge features of the dump, branches edge_<name>: the edge classifier model's own "
      "(SegmentEdgeGraphData::edgeFeatureNames; default: v2, the current model's), read from the "
      "classifier graph, or the v1 set (deltaPositionX_m ... same_chamber, same_sector)"};
  Gaudi::Property<bool> m_isMC{this, "isMC", true, "Write the truth labels"};
  ToolHandle<MuonR4::ITrackSeedingTool> m_stdSeeder{
      this, "StandardSeeder", "",
      "Optional private standard seeder (MsTrackSeederTool): its seeds are dumped as source 1"};

  /// One candidate to dump, from either source
  struct Candidate {
    std::vector<const xAOD::MuonSegment*> segments{};
    bool barrel{false};
    bool startParsOk{false};
    float startQOverP{0.f};
    float startEta{0.f};
    float startPhi{0.f};
    std::uint8_t source{0};
    bool fitted{false};
    std::int16_t duplicateOf{-1};
    bool hasPrediction{false};
    float predPtq{0.f};
    float predEta{0.f};
    float predPhi{0.f};
  };
  /// The standard seeder's seeds of the event, with their start parameters
  StatusCode standardCandidates(const EventContext& ctx, std::vector<Candidate>& out) const;

  /// Truth of a particle at one of its sim hits
  struct HitTruth {
    float p{-1.f};                             //!< momentum [GeV]
    Amg::Vector3D pos{Amg::Vector3D::Zero()};  //!< global position [mm]
    Amg::Vector3D dir{Amg::Vector3D::Zero()};  //!< global unit direction
  };
  /// Momentum, global position and global direction at a sim hit (local frame of its readout element)
  HitTruth hitTruth(const ActsTrk::GeometryContext& gctx, const xAOD::MuonSimHit& hit);

  /// Node label: truth of the segment's own particle at its earliest sim hit in the segment
  /// (NaN = no truth particle / no sim hit)
  struct NodeTruth {
    float p{std::numeric_limits<float>::quiet_NaN()};       //!< [GeV]
    float qOverP{std::numeric_limits<float>::quiet_NaN()};  //!< [1/GeV]
    float eta{std::numeric_limits<float>::quiet_NaN()};
    float phi{std::numeric_limits<float>::quiet_NaN()};
  };

  MuonML::TrackGraph::Options m_opt{};

  MuonVal::MuonTesterTree m_tree{"TrackCandidates", "TrackCandidateDump"};

  // per candidate
  MuonVal::VectorBranch<uint16_t>& m_candNSeg{m_tree.newVector<uint16_t>("cand_nSegments")};
  MuonVal::VectorBranch<uint8_t>& m_candNStations{m_tree.newVector<uint8_t>("cand_nStations")};
  MuonVal::VectorBranch<uint16_t>& m_candNNodes{m_tree.newVector<uint16_t>("cand_nNodes")};
  MuonVal::VectorBranch<uint16_t>& m_candNEdges{m_tree.newVector<uint16_t>("cand_nEdges")};
  MuonVal::VectorBranch<uint16_t>& m_candNMissing{m_tree.newVector<uint16_t>("cand_nMissingNodes")};
  MuonVal::VectorBranch<bool>& m_candBarrel{m_tree.newVector<bool>("cand_barrel")};
  MuonVal::VectorBranch<uint8_t>& m_candSource{m_tree.newVector<uint8_t>("cand_source")};  //!< 0 ML seeder, 1 standard
  MuonVal::VectorBranch<int16_t>& m_candDuplicateOf{m_tree.newVector<int16_t>("cand_duplicateOf")};
  MuonVal::VectorBranch<bool>& m_candStartOk{m_tree.newVector<bool>("cand_startParsOk")};
  MuonVal::VectorBranch<float>& m_candStartQOverP{m_tree.newVector<float>("cand_start_qOverP")};  //!< [1/GeV]
  MuonVal::VectorBranch<float>& m_candStartEta{m_tree.newVector<float>("cand_start_eta")};
  MuonVal::VectorBranch<float>& m_candStartPhi{m_tree.newVector<float>("cand_start_phi")};
  MuonVal::VectorBranch<bool>& m_candFitted{m_tree.newVector<bool>("cand_fitted")};
  MuonVal::VectorBranch<float>& m_candFitQOverP{m_tree.newVector<float>("cand_fit_qOverP")};  //!< [1/GeV]
  MuonVal::VectorBranch<float>& m_candFitEta{m_tree.newVector<float>("cand_fit_eta")};
  MuonVal::VectorBranch<float>& m_candFitPhi{m_tree.newVector<float>("cand_fit_phi")};
  MuonVal::VectorBranch<float>& m_candFitChi2NDoF{m_tree.newVector<float>("cand_fit_chi2nDoF")};
  MuonVal::VectorBranch<bool>& m_candHasPred{m_tree.newVector<bool>("cand_hasPrediction")};
  MuonVal::VectorBranch<float>& m_candPredPtq{m_tree.newVector<float>("cand_pred_ptq")};
  MuonVal::VectorBranch<float>& m_candPredEta{m_tree.newVector<float>("cand_pred_eta")};
  MuonVal::VectorBranch<float>& m_candPredPhi{m_tree.newVector<float>("cand_pred_phi")};
  // truth labels per candidate
  MuonVal::VectorBranch<uint8_t>& m_candClass{m_tree.newVector<uint8_t>("cand_class")};  //!< 0 pure, 1 partial, 2 junk
  MuonVal::VectorBranch<int16_t>& m_candTruthIdx{m_tree.newVector<int16_t>("cand_truthIdx")};
  MuonVal::VectorBranch<uint16_t>& m_candOwnerSeg{m_tree.newVector<uint16_t>("cand_ownerSegments")};
  MuonVal::VectorBranch<float>& m_candPurity{m_tree.newVector<float>("cand_purity")};
  MuonVal::VectorBranch<float>& m_candCompleteness{m_tree.newVector<float>("cand_completeness")};
  // truth where the regressed q/p is used: the owner at its earliest sim hit among the candidate's
  // segments (the seed's front segment, where the fit's start parameters sit). NaN: no owner / no hit
  MuonVal::VectorBranch<float>& m_candMsP{m_tree.newVector<float>("cand_truthMs_p")};            //!< [GeV]
  MuonVal::VectorBranch<float>& m_candMsQOverP{m_tree.newVector<float>("cand_truthMs_qOverP")};  //!< [1/GeV]
  MuonVal::VectorBranch<float>& m_candMsPtq{m_tree.newVector<float>("cand_truthMs_ptq")};  //!< q*pT [GeV] at that hit
  MuonVal::VectorBranch<float>& m_candMsEta{m_tree.newVector<float>("cand_truthMs_eta")};  //!< direction at that hit
  MuonVal::VectorBranch<float>& m_candMsPhi{m_tree.newVector<float>("cand_truthMs_phi")};
  MuonVal::VectorBranch<float>& m_candMsX{m_tree.newVector<float>("cand_truthMs_x_m")};  //!< position of that hit [m]
  MuonVal::VectorBranch<float>& m_candMsY{m_tree.newVector<float>("cand_truthMs_y_m")};
  MuonVal::VectorBranch<float>& m_candMsZ{m_tree.newVector<float>("cand_truthMs_z_m")};
  /// graph node (local index) whose segment holds that hit, -1 if none
  MuonVal::VectorBranch<int16_t>& m_candMsNode{m_tree.newVector<int16_t>("cand_truthMs_node")};
  // owner truth particles
  MuonVal::VectorBranch<int>& m_truthPdgId{m_tree.newVector<int>("truth_pdgId")};
  MuonVal::VectorBranch<float>& m_truthPt{m_tree.newVector<float>("truth_pt")};  //!< [GeV]
  MuonVal::VectorBranch<float>& m_truthEta{m_tree.newVector<float>("truth_eta")};
  MuonVal::VectorBranch<float>& m_truthPhi{m_tree.newVector<float>("truth_phi")};
  MuonVal::VectorBranch<int8_t>& m_truthQ{m_tree.newVector<int8_t>("truth_charge")};
  MuonVal::VectorBranch<float>& m_truthPtq{m_tree.newVector<float>("truth_ptq")};  //!< vertex q*pT [GeV]
  MuonVal::VectorBranch<float>& m_truthPMs{m_tree.newVector<float>("truth_pFirstMsHit")};  //!< [GeV], -1 = none
  MuonVal::VectorBranch<float>& m_truthQOverPMs{m_tree.newVector<float>("truth_qOverPFirstMsHit")};  //!< [1/GeV]
  MuonVal::VectorBranch<uint16_t>& m_truthNSeg{m_tree.newVector<uint16_t>("truth_nSegments")};
  // candidate graphs
  MuonVal::VectorBranch<uint16_t>& m_nodeCand{m_tree.newVector<uint16_t>("node_cand")};
  MuonVal::VectorBranch<bool>& m_nodeOwner{m_tree.newVector<bool>("node_fromOwner")};
  MuonVal::VectorBranch<uint16_t>& m_edgeCand{m_tree.newVector<uint16_t>("edge_cand")};
  MuonVal::VectorBranch<uint16_t>& m_edgeSrc{m_tree.newVector<uint16_t>("edge_src")};
  MuonVal::VectorBranch<uint16_t>& m_edgeDst{m_tree.newVector<uint16_t>("edge_dst")};
  /// edge classifier probability (symmetrised), -1 = not a classifier candidate edge
  MuonVal::VectorBranch<float>& m_edgeScore{m_tree.newVector<float>("edge_classifierScore")};
  std::vector<MuonVal::VectorBranch<float>*> m_nodeFeat{};
  std::vector<MuonVal::VectorBranch<float>*> m_edgeFeat{};
  // per node (label): truth of the segment's own particle at its earliest sim hit in it (NaN = none)
  MuonVal::VectorBranch<float>& m_nodeTruthP{m_tree.newVector<float>("node_truth_p")};            //!< [GeV]
  MuonVal::VectorBranch<float>& m_nodeTruthQOverP{m_tree.newVector<float>("node_truth_qOverP")};  //!< [1/GeV]
  MuonVal::VectorBranch<float>& m_nodeTruthEta{m_tree.newVector<float>("node_truth_eta")};        //!< direction
  MuonVal::VectorBranch<float>& m_nodeTruthPhi{m_tree.newVector<float>("node_truth_phi")};

  std::atomic<std::size_t> m_events{0};
  std::atomic<std::size_t> m_candidates{0};
  std::atomic<std::size_t> m_fitted{0};
  std::atomic<std::size_t> m_noGraph{0};
  std::atomic<std::size_t> m_trackMismatchEvents{0};
  std::atomic<std::size_t> m_stdCandidates{0};
  std::atomic<std::size_t> m_stdDuplicates{0};
  std::atomic<std::size_t> m_ownersWithoutHit{0};
};

}  // namespace MuonR4

#endif
