/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUON_MUONSEGMENTMATCHINGTOOL_H
#define MUON_MUONSEGMENTMATCHINGTOOL_H

#include <atomic>

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonRecHelperTools/IMuonEDMHelperSvc.h"
#include "MuonRecHelperTools/MuonEDMPrinterTool.h"
#include "MuonSegmentMakerToolInterfaces/IMuonSegmentInOverlapResolvingTool.h"
#include "MuonSegmentMakerToolInterfaces/IMuonSegmentMatchingTool.h"
#include "MuonSegmentMakerToolInterfaces/IMuonSegmentPairMatchingTool.h"
#include "TrkGeometry/MagneticFieldProperties.h"

namespace Muon {

class MuonSegment;

/**
   @brief tool to match segments using a curved trajectory. The tool decides whether the matching should be
   performed with curvature or with a straight line.
   Cases in which a straight line will be used:
   - no magnetic field in the muon spectrometer
   - endcap middle/outer combination
   - small/large overlap in one station layer
*/
class MuonSegmentMatchingTool :  public extends<AthAlgTool, IMuonSegmentMatchingTool> {
  public:
    using base_class::base_class;

    /** @brief destructor */
    virtual ~MuonSegmentMatchingTool() = default;

    /** @brief AlgTool initilize */
    StatusCode initialize();

    /** @brief AlgTool finalize */
    StatusCode finalize();

    /** @brief match two segments */
    bool match(const EventContext& ctx, const MuonSegment& seg1, const MuonSegment& seg2) const;

  private:
    /** @brief perform straight line matching using SL extrapolation */
    bool straightLineMatch(const MuonSegment& seg1, const MuonSegment& seg2) const;

    /** @brief perform curved matching */
    bool curvedMatch(const MuonSegment& seg1, const MuonSegment& seg2) const;

    /** @brief perform overlap matching */
    bool overlapMatch(const EventContext& ctx, const MuonSegment& seg1, const MuonSegment& seg2) const;

    /** @brief setup field */
    bool initializeField() const;

    /** @brief check whether the two segments have a stereo angle */
    bool hasStereoAngle(const Identifier& id1, const Identifier& id2) const;

    /** @brief check whether we should perform a straight line match */
    bool isSLMatch(const Identifier& chid1, const Identifier& chid2) const;

    /** @brief Suppress noise from cavern background/pile up using basic cuts  */
    bool suppressNoise(const MuonSegment& seg1, const MuonSegment& seg2, const bool& useTightCuts) const;

    /** @brief Suppress noise from cavern background/pile up using basic cuts in phi */
    bool suppressNoisePhi(const MuonSegment& seg1, const MuonSegment& seg2, const bool& useTightCuts) const;

    /** @brief extrapolate segment in middle or outer endcap station to inner layer assuming the particle came from the
     * IP */
    void simpleEndcapExtrapolate(double x_segment, double y_segment, double z_segment, double theta_segment,
                                 double z_extrapolated, double& r_expected, double& theta_expected,
                                 double& rhoInv) const;


    /** @brief match an endcap middle or outer segment with an inner segment using a simple analytic extrapolation model
     */
    bool endcapExtrapolationMatch(const MuonSegment& seg1, const MuonSegment& seg2, bool useTightCuts) const;

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{
        this,
        "MuonIdHelperSvc",
        "Muon::MuonIdHelperSvc/MuonIdHelperSvc",
    };
    ServiceHandle<Muon::IMuonEDMHelperSvc> m_edmHelperSvc{
        this,
        "edmHelper",
        "Muon::MuonEDMHelperSvc/MuonEDMHelperSvc",
        "Handle to the service providing the IMuonEDMHelperSvc interface",
    };  //!< EDM Helper tool

    PublicToolHandle<Muon::MuonEDMPrinterTool> m_printer{
        this,
        "Printer",
        "Muon::MuonEDMPrinterTool/MuonEDMPrinterTool",
    };  //!< EDM printer tool
    ToolHandle<Muon::IMuonSegmentInOverlapResolvingTool> m_overlapResolvingTool{
        this,
        "MuonSegmentInOverlapResolvingTool",
        "Muon::MuonSegmentInOverlapResolvingTool/MuonSegmentInOverlapResolvingTool",
    };  //!< matching tool to handle the overlaps
    ToolHandle<Muon::IMuonSegmentPairMatchingTool> m_pairMatchingTool{
        this,
        "MuonSegmentPairMatchingTool",
        "Muon::MuonSegmentPairMatchingTool/MuonSegmentPairMatchingTool",
    };  //!< matching tool to handle the pairs of segments

    Gaudi::Property<bool> m_toroidOn{this, "ToroidOn", true, "Status of toroidal B-Field"};

    mutable std::atomic_uint m_straightLineMatches{0};
    mutable std::atomic_uint m_straightLineMatchesGood{0};
    mutable std::atomic_uint m_overlapMatches{0};
    mutable std::atomic_uint m_overlapMatchesGood{0};
    mutable std::atomic_uint m_curvedMatches{0};
    mutable std::atomic_uint m_curvedMatchesGood{0};
    mutable std::atomic_uint m_duplicateHitUses{0};

    BooleanProperty m_isCosmics{this, "UseCosmicsSettings", false, "Pick up settings for cosmics"};
    BooleanProperty m_doOverlapMatch{this, "DoOverlapMatch", true, "Perform matching for segments in a small/large overlap"};
    BooleanProperty m_doStraightLineMatch{this, "DoStraightLineMatch", true, "Perform matching for segments in regions without field"};
    BooleanProperty m_doCurvedMatch{this, "DoCurvedMatch", true, "Perform matching for segments in a field regions"};
    BooleanProperty m_thetaMatch{this, "doThetaMatching", false, "Pre-matching in theta"};
    BooleanProperty m_phiMatch{this, "doPhiMatching", false, "Pre-matching in phi"};
    bool m_useLocalAngles{};

