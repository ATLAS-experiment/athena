/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/** @file ParabolaCscClusterFitter.h
Header file for the Parabola method of positoin reconstruction.
Tool to fit a CSC cluster using adjacent charge ratios.
@author Michael Schernau
May 2009
*/

#ifndef ParabolaCscClusterFitter_H
#define ParabolaCscClusterFitter_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "CscClusterization/ICscClusterFitter.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonReadoutGeometry/MuonDetectorManager.h"

namespace Muon {
    class CscPrepData;
}

enum CscStation { UNKNOWN_STATION, CSS, CSL };
enum CscPlane { CSS_ETA, CSL_ETA, CSS_PHI, CSL_PHI, UNKNOWN_PLANE };

class ParabolaCscClusterFitter : virtual public ICscClusterFitter, public AthAlgTool {
public:
    /** Constructor.
        This class is derived from AthAlgTool(type, aname, parent).
        The 3 args are used to initialize the base class.
     */
    ParabolaCscClusterFitter(const std::string& type, const std::string& aname, const IInterface* parent);

    ~ParabolaCscClusterFitter() = default;

    StatusCode initialize();

    /** Correction of raw parabola positions.
        @param plane The csc plane enum for small or large chamber, X or Y plane
        @param raw The raw value of the parabola peak positon
        @return The corrected value
     */
    static double ParabolaCorrection(CscPlane& plane, double& raw) ;

    // Inherited methods.
    const DataNames& dataNames() const;
    using ICscClusterFitter::fit;
    Results fit(const StripFitList& sfits) const;
    Results fit(const StripFitList& sfits, double dposdz) const;
    double getCorrectedError(const Muon::CscPrepData* pclu, double slope) const;

private:
    // Properties
    /** Max. width of a cluster to be unspoiled. Layer type in array[4] */
    Gaudi::Property<std::vector<unsigned int>> m_max_width{this, "max_width", {5, 5, 3, 3}, "Maximum width (strips) for unspoiled clusters: CSS eta, CSL eta, CSS phi, CSL phi"};

    /** error contribution in mm for the tan(theta) track angle correction */
    DoubleProperty m_error_tantheta{this, "error_tantheta", 0.57};
    /** constant to Calculate the angle of incidence.*/
    DoubleProperty m_xtan_css_eta_offset{this, "xtan_css_eta_offset", 0.0015};
    /** constant to Calculate the angle of incidence.*/
    DoubleProperty m_xtan_css_eta_slope{this, "xtan_css_eta_slope", 0.000137};
    /** constant to Calculate the angle of incidence.*/
    DoubleProperty m_xtan_csl_eta_offset{this, "xtan_csl_eta_offset", -.0045};
    /** constant to Calculate the angle of incidence.*/
    DoubleProperty m_xtan_csl_eta_slope{this, "xtan_csl_eta_slope", 0.000131};

    /** threshold multiplier  for cluster peak finding */
    DoubleProperty m_multi{this, "multi", 3.1};

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

    /** retrieve MuonDetectorManager from the conditions store */
    SG::ReadCondHandleKey<MuonGM::MuonDetectorManager> m_DetectorManagerKey{this, "DetectorManagerKey", "MuonDetectorManager",
                                                                            "Key of input MuonDetectorManager condition data"};
};
#endif
