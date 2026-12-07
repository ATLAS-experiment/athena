/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef QratCscClusterFitter_H
#define QratCscClusterFitter_H

// Woochun Park & David Adams
// March 2007
//
// Tool to fit a CSC cluster using adjacent charge ratios.

#include "AthenaBaseComps/AthAlgTool.h"
#include "CscClusterization/ICscAlignmentTool.h"
#include "CscClusterization/ICscClusterFitter.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonPrepRawData/CscClusterStatus.h"
#include "MuonReadoutGeometry/MuonDetectorManager.h"

namespace Muon {
    class CscPrepData;
}

class QratCscClusterFitter : virtual public ICscClusterFitter, public AthAlgTool {
public:
    QratCscClusterFitter(const std::string&, const std::string&, const IInterface*);

    ~QratCscClusterFitter() = default;

    StatusCode initialize();

    // Inherited methods.
    const DataNames& dataNames() const;
    using ICscClusterFitter::fit;
    Results fit(const StripFitList& sfits) const;
    Results fit(const StripFitList& sfits, double dposdz) const;
    double getCorrectedError(const Muon::CscPrepData* pclu, double slope) const;

private:
    // Properties
    Gaudi::Property<std::vector<unsigned int>> m_max_width{this, "max_width", {5, 5, 3, 2}, "Maximum width (strips) for unspoiled clusters: CSS eta, CSL eta, CSS phi, CSL phi"};
    StringProperty m_posopt_eta{this, "position_option_eta", "ATANH"};
    StringProperty m_posopt_phi{this, "position_option_phi", "NONE"};
    StringProperty m_erropt_eta{this, "error_option_eta", "CHARGE"};
    StringProperty m_erropt_phi{this, "error_option_phi", "NONE"};
    DoubleProperty m_error_eta{this, "error_eta", 0.050};
    DoubleProperty m_error_phi{this, "error_phi", 0.140};
    DoubleProperty m_precisionErrorScaler{this, "precisionErrorScaler", 1.0};
    DoubleProperty m_qrat_maxdiff{this, "qrat_maxdiff", 0.15};
    DoubleProperty m_qrat_maxsig{this, "qrat_maxsig", 6.0};
    DoubleProperty m_error_tantheta{this, "error_tantheta", 0.57};
    DoubleProperty m_xtan_css_eta_offset{this, "xtan_css_eta_offset", 0.0015};
    DoubleProperty m_xtan_css_eta_slope{this, "xtan_css_eta_slope", 0.000137};
    DoubleProperty m_xtan_csl_eta_offset{this, "xtan_csl_eta_offset", -0.0045};
    DoubleProperty m_xtan_csl_eta_slope{this, "xtan_csl_eta_slope", 0.000131};
    DoubleProperty m_qratmin_css_eta{this, "qratmin_css_eta", 0.0940459};
    DoubleProperty m_qratmin_csl_eta{this, "qratmin_csl_eta", 0.108975};
    DoubleArrayProperty m_qratcor_css_eta{this, "qratcor_css_eta", {}};
    DoubleArrayProperty m_qratcor_csl_eta{this, "qratcor_csl_eta", {}};

    DoubleProperty m_atanh_a_css_eta{this, "atanh_a_css_eta", 1.5};  // MS: atanh qrat parametrization
    DoubleProperty m_atanh_b_css_eta{this, "atanh_b_css_eta", 1.411};
    DoubleProperty m_atanh_c_css_eta{this, "atanh_c_css_eta", 2.329};
    DoubleProperty m_atanh_x0_css_eta{this, "atanh_x0_css_eta", 0.6601};
    DoubleProperty m_atanh_a_csl_eta{this, "atanh_a_csl_eta", 1.516};
    DoubleProperty m_atanh_b_csl_eta{this, "atanh_b_csl_eta", 1.427};
    DoubleProperty m_atanh_c_csl_eta{this, "atanh_c_csl_eta", 2.35};
    DoubleProperty m_atanh_x0_csl_eta{this, "atanh_x0_csl_eta", 0.6615};

    DoubleProperty m_dposmin{this, "dposmin", 0.082};  // MS: minimum position error in mm

    /** retrieve MuonDetectorManager from the conditions store */
    SG::ReadCondHandleKey<MuonGM::MuonDetectorManager> m_DetectorManagerKey{
        this,
        "DetectorManagerKey",
        "MuonDetectorManager",
        "Key of input MuonDetectorManager condition data",
    };

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{
        this,
        "MuonIdHelperSvc",
        "Muon::MuonIdHelperSvc/MuonIdHelperSvc",
    };

    ToolHandle<ICscAlignmentTool> m_alignmentTool{
        this,
        "CscAlignmentTool",
        "CscAlignmentTool/CscAlignmentTool",
    };
};
#endif
