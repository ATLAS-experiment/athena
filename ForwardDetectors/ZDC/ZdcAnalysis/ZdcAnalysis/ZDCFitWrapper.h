/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ZDCANALYSIS_ZDCFITWRAPPER_H
#define ZDCANALYSIS_ZDCFITWRAPPER_H

#include "CxxUtils/checker_macros.h"

// Base class that defines the interface
//
#include <TF1.h>
#include <TFitResult.h>
#include <TFitResultPtr.h>
#include <iostream>
#include <memory>
#include <cmath>
#include <stdexcept>
#include <algorithm> //std::max

inline double ZDCFermiExpFit(const double* xvec, const double* pvec);
inline double ZDCFermiExpFitRefl(const double* xvec, const double* pvec);
inline double ZDCFermiExpFitInduct(const double* xvec, const double* pvec);
inline double getInductFuncTimeMax(const TF1* theTF1);

class ZDCFitWrapper
{
public:
  class FitParameter {
  public:
    //
    // name, default value, fixed, lower limit, upper limit, step size, constrain fixed?, constrain value
    //
    using ParameterDescriptor = std::tuple<std::string, float, bool, float, float, float, bool, float>;

    ParameterDescriptor m_parData;
    
  public:
    
    FitParameter(const ParameterDescriptor& inData) :
      m_parData(inData)
    {}

    void setFixed(float fixedValue)
    {
      std::get<2>(m_parData) = true;
      std::get<1>(m_parData) = fixedValue;
    }

    void setDefaultValue(float value) {
      std::get<1>(m_parData) = value;
    }
    
    std::string name() const {return std::get<0>(m_parData);}
    float defaultValue() const {return std::get<1>(m_parData);}
    bool fixed() const {return std::get<2>(m_parData);}
    float lowerLimit() const {return std::get<3>(m_parData);}
    float upperLimit() const {return std::get<4>(m_parData);}
    float stepSize() const {return std::get<5>(m_parData);}
    bool constrainFixed() const {return std::get<6>(m_parData);}
    float constrainValue() const {return std::get<7>(m_parData);}
  };


private:
  std::shared_ptr<TF1> m_wrapperTF1{};
  
  float m_tmin{0};
  float m_tmax{0};

  float m_ampMin{0};
  float m_ampMax{0};

  float m_t0Min{0};
  float m_t0Max{0};

  bool  m_adjTLimitsEvent{false};
  float m_tminAdjust{0};
  float m_tempTmin{0};
  float m_tempTmax{0};

  bool m_haveParameterSet{false};
  std::vector<FitParameter> m_parameterSet;

  bool m_finalized{false};
  
protected:
  // Actually sets the t0 parameter limits in the fit function
  //
  virtual void SetT0FitLimits(float tMin, float tMax) = 0;

  virtual void doConstrainFit() = 0;
  virtual void doUnconstrainFit() = 0;

  void LoadDefaultParameterSet(const std::vector<FitParameter>& parameterSet);

public:

  ZDCFitWrapper() = delete;
  
  ZDCFitWrapper(const std::shared_ptr<TF1>& wrapperTF1) : m_wrapperTF1(wrapperTF1),
    m_ampMin(0),
    m_adjTLimitsEvent(true)  // true here forces a setting of T0 par limits on first event
  {
    m_tmin = m_wrapperTF1->GetXmin();
    m_tmax = m_wrapperTF1->GetXmax();

    m_t0Min = m_tmin;
    m_t0Max = m_tmax;
  }

  // Constructor used to provide parameter set
  //
  ZDCFitWrapper(const std::shared_ptr<TF1>& wrapperTF1, const std::vector<FitParameter>& defaultParamSet) :
    m_wrapperTF1(wrapperTF1),
    m_ampMin(0),
    m_adjTLimitsEvent(true)  // true here forces a setting of T0 par limits on first event
  {
    m_tmin = m_wrapperTF1->GetXmin();
    m_tmax = m_wrapperTF1->GetXmax();

    m_t0Min = m_tmin;
    m_t0Max = m_tmax;

    LoadDefaultParameterSet(defaultParamSet);
  }

  virtual ~ZDCFitWrapper() {}

  bool HaveParameterSet() const {return m_haveParameterSet;}
  void OverrideParameterSet(const std::vector<FitParameter>& parameterSet);
  const FitParameter& GetParameterDescr(const std::string & name); 
  
  void Initialize(float initialAmp, float initialT0, float ampMin, float ampMax);
  void Initialize(float initialAmp, float initialT0, float ampMin, float ampMax, float fitTmin, float fitTmax, float fitTRef);

  // Re-do partial intiialization (for now step sizes) in case of re-fit
  //
  void Reinitialize();
  
  bool finalized() const {return m_finalized;}
    
  virtual void Finalize(const TFitResultPtr& fitPtr)
  {
    DoFinalize(fitPtr);
    m_finalized = true;
  }
  
  // Performs the class-specific event initialization
  //
  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) = 0;
  virtual void DoFinalize(const TFitResultPtr&) {}
  
  void SetAmpMinMax(float minAmp, float maxAmp)
  {
    m_ampMin = minAmp;
    m_ampMax = maxAmp;
  }

  void SetT0Range(float t0Min, float t0Max)
  {
    m_t0Min = t0Min;
    m_t0Max = t0Max;

    SetT0FitLimits(t0Min, t0Max);
  }

  void ConstrainFit();
  void UnconstrainFit();

  virtual float GetAmplitude() const = 0;
  virtual float GetAmpError() const = 0;
  virtual float GetTime() const = 0;
  virtual float GetTau1() const = 0;
  virtual float GetTau2() const = 0;

  
  float GetMinAmp() const {return m_ampMin;}
  float GetMaxAmp() const {return m_ampMax;}

  float GetTMin() const {return m_tmin;}
  float GetTMax() const {return m_tmax;}

  float GetT0Min() const {
    if (m_adjTLimitsEvent) return m_tempTmin;
    else return m_t0Min;
  }
  
  float GetT0Max() const {
    if (m_adjTLimitsEvent) return m_tempTmax;
    else return m_t0Max;
  }

  float GetTMinAdjust() const {return m_tminAdjust;}

  virtual float GetBkgdMaxFraction() const = 0;

  virtual unsigned int GetNumShapeParameters() const = 0;
  virtual float GetShapeParameter(size_t index) const = 0;

  virtual double operator()(const double *x, const double *p) = 0;

  virtual std::shared_ptr<TF1> GetWrapperTF1() {return m_wrapperTF1;}
  virtual const TF1* GetWrapperTF1() const {return m_wrapperTF1.get();}
  virtual TF1* GetWrapperTF1RawPtr() const {return m_wrapperTF1.get();}
};

