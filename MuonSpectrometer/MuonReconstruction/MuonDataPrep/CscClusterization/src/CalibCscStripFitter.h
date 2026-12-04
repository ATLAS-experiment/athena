/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CalibCscStripFitter_H
#define CalibCscStripFitter_H

// David Adams
// April 2007
//
// Strip fitter using the parabolic fit fron the CSC calibration tool.

#include <string>
#include <vector>

#include "AthenaBaseComps/AthAlgTool.h"
#include "CscCalibTools/ICscCalibTool.h"
#include "CscClusterization/ICscStripFitter.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"

class CalibCscStripFitter : virtual public ICscStripFitter, public AthAlgTool {
public:  // Ctors and dtor.
    enum NoiseOption { rms = 0, sigma, f001 };

    CalibCscStripFitter(const std::string&, const std::string&, const IInterface*);

    ~CalibCscStripFitter() = default;

public:  // AlgTool methods
    StatusCode initialize();

public:  // Interface methods
    // Tell compiler not to hide other fit methods.
    using ICscStripFitter::fit;

    // Fit a list of sample charges using the calibration tool.
    // If that fit fails, the peak channel is used.
    //  Result fit(const ChargeList& charges, double samplingTime, IdentifierHash& stripHashId ) const;
    //  Result fit(const ChargeList& charges, double samplingTime, Identifier& stripId ) const;
    Result fit(const ChargeList& ChargeList, double samplingTime, bool samplingPhase, Identifier& sid) const;

private:  // data
    // Job options.
    //  double m_qerr;          // Charge error for a successful fit.
    DoubleProperty m_terr{this, "timeError", 5.0};  // Time error for a succcessful fit.
    //  double m_qerr_fail;     // Charge error for a failed fit.
    DoubleProperty m_terr_fail{this, "failTimeError", 50.0};          // Time error for a failed fit.
    DoubleProperty m_qerrprop{this, "chargeCalibrationError", 0.000};           // Charge calibration error
    BooleanProperty m_doCorrection{this, "doCorrection", true};         // Correction for para to bipolar
    DoubleProperty m_chargeErrorScaler{this, "chargeErrorScaler", 1.0};  // Charge error scaler

    StringProperty m_noiseOptionStr{this, "noiseOption", "f001"};
    NoiseOption m_noiseOption;

    ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{
        this,
        "MuonIdHelperSvc",
        "Muon::MuonIdHelperSvc/MuonIdHelperSvc",
    };

    ToolHandle<ICscCalibTool> m_cscCalibTool{
        this,
        "cscCalibTool",
        "CscCalibTool/CscCalibTool",
    };
};

#endif