    // cuts for straight line match
    DoubleProperty m_straightLineMatchAngleCut{this, "StraightLineMatchAngleCut", 0.1, "Cut on the angular difference between the extrapolated segment angle and reference"};
    DoubleProperty m_straightLineMatchPositionCut{this, "StraightLineMatchPositionCut", 200., "Cut on the distance of extrapolated segment position and reference"};

    // cuts for sl overlap match
    DoubleProperty m_overlapMatchAngleDPhiCut{this, "OverlapMatchAngleDPhiCut", 0.15, "Cut on the angular difference between the best phi and the one consistent with the chamber bounds"};  //!< cut of the angular difference between phi from phi match and phi from
                                        //!< positions
    DoubleProperty m_overlapMatchAngleDYZCut{this, "OverlapMatchAngleDYZCut", 0.05, "Cut on the angular difference between the best phi and the one consistent with the chamber bounds"};  //!< cut of the angular difference between phi from phi match and phi from positions
    DoubleProperty m_overlapMatchPositionCut{this, "OverlapMatchPositionCut", 100., "Cut on the distance of recalculated position to the tube edge"};          //!< cut on the distance of best position from the chamber bounds
    DoubleProperty m_overlapMatchPositionResidualCut{this, "OverlapMatchPositionResidualCut", 30., "Cut on the segment position residual after recalculation of the paramters"};  //!< cut on the position residual for the best position match
    DoubleProperty m_overlapMatchPhiHitPullCut{this, "OverlapMatchAveragePhiHitPullCut", 20., "Cut on the average pull of the phi hits with the new segment parameters"};  //!< cut on the average pull of the phi hits with the new segment parameters

    // cuts for matching segments from different stations
    double m_angleABCut{};
    DoubleProperty m_maxDistSegments{this, "MaxDistanceBetweenSegments", 5000., "If the two segments are further apart than this distance, they are considered to not match"};         //!< cut on the maximum distance between the segments
    double m_minDistSegmentsCosmics{};  //!< cut on the minimum distance between the segments, if the distance is larger
                                      //!< than the cut the segments are always matched (for cosmics)
    DoubleProperty m_matchingbibm_lphisec{this, "DoMatchingCutsBIBM_L", 0.005, "Cut on sumDeltaYZ, segments in BI and BM, large phi sec"};
    DoubleProperty m_matchingbibo_lphisec{this, "DoMatchingCutsBIBO_L", 0.015, "Cut on sumDeltaYZ, segments in BI and BO, large phi sec"};
    DoubleProperty m_matchingbmbo_lphisec{this, "DoMatchingCutsBMBO_L", 0.010, "Cut on sumDeltaYZ, segments in BM and BO, large phi sec"};
    DoubleProperty m_matchingeiem_lphisec{this, "DoMatchingCutsEIEM_L", 0.015 * 2, "Cut on sumDeltaYZ, segments in EI and EM, large phi sec"};
    DoubleProperty m_matchingeieo_lphisec{this, "DoMatchingCutsEIEO_L", 0.025 * 2, "Cut on sumDeltaYZ, segments in EI and EO, large phi sec"};
    DoubleProperty m_matchingemeo_lphisec{this, "DoMatchingCutsEMEO_L", 0.002, "Cut on sumDeltaYZ, segments in EM and EO, large phi sec"};
    DoubleProperty m_matchingbibm_sphisec{this, "DoMatchingCutsBIBM_S", 0.015, "Cut on sumDeltaYZ, segments in BI and BM, small phi sec"};
    DoubleProperty m_matchingbibo_sphisec{this, "DoMatchingCutsBIBO_S", 0.015, "Cut on sumDeltaYZ, segments in BI and BO, small phi sec"};
    DoubleProperty m_matchingbmbo_sphisec{this, "DoMatchingCutsBMBO_S", 0.015, "Cut on sumDeltaYZ, segments in BM and BO, small phi sec"};
    DoubleProperty m_matchingeiem_sphisec{this, "DoMatchingCutsEIEM_S", 0.010 * 2, "Cut on sumDeltaYZ, segments in EI and EM, small phi sec"};
    DoubleProperty m_matchingeieo_sphisec{this, "DoMatchingCutsEIEO_S", 0.020 * 2, "Cut on sumDeltaYZ, segments in EI and EO, small phi sec"};
    DoubleProperty m_matchingemeo_sphisec{this, "DoMatchingCutsEMEO_S", 0.002, "Cut on sumDeltaYZ, segments in EM and EO, small phi sec"};

    double m_matchingbee_sphisec{};

    BooleanProperty m_onlySameSectorIfTight{this, "OnlySameSectorIfTight", true, "Accept only segments that are in the same sector for tight matching"};  //!< reject all segments in different sectors if in tight matching
    BooleanProperty m_useTightCuts{this, "TightSegmentMatching", false, "Use tight selection for busy event to suppress combinatorics and improve CPU"};           //!< only apply tight selection for busy combinations

    BooleanProperty m_useEndcapExtrapolationMatching{this, "UseEndcapExtrapolationMatching", true};
    DoubleProperty m_drExtrapRMS{this, "DrExtrapolationRMS", 10};
    DoubleProperty m_drExtrapAlignmentOffset{this, "DrExtrapolationAlignementOffset", 50};
    DoubleProperty m_dthetaExtrapRMS{this, "DThetaExtrapolationRMS", 0.01 * 2};
};

}  // namespace Muon

#endif