class ATLAS_NOT_THREAD_SAFE ZDCPrePulseFitWrapper : public ZDCFitWrapper
{
protected:
  float m_preT0Min;
  float m_preT0Max;
public:
  ZDCPrePulseFitWrapper(std::shared_ptr<TF1> wrapperTF1) : ZDCFitWrapper(wrapperTF1)
  {
    m_preT0Min = GetTMin();
    m_preT0Max = GetTMax();
  }
  ZDCPrePulseFitWrapper(std::shared_ptr<TF1> wrapperTF1, const std::vector<FitParameter>& defaultParamSet) :
    ZDCFitWrapper(wrapperTF1, defaultParamSet)
  {
    m_preT0Min = GetTMin();
    m_preT0Max = GetTMax();
  }

  virtual void SetInitialPrePulse(float amp, float t0, float expamp, bool fixPrePulseToZero) = 0;

  virtual void SetPrePulseT0Range(float tmin, float tmax) = 0;
  virtual void SetPostPulseT0Range(float tmin, float tmax, float initialPostT0) = 0;

  virtual unsigned int GetPreT0ParIndex() const = 0;

  virtual float GetPreT0()  const = 0;
  virtual float GetPreAmp() const = 0;

  virtual float GetPostT0()  const = 0;
  virtual float GetPostAmp() const = 0;

  virtual float GetExpAmp()  const = 0;
};

class ATLAS_NOT_THREAD_SAFE ZDCPreExpFitWrapper : public ZDCFitWrapper
{
protected:
  float m_defaultTau;
  bool m_fixTau;

public:
  ZDCPreExpFitWrapper(std::shared_ptr<TF1> wrapperTF1, float defaultExpTau, bool fixTau) :
    ZDCFitWrapper(wrapperTF1), m_defaultTau(defaultExpTau), m_fixTau(fixTau)
    {}

  ZDCPreExpFitWrapper(std::shared_ptr<TF1> wrapperTF1, const std::vector<FitParameter>& defaultParamSet) :
    ZDCFitWrapper(wrapperTF1, defaultParamSet)
    {
      const auto & tauParamDescr = GetParameterDescr("tauexp");
      m_defaultTau = tauParamDescr.defaultValue();
      m_fixTau = tauParamDescr.fixed();
    }

  virtual void SetInitialExpPulse(float expamp) = 0;

  bool fixExpTau() const {return m_fixTau;}
  float getDefaultExpTau() const {return m_defaultTau;}
  
  virtual float GetExpAmp() const = 0;
  virtual float GetExpTau() const = 0;
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiVariableTaus : public ZDCFitWrapper
{
protected:
  bool m_fixTau1{false};
  bool m_fixTau2{false};

  float m_tau1{0};
  float m_tau2{0};

public:

  ZDCFitExpFermiVariableTaus(const std::string& tag, float tmin, float tmax, bool fixTau1, bool fixTau2, float tau1, float tau2);

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return GetWrapperTF1()->GetParameter(2);}
  virtual float GetTau2() const override {return GetWrapperTF1()->GetParameter(3);}

  virtual float GetTime() const override {
    const TF1* theTF1 = GetWrapperTF1();

    float fitT0 =  theTF1->GetParameter(1);

    float tau1 = theTF1->GetParameter(2);
    float tau2 = theTF1->GetParameter(3);

    // Correct the time to the maximum
    //
    if (tau2 > tau1) fitT0 += tau1 * std::log(tau2 / tau1 - 1.0);
    return fitT0;
  }

  virtual unsigned int GetNumShapeParameters() const override {return 1;}
      
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index == 0) return GetWrapperTF1()->GetParameter(4);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = theTF1->GetParameter(0);
    double constant = theTF1->GetParameter(4);

    if (amp > 0) return constant / amp;
    else return -1;
  }

  virtual double operator()(const double *x, const double *p)  override{
    return ZDCFermiExpFit(x, p);
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;
};

//
// A special version of the fermi*negative exponential function that includes a term to describe
//   the "reflection" effects we see in the ZDC+LHCf joint run due to the splitting of the ZDC
//   signals to send a copy to LHCf DAQ. It's not really a reflection but an artifact introduced
//   by the bandwidth limit of the linear fan-in/fan-out module that we used.
//
class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiVariableTausLHCf : public ZDCFitWrapper
{
protected:
  bool m_fixTau1{false};
  bool m_fixTau2{false};

  float m_tau1{0};
  float m_tau2{0};

public:

