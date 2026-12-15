/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// W' -> W Z hook: flat pT (as WprimeWZFlatPtMass6) plus independently flat
// W AND Z masses, with exact four-momentum conservation, and optional
// W/Z polarisation applied *after* the mass change.
//
// Differences w.r.t. WprimeWZFlatPtMass6:
//  - both W and Z masses are drawn flat in [mMinW,mMaxW] and [mMinZ,mMaxZ];
//  - W and Z get the exact two-body momentum in the W' rest frame (keeping the
//    W' four-momentum and the W direction in the W' frame);
//  - boson daughters get the exact two-body momentum in the boson rest frame,
//    also for massive daughters (b, c quarks), keeping their direction;
//  - W and Z are identified by PDG id via indices (no Particle& reassignment);
//  - no hard-coded 600/700 GeV caps: events are vetoed only if kinematically
//    impossible (mW + mZ >= mW', or mV <= m1 + m2);
//  - optional polarisation (PolMode, same convention as WZPolarization:
//    0 isotropic, 1 longitudinal, 2 transverse sum, 3 trans+, 4 trans-),
//    done w.r.t. the *final* boson flight direction in the lab.
//    Use this instead of the separate WZPolarization hook, which acts
//    before the process-level mass change.
//
// Polarisation convention (same as WZPolarization):
//   theta* is the angle of the first daughter in the boson rest frame, reached
//   by a pure boost from the hard-process (lab) frame, w.r.t. the boson flight
//   direction in that frame. Daughters are re-oriented isotropically and
//   accepted with probability sin^2(theta*) (L) or (1+cos^2(theta*))/2 (T sum).
//   This is a lab-frame definition, suited to jet-level studies. It is NOT the
//   helicity frame of the W' (boson direction taken in the W' rest frame): the
//   two differ by the W' longitudinal boost, so a sample that is pure in this
//   convention is not pure in the W' frame for weakly boosted bosons.
//   Validation (W' 13 TeV, 10k events): f_L = 2 - 5<cos^2 theta*> = 1.00 in the
//   lab frame in all pT/|eta| bins; in the W' frame f_L ~ 0.7-0.9 for
//   pT(V) < 0.5 TeV, and agrees with the lab frame to <~1% for pT(V) > 0.5 TeV.
//
// Notes:
//   - FlatPt uses the same pT reweighting as WprimeWZFlatPtMass6, i.e. a
//     parametrisation in sqrt(sHat) derived for that setup (W' -> WZ at 13 TeV).
//   - Each mass is sampled uniformly and independently; events are vetoed only
//     if kinematically forbidden, so with a heavy W' the mass spectra are flat
//     over the full requested ranges.
//   - Do not combine with WZPolarization or WprimeWZFlatPtMass6.
//
// Settings:
//   WprimeWZFlatPtMassWZ:FlatPt   (int,    default 1)    1 = flat-pT reweighting
//   WprimeWZFlatPtMassWZ:FlatMass (int,    default 1)    1 = flat W and Z masses
//   WprimeWZFlatPtMassWZ:mMinW    (double, default 10.)  W mass range [GeV]
//   WprimeWZFlatPtMassWZ:mMaxW    (double, default 1000.)
//   WprimeWZFlatPtMassWZ:mMinZ    (double, default 10.)  Z mass range [GeV]
//   WprimeWZFlatPtMassWZ:mMaxZ    (double, default 1000.)
//   WprimeWZFlatPtMassWZ:PolMode  (int,    default -1 = no polarisation)
//
// Example (flat pT, flat mW and mZ in 10-600 GeV, longitudinal W and Z):
//   genSeq.Pythia8.UserHooks += ["WprimeWZFlatPtMassWZ"]
//   genSeq.Pythia8.Commands  += ["WprimeWZFlatPtMassWZ:mMaxW = 600.",
//                                "WprimeWZFlatPtMassWZ:mMaxZ = 600.",
//                                "WprimeWZFlatPtMassWZ:PolMode = 1"]

#include "Pythia8_i/UserHooksFactory.h"
#include "Pythia8/PhaseSpace.h"
#include "UserHooksUtils.h"
#include "UserSetting.h"

#include <cmath>

namespace Pythia8 {

  class WprimeWZFlatPtMassWZ : public UserHooks {

  public:

    WprimeWZFlatPtMassWZ() {}
    ~WprimeWZFlatPtMassWZ() {}

    // ---------------------------------------------------------------- flat pT
    virtual bool canModifySigma() override { return true; }

