/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CscBipolarStripFitter_H
#define CscBipolarStripFitter_H
///////////////////////////////////////////
// K. Nikolopoulos
// V. Chernyatin and M. Schernau
// Oct 2007
//
// CSC Strip fitter using the bipolar waveform of the pulse
//
//
#include <vector>

#include "AthenaBaseComps/AthAlgTool.h"
#include "CscClusterization/ICscStripFitter.h"
#include "GaudiKernel/ToolHandle.h"

class ICscCalibTool;
class CscIdHelper;
namespace Muon {
    class CscStripPrepData;
}

class CscBipolarStripFitter : virtual public ICscStripFitter, public AthAlgTool {
public:  // Ctors and dtor.
    // Constructor.
    CscBipolarStripFitter(const std::string &, const std::string &, const IInterface *);

    // Destructor.
    ~CscBipolarStripFitter() = default;

public:  // AlgTool methods
    // Initialization.
    StatusCode initialize() override;

public:  // Interface methods
    // Tell compiler not to hide other fit methods.
    using ICscStripFitter::fit;

    // Fit a list of sample charges using the calibration tool.
    // If that fit fails, the peak channel is used.
    Result fit(const ChargeList &charges, double samplingTime, Identifier &stripId) const;

private:
    const CscIdHelper *m_phelper;

    // Calibration tool.
    ToolHandle<ICscCalibTool> m_cscCalibTool{
        this,
        "cscCalibTool",
        "",
    };

    static double FindInitValues(double *x, double *initValues, int *maxsample) ;
    double FindPow(double z) const;
    static void InvertMatrix(double matrix[][3], const int dim, const int *) ;
    static void InvertSymmetric4x4(double W[][4]) ;
    void Derivative(double A[][3], double fp[][1], double p0[][1], int imeas, const int *meas) const;
    int TheFitter(double *x, const double ex, const double *initValues, int imeas, int *meas, int ipar, int *par, double *chi2,
                  double *result) const;

    // Job options.
    DoubleProperty m_qerr{this, "chargeError", 5500.0};       // Charge error for a successful fit.
    DoubleProperty m_terr{this, "timeError", 5.0};       // Time error for a succcessful fit.
    DoubleProperty m_qerr_fail{this, "failChargeError", 5000.0};  // Charge error for a failed fit.
    DoubleProperty m_terr_fail{this, "failTimeError", 50.0};  // Time error for a failed fit.
    DoubleProperty m_qerrprop{this, "chargeCalibrationError", 0.002};   // Charge calibration error
    double m_n;
    double m_n2;
    double m_zmax;
    double m_bipolarNormalization;
    double m_tsampling;
};

#endif