  ZDCFitExpFermiVariableTausLHCf(const std::string& tag, float tmin, float tmax, bool fixTau1, bool fixTau2, float tau1, float tau2);

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return GetWrapperTF1()->GetParameter(2);}
  virtual float GetTau2() const override {return GetWrapperTF1()->GetParameter(3);}

  virtual float GetTime() const override {
    const TF1* theTF1 = GetWrapperTF1();

    float fitT0 =  theTF1->GetParameter(1);

    float tau1 = theTF1->GetParameter(2);
    float tau2 = theTF1->GetParameter(3);

    // Correct the time to the maximum
    //
    if (tau2 > tau1) fitT0 += tau1 * std::log(tau2 / tau1 - 1.0);
    return fitT0;
  }

  virtual unsigned int GetNumShapeParameters() const override {return 5;}

  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 5) return GetWrapperTF1()->GetParameter(5+index);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = theTF1->GetParameter(0);
    double constant = theTF1->GetParameter(4);

    if (amp > 0) return constant / amp;
    else return 1;
  }

  virtual double operator()(const double *x, const double *p)  override{
    return ZDCFermiExpFitRefl(x, p);
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiVariableTausInduct : public ZDCFitWrapper
{
  static const std::map<std::string, std::vector<ZDCFitWrapper::FitParameter>> s_ConfigParamMap;
  
protected:
  bool m_fixTau1{false};
  bool m_fixTau2{false};
  bool m_fixDelta{false};
  
  float m_tau1{0};
  float m_tau2{0};

  float m_tFuncMax{-999};
  float m_funcMax{-999};
  float m_ampError{0};
  
  virtual void DoFinalize(const TFitResultPtr& fitPtr) override
  {
    TF1* theTF1 = GetWrapperTF1RawPtr();
    theTF1->SetNpx(20);
    m_tFuncMax = getInductFuncTimeMax(theTF1);
    if (std::isnan(m_tFuncMax)) {
      m_tFuncMax = -100; 
      m_funcMax = 0;
    }
    else {
      m_funcMax = GetWrapperTF1()->Eval(m_tFuncMax);
      if (std::isnan(m_funcMax)) {
	m_funcMax = 0;
      }
    }

    // Now evaluate the uncertainty on the amplitude
    //
    std::vector<double> tval(1, m_tFuncMax), funcUnc(1);
    fitPtr->GetConfidenceIntervals(1, 1, 1, tval.data(), funcUnc.data(), 0.68, true);

    m_ampError = funcUnc[0];
    
    theTF1->SetNpx(1000);
  }
  
public:

  ZDCFitExpFermiVariableTausInduct(const std::string& tag, float tmin, float tmax, bool fixTau1, bool fixTau2, float tau1, float tau2);

  ZDCFitExpFermiVariableTausInduct(const std::string& tag, const std::string& paramSet, float tmin, float tmax, bool fixTau1, bool fixTau2,
				   float tau1, float tau2, float period, float bI);

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  void FixDelta(float value)
  {
    m_fixDelta = true;
    ZDCFitWrapper::GetWrapperTF1()->FixParameter(9, value);
  }
  
  virtual float GetAmplitude() const override {
    double C = GetWrapperTF1()->GetParameter(4);
    if (finalized()) return m_funcMax - C;
    double time = getInductFuncTimeMax(GetWrapperTF1());
    if (std::isnan(time)) return 0;
    return GetWrapperTF1()->Eval(time) - C;
  }
  
  virtual float GetAmpError() const override {
    if (!finalized()) return -1;
    return m_ampError;
  }

  virtual float GetTau1() const override {return GetWrapperTF1()->GetParameter(2);}
  virtual float GetTau2() const override {return GetWrapperTF1()->GetParameter(3);}

  virtual float GetTime() const override {
    if (finalized()) return m_tFuncMax;
    else return getInductFuncTimeMax(GetWrapperTF1());
  }
    
  virtual unsigned int GetNumShapeParameters() const override {return 5;}

  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 5) return GetWrapperTF1()->GetParameter(4+index);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = GetAmplitude();
    double constant = theTF1->GetParameter(4);

    if (amp > 1e-6) return constant / amp;
    else return -1;
  }

  virtual double operator()(const double *x, const double *p)  override{
    return ZDCFermiExpFitInduct(x, p);
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiVariableTausRun3 : public ZDCFitExpFermiVariableTaus
{
public:
  ZDCFitExpFermiVariableTausRun3(const std::string& tag, float tmin, float tmax, bool fixTau1, bool fixTau2, float tau1, float tau2);
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiFixedTaus : public ZDCFitWrapper
{
private:
  float m_tau1{0};
  float m_tau2{0};

  float m_norm{0};
  float m_timeCorr{0};

  std::shared_ptr<TF1> m_expFermiFunc{};

public:

  ZDCFitExpFermiFixedTaus(const std::string& tag, float tmin, float tmax, float tau1, float tau2);

  ~ZDCFitExpFermiFixedTaus() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 2;}
    
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index == 0) return m_tau1;
    else if (index == 1) return m_tau2;
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double C = theTF1->GetParameter(2);
    return C / amp;
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double amp = p[0];
    double t0 = p[1];
    double C = p[2];

    double deltaT = x[0] - t0;

    double expFermi =  amp * m_norm * m_expFermiFunc->operator()(deltaT);

    return expFermi + C; // + bckgd;
  }
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiPrePulse : public ZDCPrePulseFitWrapper
{
private:
  float m_tau1{0};
  float m_tau2{0};
  float m_norm{0};
  float m_timeCorr{0};

  std::shared_ptr<TF1> m_expFermiFunc = 0;
  std::shared_ptr<TF1> m_expFermiPreFunc = 0;

public:
  ZDCFitExpFermiPrePulse(const std::string& tag, float tmin, float tmax, float tau1, float tau2);
  ~ZDCFitExpFermiPrePulse() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;


  virtual void SetInitialPrePulse(float amp, float t0, float /*expamp = 0*/, bool /*fixPrePulseToZero = false*/) override {
    GetWrapperTF1()->SetParameter(2, std::max(amp, (float) 1.5)); //1.5 here ensures that we're above lower limit
    GetWrapperTF1()->SetParameter(3, t0);
  }

  virtual void SetPrePulseT0Range(float tmin, float tmax) override;
  virtual void SetPostPulseT0Range(float /*tmin*/, float /*tmax*/, float /*initialPostT0*/) override {return;}

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual unsigned int GetPreT0ParIndex() const override {return 3;}

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetPreT0()  const override {return 0;}
  virtual float GetPreAmp() const override {return 0;}

  virtual float GetPostT0()  const override {return 0;}
  virtual float GetPostAmp() const override {return 0;}

  virtual float GetExpAmp() const override {return 0;}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 1;}
    
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 1) return GetWrapperTF1()->GetParameter(4);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();

    double maxTime = GetTime();

    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double preAmp = theTF1->GetParameter(2);
    double preT0 = theTF1->GetParameter(3);

    double deltaTPre = maxTime - preT0;
    double background = preAmp * m_norm * m_expFermiFunc->operator()(deltaTPre);

    return background / (amp + background);
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];
    double preAmp = p[2];
    double preT0 = p[3];
    double C = p[4];

    double deltaT = t - t0;
    double deltaTPre = t - preT0;

    // We subtract off the  value of the pre-pulse at the minimum time (nominally 0,
    //   but can change if we exclude early samples) to account for the subtraction of the pre-sample
    //
    double deltaPresamp = GetTMinAdjust() - preT0;

    // double bckgd = linSlope*t;

    double pulse1 =  amp*m_norm*m_expFermiFunc->operator()(deltaT);
    double pulse2 =  preAmp * m_norm * (m_expFermiFunc->operator()(deltaTPre) -
					m_expFermiFunc->operator()(deltaPresamp));

    return C + pulse1 + pulse2;// + bckgd;
  }
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiLHCfPrePulse : public ZDCPrePulseFitWrapper
{
private:
  float m_tau1{0};
  float m_tau2{0};
  float m_timeCorr{0};

  double m_preNorm{1.};
  
  std::shared_ptr<TF1> m_expFermiLHCfFunc = 0;
  std::shared_ptr<TF1> m_expFermiPreFunc = 0;

public:
  ZDCFitExpFermiLHCfPrePulse(const std::string& tag, float tmin, float tmax, float tau1, float tau2);
  ~ZDCFitExpFermiLHCfPrePulse() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;


  virtual void SetInitialPrePulse(float amp, float t0, float /*expamp = 0*/, bool /*fixPrePulseToZero = false*/) override
  {
    double ampMin, ampMax;
    
    GetWrapperTF1()->GetParLimits(2, ampMin, ampMax);
    double initialAmp = std::min<double>(std::max<double>(amp, ampMin), ampMax);
    
    GetWrapperTF1()->SetParameter(4, initialAmp);
    GetWrapperTF1()->SetParameter(5, t0);
  }

  virtual void SetPrePulseT0Range(float tmin, float tmax) override;
  virtual void SetPostPulseT0Range(float /*tmin*/, float /*tmax*/, float /*initialPostT0*/) override {return;}

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual unsigned int GetPreT0ParIndex() const override {return 3;}

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetPreT0()  const override {return GetWrapperTF1()->GetParameter(3);}
  virtual float GetPreAmp() const override {return GetWrapperTF1()->GetParameter(3);}

  virtual float GetPostT0()  const override {return 0;}
  virtual float GetPostAmp() const override {return 0;}

  virtual float GetExpAmp() const override {return 0;}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 1;}
  
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 1) return GetWrapperTF1()->GetParameter(6);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();

    double maxTime = GetTime();

    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double preAmp = theTF1->GetParameter(2);
    double preT0 = theTF1->GetParameter(3);

    double deltaTPre = maxTime - preT0;
    double background = preAmp * m_preNorm * m_expFermiLHCfFunc->operator()(deltaTPre);

    return background / (amp + background);
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];
    double tau1 = p[2];
    double tau2 = p[3];
    double preAmp = p[4];
    double preT0 = p[5];
    double C = p[6];

    m_expFermiLHCfFunc->SetParameter(0, amp);
    m_expFermiLHCfFunc->SetParameter(2, tau1);
    m_expFermiLHCfFunc->SetParameter(3, tau2);
    m_expFermiLHCfFunc->SetParameter(4, tau2);

    double deltaT = t - t0;
    double deltaTPre = t - preT0;

    // We subtract off the  value of the pre-pulse at the minimum time (nominally 0,
    //   but can change if we exclude early samples) to account for the subtraction of the pre-sample
    //
    double deltaPresamp = GetTMinAdjust() - preT0;

    double pulse1 =  m_expFermiLHCfFunc->operator()(deltaT);
    double pulse2 =  preAmp * m_preNorm * (m_expFermiPreFunc->operator()(deltaTPre) -
					   m_expFermiPreFunc->operator()(deltaPresamp));

    return C + pulse1 + pulse2;
  }
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiPreExp : public ZDCPreExpFitWrapper
{
private:
  float m_tau1{0};
  float m_tau2{0};
  float m_timeCorr{0};
  double m_norm{};
  
  std::shared_ptr<TF1> m_expFermiFunc{0};
  std::shared_ptr<TF1> m_expFermiPreFunc{0};

public:
  ZDCFitExpFermiPreExp(const std::string& tag, float tmin, float tmax, float tau1, float tau2,
			   float defExpTau, float fixExpTau);
  ~ZDCFitExpFermiPreExp() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void SetInitialExpPulse(float amp) override
  {
    GetWrapperTF1()->SetParameter(2, std::max(amp, (float) 0.5)); //0.5 here ensures that we're above lower limit (0)   
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual float GetExpAmp() const override {return GetWrapperTF1()->GetParameter(2);}
  virtual float GetExpTau() const override {return GetWrapperTF1()->GetParameter(3);}

  virtual unsigned int GetNumShapeParameters() const override {return 2;}

  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 2) return GetWrapperTF1()->GetParameter(index + 4);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double maxTime = GetTime();

    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double preAmp = theTF1->GetParameter(2);
    double preT0 = theTF1->GetParameter(3);

    double deltaTPre = maxTime - preT0;
    double background = preAmp * m_norm * m_expFermiFunc->operator()(deltaTPre);

    return background / (amp + background);
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];
    double expAmp = p[2];
    double expTau = p[3];
    double expSqrtTau = p[4];
    double C = p[5];

    double deltaT = t - t0;
    double pulse =  amp * m_norm * m_expFermiFunc->operator()(deltaT);

    // We subtract off the value of the exponential pulse at the minimum time (nominally 0),
    //   because it would have been included in the baseline subtraction
    //
    double tRef = GetTMinAdjust();
    double expPre = 0;
    if (t > 0 && std::abs(expSqrtTau)>1e-6) expPre = expAmp * (std::exp(-t/expTau-expSqrtTau*std::sqrt(t)) - std::exp(-tRef/expTau));
    else expPre = expAmp * (std::exp(-t/expTau) - std::exp(-tRef/expTau));
      
    return C + pulse + expPre;
  }
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiLHCfPreExp : public ZDCPreExpFitWrapper
{
private:
  float m_tau1{0};
  float m_tau2{0};
  float m_timeCorr{0};
  
  std::shared_ptr<TF1> m_expFermiLHCfFunc{};
  std::shared_ptr<TF1> m_expFermiLHCfPreFunc{};

public:
  ZDCFitExpFermiLHCfPreExp(const std::string& tag, float tmin, float tmax, float tau1, float tau2,
			   float defExpTau, float fixExpTau);
  ~ZDCFitExpFermiLHCfPreExp() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void SetInitialExpPulse(float amp) override
  {
    GetWrapperTF1()->SetParameter(4, std::max(amp, (float) 0.5)); //0.5 here ensures that we're above lower limit (0)   
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetTime() const override {
    const TF1* theTF1 = GetWrapperTF1();

    float fitT0 =  theTF1->GetParameter(1);

    float tau1 = theTF1->GetParameter(2);
    float tau2 = theTF1->GetParameter(3);

    // Correct the time to the maximum
    //
    if (tau2 > tau1) fitT0 += tau1 * std::log(tau2 / tau1 - 1.0);
    return fitT0;
  }

  virtual float GetExpAmp() const override {return GetWrapperTF1()->GetParameter(4);}
  virtual float GetExpTau() const override {return GetWrapperTF1()->GetParameter(5);}

  virtual unsigned int GetNumShapeParameters() const override {return 1;}
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 1) return GetWrapperTF1()->GetParameter(5);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;

    double maxTime = GetTime();
    
    double expAmp = theTF1->GetParameter(4);
    double expTau = theTF1->GetParameter(5);
    double bexpSqrt = theTF1->GetParameter(6);

    double tRef = GetTMinAdjust();
    double expPre = expAmp * (std::exp(-maxTime/expTau - bexpSqrt*maxTime*maxTime) - std::exp(-tRef/expTau - bexpSqrt*tRef*tRef));

    return expPre / (amp + expPre);
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];

    double tau1 = p[2];
    double tau2 = p[3];
    
    double expAmp = p[4];
    double expTau = p[5];
    double bexpSqrt = p[6];
    double reflFrac = p[7];

    m_expFermiLHCfFunc->SetParameter(0, amp);
    m_expFermiLHCfFunc->SetParameter(2, tau1);
    m_expFermiLHCfFunc->SetParameter(3, tau2);
    m_expFermiLHCfFunc->SetParameter(6, reflFrac);

    m_timeCorr = m_tau1 * std::log(m_tau2 / m_tau1 - 1.0);

    double deltaT = t - t0;
    double pulse = m_expFermiLHCfFunc->operator()(deltaT);

    // We subtract off the value of the exponential pulse at the minimum time (nominally 0),
    //   because it would have been included in the baseline subtraction
    //
    double tRef = GetTMinAdjust();
    double expPre = 0;

    expPre = expAmp * (std::exp(-t/expTau - bexpSqrt*t*t) - std::exp(-tRef/expTau - bexpSqrt*tRef*tRef));
      
    return pulse + expPre;
  }
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiInductPreExp : public ZDCPreExpFitWrapper
{
  static const std::map<std::string, std::vector<ZDCFitWrapper::FitParameter>> s_ConfigParamMap;

  float m_tau1{0};
  float m_tau2{0};

  float m_tFuncMax{-999};
  float m_funcMax{-999};
  float m_ampError{0};

  std::shared_ptr<TF1> m_expFermiInductFunc{0};
  std::shared_ptr<TF1> m_expFermiPreFunc{0};

  virtual void DoFinalize(const TFitResultPtr& fitPtr) override
  {
    m_expFermiInductFunc->SetNpx(20);
    double t0 = GetWrapperTF1()->GetParameter(1);
    double tsubtr = getInductFuncTimeMax(m_expFermiInductFunc.get());
    if (std::isnan(tsubtr)) {
      m_tFuncMax = -100; 
      m_funcMax = 0;
    }
    else {
      m_tFuncMax = tsubtr + t0;
      m_funcMax = m_expFermiInductFunc->Eval(tsubtr);
      if (std::isnan(m_funcMax)) {
	m_funcMax = 0;
      }
    }

    // Now evaluate the uncertainty on the amplitude
    //
    std::vector<double> tval(1, m_tFuncMax), funcUnc(1);
    fitPtr->GetConfidenceIntervals(1, 1, 1, tval.data(), funcUnc.data(), 0.68, true);

    m_ampError = funcUnc[0];

    m_expFermiInductFunc->SetNpx(1000);
  }

public:
  ZDCFitExpFermiInductPreExp(const std::string& tag, float tmin, float tmax, float tau1, float tau2,
			   float defExpTau, float fixExpTau);
  ZDCFitExpFermiInductPreExp(const std::string& tag, const std::string& overRideParams, float tmin, float tmax,
			     float tau1, float tau2, float period = 0, float bI = -1);
  ~ZDCFitExpFermiInductPreExp() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void SetInitialExpPulse(float amp) override
  {
    GetWrapperTF1()->SetParameter(2, std::max(amp, (float) 0.5)); //0.5 here ensures that we're above lower limit (0)   
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual float GetAmplitude() const override {
    if (finalized()) return m_funcMax;
    float timeMax = getInductFuncTimeMax(m_expFermiInductFunc.get());
    if (std::isnan(timeMax)) return 0;

    return m_expFermiInductFunc->Eval(timeMax);
  }
  
  virtual float GetAmpError() const override {
    if (!finalized()) return -1;
    return m_ampError;
  }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetTime() const override {
    if (finalized()) return m_tFuncMax;
    
    double timeMax = getInductFuncTimeMax(m_expFermiInductFunc.get());
    if (std::isnan(timeMax)) {
      return -100;
    }
    else return + GetWrapperTF1()->GetParameter(1);
  }

  virtual float GetExpAmp() const override {return GetWrapperTF1()->GetParameter(2);}
  virtual float GetExpTau() const override {return GetWrapperTF1()->GetParameter(3);}

  virtual unsigned int GetNumShapeParameters() const override {return 3;}

  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 3) {
      if (index == 0) return GetWrapperTF1()->GetParameter(4);
      if (index == 1) return GetWrapperTF1()->GetParameter(6);
      if (index == 2) return GetWrapperTF1()->GetParameter(7);
    }
    throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = theTF1->GetParameter(0);
    if (amp < 1e-6) return -1;

    double maxTime = GetTime();
    
    double expAmp = theTF1->GetParameter(2);
    double expTau = theTF1->GetParameter(3);
    double bexpSqrt = theTF1->GetParameter(4);

    double tRef = GetTMinAdjust();
    double expPre = expAmp * (std::exp(-maxTime/expTau - bexpSqrt*maxTime*maxTime) - std::exp(-tRef/expTau - bexpSqrt*tRef*tRef));

    if (amp + expPre > 1e-6) {
      return expPre / (amp + expPre);
    }
    else {
      return -1;
    }
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];

    double expAmp = p[2];
    double expTau = p[3];
    double bexpSqrt = p[4];
    double C = p[5];
    double period = p[6];
    double inductA = p[7];
    double inductB = p[8];
    double bI = p[9];

    m_expFermiInductFunc->SetParameter(0, amp);
    m_expFermiInductFunc->SetParameter(5, period);
    m_expFermiInductFunc->SetParameter(6, inductA);
    m_expFermiInductFunc->SetParameter(7, inductB);
    m_expFermiInductFunc->SetParameter(8, bI);

    double deltaT = t - t0;
    double pulse = m_expFermiInductFunc->operator()(deltaT);

    // We subtract off the value of the exponential pulse at the minimum time (nominally 0),
    //   because it would have been included in the baseline subtraction
    //
    double tRef = GetTMinAdjust();
    double expPre = 0;

    expPre = expAmp * (std::exp(-t/expTau - bexpSqrt*t*t) - std::exp(-tRef/expTau - bexpSqrt*tRef*tRef));
      
    double func = pulse + C + expPre;
    if (std::isnan(func)) {
      std::cout << "Nan in ZDCFermiExpFitInductPreExp: t = " << t << "amp, t0 = " << amp << ", " << t0
		<< ", expAmp, expTau, bexpSqrt = " << expAmp << ", " << expTau << ", " << bexpSqrt
		<< ", C = " << C << ", period = " << period << ", acos, bsin = " <<  inductA << ", " << inductB
		<< ", bI = " << bI << std::endl;
    }
    return func;
  }
};

