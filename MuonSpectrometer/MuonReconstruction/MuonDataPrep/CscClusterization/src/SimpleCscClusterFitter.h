/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef SimpleCscClusterFitter_H
#define SimpleCscClusterFitter_H

// Woochun Park and David Adams
// March 2007
//
// Tool to select muons for physics analysis.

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

class SimpleCscClusterFitter : virtual public ICscClusterFitter, public AthAlgTool {
public:
    SimpleCscClusterFitter(const std::string&, const std::string&, const IInterface*);

    ~SimpleCscClusterFitter() = default;

    StatusCode initialize();

    // Inherited methods.
    using ICscClusterFitter::fit;
    Results fit(const StripFitList& sfits) const;
    Results fit(const StripFitList& sfits, double dposdz) const;
    double getCorrectedError(const Muon::CscPrepData* pclu, double slope) const;

private:
    // Properties
    StringProperty m_option{this, "position_option", "MEAN", "Cluster fitting option: MEAN, PEAK, CENTROID"};              // Fitting option: MEAN, PEAK, ...
    DoubleProperty m_intrinsic_cluster_width{this, "intrinsic_cluster_width", 20.0, "Intrinsic cluster width (mm)"};  // Intrinsic widh for error calculation
    BooleanProperty m_use_peakthreshold{this, "use_peakthreshold", false};
    DoubleProperty m_defaultErrorScaler_eta{this, "defaultErrorScaler_eta", 1.0};
    DoubleProperty m_defaultErrorScaler_phi{this, "defaultErrorScaler_phi", 1.0};

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

    /** retrieve MuonDetectorManager from the conditions store */
    SG::ReadCondHandleKey<MuonGM::MuonDetectorManager> m_DetectorManagerKey{this, "DetectorManagerKey", "MuonDetectorManager",
                                                                            "Key of input MuonDetectorManager condition data"};

    ToolHandle<ICscAlignmentTool> m_alignmentTool{
        this,
        "CscAlignmentTool",
        "CscAlignmentTool/CscAlignmentTool",
    };
};
#endif
