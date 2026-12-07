/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CSCCALIBTOOLBASE_H
#define CSCCALIBTOOLBASE_H

/*******************************************************************************
 Name    : CscCalibToolBase.h
 Package : offline/MuonSpectrometer/MuonCalib/MuonCalibTools
 Author  : Ketevi A. Assamagan
 Created : March 2005

 DESCRIPTION:
     This class is the base class for run time CSC calibration tools.
     These calibration tools need theCSC conditions data. The conditions data
     are written and read with a different set of tools. The production of the
     conditions data can be done via ATHENA or standalone
*******************************************************************************/

#include "AthenaBaseComps/AthAlgTool.h"
#include "MuonCondData/CscCondDbData.h"
#include "CscCalibTools/ICscCalibTool.h"
#include "CxxUtils/checker_macros.h"

#include "TF1.h"

#include <atomic>
#include <inttypes.h>
#include <memory>
#include <mutex>
#include <vector>

class CscCondDbData;

class CscCalibTool : public extends<AthAlgTool, ICscCalibTool> {

public:
  using base_class::base_class;
  virtual ~CscCalibTool () = default;

  virtual StatusCode initialize() override final;

  /** given a charge on the CSC strip, convert that to ADC counts
      this is needed in the digitization for example where it is the charges
      on the strips that are simulated first and converter to AOD samples in
      a subsequent step. */
  virtual int femtoCoulombToADCCount (uint32_t stripHashId, const double femtoCoulombs) const override final;

  /** Here the charge on the CSC strip is given in number of equivalent electrons;
      conversion to ADC counts */
  virtual int numberOfElectronsToADCCount(uint32_t stripHashId, const int numberOfElecEquiv) const override final;

  /** given one CSC ADC sample value, convert that to charge in femtoCoulomb */
  virtual double adcCountToFemtoCoulomb (const float adcCounts, const float slope) const override final;
  virtual double adcCountToFemtoCoulomb (uint32_t stripHashId, const float adcCounts) const override final;

  /** given one CSC ADC sample value, convert that to charge in number of equivalent electrons */
  virtual double adcCountToNumberOfElectrons (const float adcValue, const float slope) const override final;
  virtual double adcCountToNumberOfElectrons (uint32_t stripHashId, const float adcValue) const override final;

  /** Conversion of ADC value to charge -
      Here the charges is returned in numbers of equivalent electrons */
  virtual bool adcToCharge(const std::vector<uint16_t>& samples, uint32_t stripHashId,
                                 std::vector<float>& charges) const override final;

  /** Given sampling values for a CSC strip, find the corresponding charge by fitting the time
      samples. By default, a parabolic fit is done. The charge and the time are returned.
      The time is calculated with respect to the time of the first sample. */
  virtual bool findCharge(const float samplingTime, const unsigned int samplingPhase,
                                const std::vector<float>& samples,double & charge, double & time) const override final;


  /** return the noise(sigma) on the readout strip in ADC counts or Number of Electrons
      number of electrons by default: convert=true */
  virtual double stripNoise ( uint32_t stripHashId, const bool convert=true ) const override final;

  /** return the RMS on the readout strip in ADC counts or Number of Electrons
      number of electrons by default: convert=true */
  virtual double stripRMS ( uint32_t stripHashId, const bool convert=true ) const override final;

  /** return the F001 on the readout strip in ADC counts or Number of Electrons
      number of electrons by default: convert=true */
  virtual double stripF001 ( uint32_t stripHashId, const bool convert=true ) const override final;

  /** return the pedestal on the readout strip in ADC counts or Number of Electrons
      - number of electrons by default: convert=true */
  virtual double stripPedestal ( uint32_t stripHashId, const bool convert=true ) const override final;

  /** return the status of this strip, good channel, dead channel, noisy channel -
      it will return true for strip that working fine, false is returned for dead/noisy channels */
  virtual bool isGood ( uint32_t stripHashId ) const override final;

  /** return status bit **/
  virtual int stripStatusBit ( uint32_t stripHashId ) const override final;

  /** return T0phase related to 5 ASM. For convenience, we use stripHashId to get it **/
  virtual bool stripT0phase ( uint32_t stripHashId ) const override final;