class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiInductPrePulse : public ZDCPrePulseFitWrapper
{
  static const std::map<std::string, std::vector<ZDCFitWrapper::FitParameter>> s_ConfigParamMap;

  float m_tau1{0};
  float m_tau2{0};

  float m_tFuncMax{-999};
  float m_funcMax{-999};
  float m_ampError{0};
  
  double m_preNorm{1.};
  
  std::shared_ptr<TF1> m_expFermiInductFunc = 0;
  std::shared_ptr<TF1> m_expFermiPreFunc = 0;

  virtual void DoFinalize(const TFitResultPtr& fitPtr) override
  {
    m_expFermiInductFunc->SetNpx(20);
    double t0 = GetWrapperTF1()->GetParameter(1);
    double tsubtr = getInductFuncTimeMax(m_expFermiInductFunc.get());
      
    m_tFuncMax = tsubtr + t0;
    m_funcMax = m_expFermiInductFunc->Eval(tsubtr);
    if (std::isnan(m_funcMax)) {
      m_funcMax = 0;
    }

    // Now evaluate the uncertainty on the amplitude
    //
    std::vector<double> tval(1, m_tFuncMax), funcUnc(1);
    fitPtr->GetConfidenceIntervals(1, 1, 1, tval.data(), funcUnc.data(), 0.68, true);

    m_ampError = funcUnc[0];
  }

public:
  ZDCFitExpFermiInductPrePulse(const std::string& tag, float tmin, float tmax, float tau1, float tau2);
  ZDCFitExpFermiInductPrePulse(const std::string& tag, const std::string & overRideParams, float tmin, float tmax,
			       float tau1, float tau2, float period, float bI);