    virtual double multiplySigmaBy(const SigmaProcess* sigmaProcessPtr,
                                   const PhaseSpace* phaseSpacePtr,
                                   bool /* inEvent */) override {
      if (sigmaProcessPtr->nFinal() != 1) return 0.;

      // Remove the W' Breit-Wigner (identical to WprimeWZFlatPtMass6)
      int idRes      = sigmaProcessPtr->resonanceA();
      double mRes    = particleDataPtr->m0(idRes);
      double wRes    = particleDataPtr->mWidth(idRes);
      double m2Res   = mRes*mRes;
      double gamMRat = wRes/mRes;
      double sHat    = phaseSpacePtr->sHat();
      double weightBW = m2Res*m2Res + sHat*sHat*(1 + gamMRat*gamMRat) - 2.*sHat*m2Res;
      double rH = std::sqrt(sHat);

      return (m_flatPt(settingsPtr)) ? weightBW * pTWeight(rH)
                                     : weightBW * breitWignerDenom(rH/settingsPtr->parm("Beams:eCM"));
    }

    // ------------------------------------------------- flat masses + polarisation
    virtual bool canVetoProcessLevel() override { return true; }

    virtual bool doVetoProcessLevel(Event& process) override {

      const bool doMass  = (m_flatMass(settingsPtr) != 0);
      const int  polMode = m_polMode(settingsPtr);
      if (!doMass && polMode < 0) return false;

      // Locate W' and its W, Z daughters by index
      int iWp = -1;
      for (int i = 1; i < process.size(); ++i) {
        if (process[i].idAbs() == 34 && process[i].daughter1() > 0) { iWp = i; break; }
      }
      if (iWp < 0) return false;

      int iW = -1, iZ = -1;
      for (int iD : process[iWp].daughterList()) {
        if (process[iD].idAbs() == 24) iW = iD;
        else if (process[iD].id() == 23) iZ = iD;
      }
      if (iW < 0 || iZ < 0) return false;   // not W' -> W Z: leave untouched

      int iW1, iW2, iZ1, iZ2;
      if (!twoDaughters(process, iW, iW1, iW2)) return false;
      if (!twoDaughters(process, iZ, iZ1, iZ2)) return false;

      const Vec4 pWp    = process[iWp].p();
      const Vec4 pWold  = process[iW].p();
      const Vec4 pZold  = process[iZ].p();
      Vec4 pWnew = pWold, pZnew = pZold;
      double mW = pWold.mCalc(), mZ = pZold.mCalc();

      if (doMass) {
        mW = m_mMinW(settingsPtr) + (m_mMaxW(settingsPtr) - m_mMinW(settingsPtr)) * rndmPtr->flat();
        mZ = m_mMinZ(settingsPtr) + (m_mMaxZ(settingsPtr) - m_mMinZ(settingsPtr)) * rndmPtr->flat();

        const double M = pWp.mCalc();
        if (mW + mZ >= M) return true;  // kinematically impossible -> veto

        // Exact two-body decay in the W' rest frame, keeping the W direction
        Vec4 dirW = pWold;
        dirW.bstback(pWp);
        const double pAbs = dirW.pAbs();
        if (pAbs <= 0.) return true;
        const double pStar = std::sqrt(lambda(M*M, mW*mW, mZ*mZ)) / (2.*M);
        const double nx = dirW.px()/pAbs, ny = dirW.py()/pAbs, nz = dirW.pz()/pAbs;

        pWnew = Vec4( nx*pStar,  ny*pStar,  nz*pStar, std::sqrt(pStar*pStar + mW*mW));
        pZnew = Vec4(-nx*pStar, -ny*pStar, -nz*pStar, std::sqrt(pStar*pStar + mZ*mZ));
        pWnew.bst(pWp);
        pZnew.bst(pWp);
      }

      // Daughters: exact two-body decay in the new boson frame (+ polarisation)
      if (!redecay(process, pWold, pWnew, mW, iW1, iW2, polMode)) return true;
      if (!redecay(process, pZold, pZnew, mZ, iZ1, iZ2, polMode)) return true;

      process[iW].p(pWnew); process[iW].m(mW);
      process[iZ].p(pZnew); process[iZ].m(mZ);

      return false;
    }

  private:

    static double lambda(double a, double b, double c) {
      return std::max(0., a*a + b*b + c*c - 2.*a*b - 2.*a*c - 2.*b*c);
    }

    static bool twoDaughters(const Event& process, int iV, int& i1, int& i2) {
      std::vector<int> d = process[iV].daughterList();
      if (d.size() != 2) return false;
      i1 = d[0]; i2 = d[1];
      return true;
    }