  /** return T0base related to 5 ASM. For convenience, we use stripHashId to get it **/
  virtual double stripT0base ( uint32_t stripHashId ) const override final;

  /** these function used in the AOD <-> conversion; may not be needed once
      we integrate the calibration service */
  virtual double func (const double x, const float slope) const override final;
  virtual double func_prime (const double x, const float slope) const override final;

  virtual double signal (const double z) const override final;
  virtual double signal_amplitude (const double driftTime, const double samplingTime) const override final;
  virtual double getZ0() const override final;

  virtual double getSamplingTime() const override final;
  virtual double getTimeOffset() const override final;
  virtual double getSignalWidth() const override final;
  virtual double getNumberOfIntegration() const override final;
  virtual double getNumberOfIntegration2() const override final;

  //  virtual Double_t bipfunc (const Double_t *x, const Double_t *par);
  //  virtual Double_t dualbipfunc (const Double_t *x, const Double_t *par);

  // To add bipolar functions and extract drftTime and stripCharge after addition,
  // this function is defined. Return value is pair and the first one is driftTime.
  virtual std::pair<double,double> addBipfunc(const double driftTime0, const double stripCharge0,
                                              const double driftTime1, const double stripCharge1) const override final;

  // 09/2010
  virtual std::vector<float> getSamplesFromBipolarFunc(const double driftTime0, const double stripCharge0) const override final;
  virtual double getLatency() const override final;


  mutable std::atomic_int m_messageCnt_t0base{};
  mutable std::atomic_int m_messageCnt_t0phase{};
  //private:
  //  ../src/CscCalibTool.cxx: In member function 'virtual bool CscCalibTool::stripT0phase(uint32_t) const':
  //  ../src/CscCalibTool.cxx:351: error: increment of data-member 'CscCalibTool::m_messageCnt_t0phase' in read-only structure
  //  ../src/CscCalibTool.cxx: In member function 'virtual double CscCalibTool::stripT0base(uint32_t) const':
  //  ../src/CscCalibTool.cxx:371: error: increment of data-member 'CscCalibTool::m_messageCnt_t0base' in read-only structure
  // due to const in format?

private:
  float getPSlope(uint32_t stripHashId) const;


protected:

  SG::ReadCondHandleKey<CscCondDbData> m_readKey{this, "ReadKey", "CscCondDbData", "Key of CscCondDbData"};   

  Gaudi::Property<bool> m_readFromDatabase{this, "ReadFromDatabase", true};
  Gaudi::Property<bool> m_slopeFromDatabase{this, "SlopeFromDatabase", false};

  Gaudi::Property<float> m_slope{this, "Slope", 0.19};
  Gaudi::Property<float> m_noise{this, "Noise", 3.5};
  Gaudi::Property<float> m_pedestal{this, "Pedestal", 2048.0};

  /** ROOT version of bipolar function **/
  // define bipolar functional shape
  // Parameters are from Kostas presentation at the following link (09/2007)
  // http://indico.cern.ch/getFile.py/access?contribId=1&resId=1&materialId=slides&confId=18787
  Gaudi::Property<double> m_integrationNumber{this, "integrationNumber", 12.0};
  Gaudi::Property<double> m_integrationNumber2{this, "integrationNumber2", 11.66};

  Gaudi::Property<double> m_samplingTime{this, "samplingTime", 50.};
  Gaudi::Property<double> m_signalWidth{this, "signalWidth", 14.40922};
  Gaudi::Property<double> m_timeOffset{this, "timeOffset", 46.825}; // bipolar's start time (or drift time)

  Gaudi::Property<double> m_latency{this, "Latency", 100, "ns"}; // new in 2010....latency may be controlled in CscCalibTool.

  Gaudi::Property<unsigned int> m_nSamples{this, "NSamples", 4, "number of samples"};

  Gaudi::Property<bool> m_onlineHLT{this, "IsOnline", true};
  Gaudi::Property<bool> m_use2Samples{this, "Use2Samples", false, "force 2 sample"}; // for the use of only 2 samples for strip charge

};

#endif