  ~ZDCFitExpFermiInductPrePulse() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;


  virtual void SetInitialPrePulse(float amp, float t0, float /*expamp = 0*/, bool /*fixPrePulseToZero = false*/) override
  {
    double ampMin, ampMax;
    
    GetWrapperTF1()->GetParLimits(2, ampMin, ampMax);
    double initialAmp = std::min<double>(std::max<double>(amp, ampMin), ampMax);
    
    GetWrapperTF1()->SetParameter(2, initialAmp);
    GetWrapperTF1()->SetParameter(3, t0);
  }

  virtual void SetPrePulseT0Range(float tmin, float tmax) override;
  virtual void SetPostPulseT0Range(float /*tmin*/, float /*tmax*/, float /*initialPostT0*/) override {return;}

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual unsigned int GetPreT0ParIndex() const override {return 3;}

  virtual float GetAmplitude() const override {
    if (finalized()) return m_funcMax;
    return m_expFermiInductFunc->Eval(getInductFuncTimeMax(m_expFermiInductFunc.get()));
  }

  virtual float GetAmpError() const override {
    if (!finalized()) return -1;
    return m_ampError;
  }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetPreT0()  const override {return GetWrapperTF1()->GetParameter(3);}
  virtual float GetPreAmp() const override {return GetWrapperTF1()->GetParameter(2);}