    // Re-decay boson (old momentum pVold) as boson with momentum pVnew and mass mV
    // into the same two daughters, exactly. Keeps the daughter direction in the
    // boson rest frame, then optionally re-samples it for the requested polarisation.
    bool redecay(Event& process, const Vec4& pVold, const Vec4& pVnew, double mV,
                 int i1, int i2, int polMode) {
      Particle& d1 = process[i1];
      Particle& d2 = process[i2];
      const double m1 = d1.m(), m2 = d2.m();
      if (mV <= m1 + m2) return false;

      Vec4 q1 = d1.p();
      q1.bstback(pVold);
      const double qAbs = q1.pAbs();
      if (qAbs <= 0.) return false;
      double nx = q1.px()/qAbs, ny = q1.py()/qAbs, nz = q1.pz()/qAbs;

      const double k = std::sqrt(lambda(mV*mV, m1*m1, m2*m2)) / (2.*mV);
      Vec4 r1( nx*k,  ny*k,  nz*k, std::sqrt(k*k + m1*m1));
      Vec4 r2(-nx*k, -ny*k, -nz*k, std::sqrt(k*k + m2*m2));

      if (polMode >= 0) {
        // Same accept/reject as WZPolarization, w.r.t. the final lab flight direction
        while (true) {
          const double dtheta = std::acos(2.*rndmPtr->flat() - 1.);
          const double dphi   = 2.*M_PI*rndmPtr->flat();
          r1.rot(dtheta, dphi);
          r2.rot(dtheta, dphi);
          const double c  = std::cos(theta(pVnew, r1));
          const double u  = rndmPtr->flat();
          if      (polMode == 0) break;
          else if (polMode == 1) { if (u < 1. - c*c)             break; }
          else if (polMode == 2) { if (u < (1. + c*c)/2.)        break; }
          else if (polMode == 3) { if (u < (1. + c)*(1. + c)/4.) break; }
          else if (polMode == 4) { if (u < (1. - c)*(1. - c)/4.) break; }
          else break;
        }
      }

      r1.bst(pVnew);
      r2.bst(pVnew);
      d1.p(r1);
      d2.p(r2);
      return true;
    }

    // Identical to WprimeWZFlatPtMass6
    double breitWignerDenom(double mFrac) {
      if (mFrac < 0.025) return breitWignerDenom(0.025);
      if (mFrac > 0.6) return breitWignerDenom(0.6);
      if (mFrac < 0.0425) return 1e-12/(-1.293+1.098e+2*mFrac-2.800e+3*mFrac*mFrac+2.345e+4*mFrac*mFrac*mFrac);
      if (mFrac < 0.073) return 1.248e-12*(std::exp(1.158+18.34*mFrac));
      return 5.733e-10*std::pow(mFrac,-3.798-0.6555*std::log(mFrac))/std::pow(1.427-mFrac,30.017);
    }

    // Identical to WprimeWZFlatPtMass6
    double pTWeight(double rH) {
      double pe0 = 9.705/2000.;
      double pe1 = -1.27668e-03;
      double weightHighpT = 1./(std::exp(pe0+pe1*rH));
      double p0 = 0.00405295;
      double p1 = -1.15389e-06;
      double p2 = -8.83305e-10;
      double p3 = 1.02983e-12;
      double p4 = -3.64486e-16;
      double p5 = 6.05783e-20;
      double p6 = -4.74988e-24;
      double p7 = 1.40627e-28;
      double weightFinal = (p0+(p1*rH)+(p2*std::pow(rH,2))+(p3*std::pow(rH,3))+(p4*std::pow(rH,4))
                            +(p5*std::pow(rH,5))+(p6*std::pow(rH,6))+(p7*std::pow(rH,7)));
      if (rH < 400.) weightFinal *= 0.5;
      return weightHighpT * weightFinal;
    }

    Pythia8_UserHooks::UserSetting<int>    m_flatPt   = Pythia8_UserHooks::UserSetting<int>   ("WprimeWZFlatPtMassWZ:FlatPt",   1);
    Pythia8_UserHooks::UserSetting<int>    m_flatMass = Pythia8_UserHooks::UserSetting<int>   ("WprimeWZFlatPtMassWZ:FlatMass", 1);
    Pythia8_UserHooks::UserSetting<double> m_mMinW    = Pythia8_UserHooks::UserSetting<double>("WprimeWZFlatPtMassWZ:mMinW",   10.);
    Pythia8_UserHooks::UserSetting<double> m_mMaxW    = Pythia8_UserHooks::UserSetting<double>("WprimeWZFlatPtMassWZ:mMaxW", 1000.);
    Pythia8_UserHooks::UserSetting<double> m_mMinZ    = Pythia8_UserHooks::UserSetting<double>("WprimeWZFlatPtMassWZ:mMinZ",   10.);
    Pythia8_UserHooks::UserSetting<double> m_mMaxZ    = Pythia8_UserHooks::UserSetting<double>("WprimeWZFlatPtMassWZ:mMaxZ", 1000.);
    Pythia8_UserHooks::UserSetting<int>    m_polMode  = Pythia8_UserHooks::UserSetting<int>   ("WprimeWZFlatPtMassWZ:PolMode",  -1);
  };

  Pythia8_UserHooks::UserHooksFactory::Creator<Pythia8::WprimeWZFlatPtMassWZ>
    WprimeWZFlatPtMassWZCreator("WprimeWZFlatPtMassWZ");

} // end namespace Pythia8