  virtual float GetPostT0()  const override {return 0;}
  virtual float GetPostAmp() const override {return 0;}

  virtual float GetExpAmp() const override {return 0;}

  virtual float GetTime() const override {
    if (finalized()) return m_tFuncMax;
    return getInductFuncTimeMax(m_expFermiInductFunc.get()) +  GetWrapperTF1()->GetParameter(1);
  }

  virtual unsigned int GetNumShapeParameters() const override {return 5;}
  
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 5) {
      return GetWrapperTF1()->GetParameter(index + 4);
    }
    throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();

    double maxTime = GetTime();

    double amp = theTF1->GetParameter(0);
    if (amp < 1e-6) return -1;
    
    double preAmp = theTF1->GetParameter(2);
    double preT0 = theTF1->GetParameter(3);

    double deltaTPre = maxTime - preT0;
    double background = preAmp * m_preNorm * m_expFermiInductFunc->operator()(deltaTPre);

    if (amp + background > 1e-6) return background / (amp + background);
    else return -1;
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];
    double preAmp = p[2];
    double preT0 = p[3];
    double C = p[4];
    double period = p[5];
    double indA = p[6];
    double indB = p[7];
    double bI = p[8];

    m_expFermiInductFunc->SetParameter(0, amp);
    m_expFermiInductFunc->SetParameter(5, period);
    m_expFermiInductFunc->SetParameter(6, indA);
    m_expFermiInductFunc->SetParameter(7, indB);
    m_expFermiInductFunc->SetParameter(8, bI);

    double deltaT = t - t0;
    double deltaTPre = t - preT0;

    // We subtract off the  value of the pre-pulse at the minimum time (nominally 0,
    //   but can change if we exclude early samples) to account for the subtraction of the pre-sample
    //
    double deltaPresamp = GetTMinAdjust() - preT0;

    double pulse1 =  m_expFermiInductFunc->operator()(deltaT);
    double pulse2 =  preAmp * m_preNorm * (m_expFermiPreFunc->operator()(deltaTPre) -
					   m_expFermiPreFunc->operator()(deltaPresamp));
    double func = C + pulse1 + pulse2;
    if (std::isnan(func)) {
      std::cout << "Nan in ZDCFermiExpFitInductPrePulse: t = " << t << "amp, t0 = " << amp << ", " << t0 << ", preAmp, preT0= "
		<< preAmp << ", " << preT0 << ", C = " << C << ", period = " << period
		<< ", acos, bsin = " << indA << ", " << indB << ", bI = " << bI << std::endl;
    }

    return func;
  }
};


// ----------------------------------------------------------------------
class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiLinearFixedTaus : public ZDCFitWrapper
{
private:
  float m_tau1{};
  float m_tau2{};

  float m_norm{};
  float m_timeCorr{};

  std::shared_ptr<TF1> m_expFermiFunc;

public:

  ZDCFitExpFermiLinearFixedTaus(const std::string& tag, float tmin, float tmax, float tau1, float tau2);

  ~ZDCFitExpFermiLinearFixedTaus() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 2;}
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 2) return GetWrapperTF1()->GetParameter(index + 2);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();
    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double slope = theTF1->GetParameter(2);

    double background = slope * GetTime();
    return background / amp;
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double amp    = p[0];
    double t0     = p[1];
    double deltaT = x[0] - t0;

    double bckgd = p[2] * x[0] + p[3];

    double expFermi =  amp * m_norm * m_expFermiFunc->operator()(deltaT);

    return expFermi + bckgd;
  }
};

// ----------------------------------------------------------------------
class ATLAS_NOT_THREAD_SAFE ZDCFitExpFermiLinearPrePulse : public ZDCPrePulseFitWrapper
{
private:
  float m_tau1{};
  float m_tau2{};
  float m_norm{};
  float m_timeCorr{};
  std::shared_ptr<TF1> m_expFermiFunc;

public:
  ZDCFitExpFermiLinearPrePulse(const std::string& tag, float tmin, float tmax, float tau1, float tau2);
  ~ZDCFitExpFermiLinearPrePulse() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual void SetInitialPrePulse(float amp, float t0, float /*expamp = 0*/, bool /*fixPrePulseToZero = false*/) override {
    GetWrapperTF1()->SetParameter(2, std::max(amp, (float) 1.5)); //1.5 here ensures that we're above lower limit
    GetWrapperTF1()->SetParameter(3, t0);
  }

  virtual void SetPrePulseT0Range(float tmin, float tmax) override;
  virtual void SetPostPulseT0Range(float /*tmin*/, float /*tmax*/, float /*initialPostT0*/) override {return;}

  unsigned int GetPreT0ParIndex() const override {return 3;}

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetPreT0()  const override {
    float fitPreT0 =  GetWrapperTF1()->GetParameter(3);

    // Correct the time to the maximum
    //
    fitPreT0 += m_timeCorr;

    return fitPreT0;
  }
  virtual float GetPreAmp() const override {return GetWrapperTF1()->GetParameter(2);}

  virtual float GetPostT0()  const override {return 0;}
  virtual float GetPostAmp() const override {return 0;}

  virtual float GetExpAmp() const override {return 0;}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 1;}

  virtual float GetShapeParameter(size_t index) const override
  {
    if (index < 1) return GetWrapperTF1()->GetParameter(index + 4);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();

    double maxTime = GetTime();

    double amp = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double preAmp = theTF1->GetParameter(2);
    double preT0 = theTF1->GetParameter(3);
    double slope = theTF1->GetParameter(4);

    double deltaTPre = maxTime - preT0;

    double background = slope * maxTime + preAmp * m_norm * (m_expFermiFunc->operator()(deltaTPre) -
                        m_expFermiFunc->operator()(-preT0));

    return background / amp;
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp = p[0];
    double t0 = p[1];
    double preAmp = p[2];
    double preT0 = p[3];
    double linSlope = p[4];

    double deltaT = t - t0;
    double deltaTPre = t - preT0;

    // We subtract off the  value of the pre-pulse at the minimum time (nominally 0,
    //   but can change if we exclude early samples) to account for the subtraction of the pre-sample
    //
    double deltaPresamp = GetTMinAdjust() - preT0;

    double pulse1 =  amp * m_norm * m_expFermiFunc->operator()(deltaT);
    double pulse2 =  preAmp * m_norm * (m_expFermiFunc->operator()(deltaTPre) -
                                        m_expFermiFunc->operator()(deltaPresamp));

    double bckgd = linSlope * (t - deltaPresamp) + p[5];

    return pulse1 + pulse2 + bckgd;
  }
};



// ----------------------------------------------------------------------
class ATLAS_NOT_THREAD_SAFE ZDCFitComplexPrePulse : public ZDCPrePulseFitWrapper
{
private:
  float m_tau1{};
  float m_tau2{};
  float m_norm{};
  float m_timeCorr{};
  std::shared_ptr<TF1> m_expFermiFunc;

public:
  ZDCFitComplexPrePulse(const std::string& tag, float tmin, float tmax, float tau1, float tau2);
  ~ZDCFitComplexPrePulse() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void SetInitialPrePulse(float amp, float t0, float expamp, bool /*fixPrePulseToZero = false*/) override {
    GetWrapperTF1()->SetParameter(2, std::max(amp, (float) 1.5)); //1.5 here ensures that we're above lower limit
    GetWrapperTF1()->SetParameter(3, t0);
    GetWrapperTF1()->SetParameter(6, std::max(std::abs(expamp), (float) 1.5));
  }
  
  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual void SetPrePulseT0Range(float tmin, float tmax) override;
  virtual void SetPostPulseT0Range(float /*tmin*/, float /*tmax*/, float /*initialPostT0*/) override {return;}

  unsigned int GetPreT0ParIndex() const override {return 3;}

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError() const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetPreT0()  const override {
    float fitPreT0 =  GetWrapperTF1()->GetParameter(3);

    // Correct the time to the maximum
    //
    fitPreT0 += m_timeCorr;

    return fitPreT0;
  }
  virtual float GetPreAmp() const override {return GetWrapperTF1()->GetParameter(2);}

  virtual float GetPostT0()  const override {return 0;}
  virtual float GetPostAmp() const override {return 0;}

  virtual float GetExpAmp() const override {return GetWrapperTF1()->GetParameter(6);}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 3;}
    
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index <  3) return GetWrapperTF1()->GetParameter(4 + index);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();

    double maxTime = GetTime();

    double amp    = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    
    double preAmp = theTF1->GetParameter(2);
    double preT0  = theTF1->GetParameter(3);
    double slope  = theTF1->GetParameter(4);

    double deltaTPre = maxTime - preT0;

    double background = slope * maxTime + preAmp * m_norm * (m_expFermiFunc->operator()(deltaTPre) -
                        m_expFermiFunc->operator()(-preT0));

    return background / amp;
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp      = p[0];
    double t0       = p[1];
    double preAmp   = p[2];
    double preT0    = p[3];
    double linSlope = p[4];
    double linConst = p[5];
    double expamp   = p[6];

    double deltaT    = t - t0;
    double deltaTPre = t - preT0;

    // We subtract off the  value of the pre-pulse at the minimum time (nominally 0,
    //   but can change if we exclude early samples) to account for the subtraction of the pre-sample
    //
    double deltaPresamp = GetTMinAdjust() - preT0;

    double pulse1 =  amp    * m_norm *  m_expFermiFunc->operator()(deltaT);
    double pulse2 =  preAmp * m_norm * (m_expFermiFunc->operator()(deltaTPre) - m_expFermiFunc->operator()(deltaPresamp));

    double linBG = linSlope * (t - deltaPresamp) + linConst;
    double expBG = expamp * std::exp(-(t) / m_tau2) - expamp;  // deltaPresamp

    return pulse1 + pulse2 + linBG + expBG;
  }
};


// ----------------------------------------------------------------------
class ATLAS_NOT_THREAD_SAFE ZDCFitGeneralPulse : public ZDCPrePulseFitWrapper
{
private:
  float m_tau1{};
  float m_tau2{};
  float m_norm{};
  float m_timeCorr{};
  std::shared_ptr<TF1> m_expFermiFunc;

public:
  ZDCFitGeneralPulse(const std::string& tag, float tmin, float tmax, float tau1, float tau2);
  ~ZDCFitGeneralPulse() {}

  virtual void DoInitialize(float initialAmp, float initialT0, float ampMin, float ampMax) override;
  virtual void SetT0FitLimits(float tMin, float tMax) override;

  virtual void SetInitialPrePulse(float amp, float t0, float expamp, bool fixPrePulseToZero) override {
    GetWrapperTF1()->ReleaseParameter(2);
    GetWrapperTF1()->ReleaseParameter(3);
    GetWrapperTF1()->SetParameter(2, std::max(amp, (float) 1.5)); //1.5 here ensures that we're above lower limit
    GetWrapperTF1()->SetParameter(3, std::max(t0, (float) 20.0));
    GetWrapperTF1()->SetParameter(6, std::max(std::abs(expamp), (float) 1.5));

    if (fixPrePulseToZero) {
      GetWrapperTF1()->FixParameter(2, 0. );
      GetWrapperTF1()->FixParameter(3, 20.);
    }
  }

  virtual void doConstrainFit() override;
  virtual void doUnconstrainFit() override;

  virtual void SetPrePulseT0Range(float tmin, float tmax) override;
  virtual void SetPostPulseT0Range(float tmin, float tmax, float initialPostT0) override;

  unsigned int GetPreT0ParIndex() const override {return 3;}

  virtual float GetAmplitude() const override {return GetWrapperTF1()->GetParameter(0); }
  virtual float GetAmpError()  const override {return GetWrapperTF1()->GetParError(0); }

  virtual float GetTau1() const override {return m_tau1;}
  virtual float GetTau2() const override {return m_tau2;}

  virtual float GetPreT0()  const override {
    float fitPreT0 =  GetWrapperTF1()->GetParameter(3);

    // Correct the time to the maximum
    //
    fitPreT0 += m_timeCorr;

    return fitPreT0;
  }
  virtual float GetPreAmp() const override {return GetWrapperTF1()->GetParameter(2);}

  virtual float GetPostT0()  const override {
    float fitPostT0 =  GetWrapperTF1()->GetParameter(8);

    // Correct the time to the maximum
    //
    fitPostT0 += m_timeCorr;

    return fitPostT0;
  }
  virtual float GetPostAmp() const override {return GetWrapperTF1()->GetParameter(7);}

  virtual float GetExpAmp() const override {return GetWrapperTF1()->GetParameter(6);}

  virtual float GetTime() const override {
    return GetWrapperTF1()->GetParameter(1) + m_timeCorr; // Correct the time to the maximum
  }

  virtual unsigned int GetNumShapeParameters() const override {return 5;}
    
  virtual float GetShapeParameter(size_t index) const override
  {
    if (index <  5) return GetWrapperTF1()->GetParameter(index + 4);
    else throw std::runtime_error("Fit parameter does not exist.");
  }

  virtual float GetBkgdMaxFraction() const override
  {
    const TF1* theTF1 = ZDCFitWrapper::GetWrapperTF1();

    double maxTime = GetTime();

    double amp    = theTF1->GetParameter(0);
    if (amp <= 0) return -1;
    double preAmp = theTF1->GetParameter(2);
    double preT0  = theTF1->GetParameter(3);
    double slope  = theTF1->GetParameter(4);

    double deltaTPre = maxTime - preT0;

    double background = slope * maxTime + preAmp * m_norm * (m_expFermiFunc->operator()(deltaTPre) -
                        m_expFermiFunc->operator()(-preT0));

    return background / amp;
  }

  virtual double operator() (const double *x, const double *p) override
  {
    double t = x[0];

    double amp      = p[0];
    double t0       = p[1];
    double preAmp   = p[2];
    double preT0    = p[3];
    double linSlope = p[4];
    double linConst = p[5];
    double expamp   = p[6];
    double postAmp  = p[7];
    double postT0   = p[8];

    double deltaT     = t - t0;
    double deltaTPre  = t - preT0;
    double deltaTPost = t - postT0;

    // We subtract off the  value of the pre-pulse at the minimum time (nominally 0,
    //   but can change if we exclude early samples) to account for the subtraction of the pre-sample
    //
    double deltaPresamp = GetTMinAdjust() - preT0;

    double pulse1 =  amp     * m_norm *  m_expFermiFunc->operator()(deltaT);
    double pulse2 =  preAmp  * m_norm * (m_expFermiFunc->operator()(deltaTPre) - m_expFermiFunc->operator()(deltaPresamp));
    double pulse3 =  postAmp * m_norm *  m_expFermiFunc->operator()(deltaTPost);

    double linBG = linSlope * t + linConst;
    double expBG = expamp * std::exp(-(t) / m_tau2) - expamp * std::exp(-(GetTMinAdjust()) / m_tau2);  // deltaPresamp

    return pulse1 + pulse2 + pulse3 + linBG + expBG;
  }
};

double getInductFuncTimeMax(const TF1* theTF1)
{
  float fitT0 = theTF1->GetParameter(1);
  
  float tau1 = theTF1->GetParameter(2);
  float tau2 = theTF1->GetParameter(3);
  
  // Correct the time to the maximum
  //
  double corrT0 = fitT0;
  if (tau2 > tau1) {
    corrT0 += tau1 * std::log(tau2 / tau1 - 1.0);
  }
  
  double deltaT = std::max<double>(tau2, theTF1->GetParameter(5)/2);
  double tmin = corrT0 - deltaT/2;
  double tmax = corrT0 + deltaT;
  
  return theTF1->GetMaximumX(tmin, tmax, 1e-5, 20, false);
}


 double ZDCFermiExpFit(const double* xvec, const double* pvec)
{
  double t = xvec[0];

  double amp = pvec[0];
  double t0 = pvec[1];
  double tau1 = pvec[2];
  double tau2 = pvec[3];
  double C = pvec[4];

  double tauRatio = tau2 / tau1;
  double tauRatioMinunsOne = tauRatio - 1;

  double norm = (std::pow(1. / tauRatioMinunsOne, 1. / (1 + tauRatio)) /
		 ( 1 + std::pow(1. / tauRatioMinunsOne, 1. / (1 + 1 / tauRatio))));

  double deltaT = t - t0;
  if (deltaT < 0) deltaT = 0;

  double expTerm = std::exp(-deltaT / tau2);
  double fermiTerm = 1. / (1. + std::exp(-(t - t0) / tau1));

  return amp * expTerm * fermiTerm / norm + C; 
}

 double ZDCFermiExpFitRefl(const double* xvec, const double* pvec)
{
  double t = xvec[0];

  double amp = pvec[0];
  double t0 = pvec[1];
  double tau1 = pvec[2];
  double tau2 = pvec[3];
  double C = pvec[4];
  
  double refldelay = pvec[5];
  double reflFrac = pvec[6];
  double reflwidth = pvec[7];
  double delta = pvec[8];
  
  double tauRatio = tau2 / tau1;
  double tauRatioMinunsOne = tauRatio - 1;

  double norm = std::pow(1. / tauRatioMinunsOne, 1. / (1 + tauRatio)) /
    ( 1 + std::pow(1. / tauRatioMinunsOne, 1. / (1 + 1 / tauRatio))) ;

  double deltaT = t - t0;
  if (deltaT < 0) deltaT = 0;

  // Note: the small constant added here accounts for the very long tail on the pulse 
  //   which doesn't go to zero over the time range that we sample
  //
  double expTerm = delta + std::exp(-deltaT / tau2);
  double fermiTerm = 1. / (1. + std::exp(-(t - t0) / tau1));

  double deltaTRefl = deltaT - refldelay;
  double reflTerm =  -reflFrac*amp*std::exp(-0.5*deltaTRefl*deltaTRefl/reflwidth/reflwidth);

  return amp * expTerm * fermiTerm / norm + C + reflTerm; 
}

double ZDCFermiExpFitInduct(const double* xvec, const double* pvec)
{
  double t = xvec[0];

  double amp = pvec[0];
  double t0 = pvec[1];
  double tau1 = pvec[2];
  double tau2 = pvec[3];
  double C = pvec[4];
  
  double period = pvec[5];
  double A = pvec[6];
  double B = pvec[7];
  double bI = pvec[8];
  double delta = pvec[9];

  double twoPiOverPeriod = 2.0*M_PI/period;

  double deltaT = t - t0;
  double deltaTInduct = deltaT;
  double expTerm = 1, fermiTerm = 1, inductTerm = 1;

  if (deltaT > 0) {
    double inductNorm = (1.0 + A*std::cos(B));

    inductTerm = (1.0 + std::exp(-bI*deltaTInduct)*(A*std::cos(deltaTInduct*twoPiOverPeriod - B)))/inductNorm;
    expTerm = delta + (1.0-delta)*std::exp(-deltaT / tau2)*inductTerm;
  }
  fermiTerm = 1. / (1. + std::exp(-deltaT / tau1));

  double func = amp * expTerm * fermiTerm + C;  
  return func;
}

#endif
