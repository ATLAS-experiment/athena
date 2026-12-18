/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonTrackFindingTools/MaterialProperties.h"
#include "MuonTrackFindingTools/Gx2fSystem.h"

namespace MuonExperimental {

Gx2fMaterialProperties::ELossAtSurface
Gx2fMaterialProperties::ELossAtSurface::invalidELoss(const GeometryContext&,
                                                     const CalibrationContext&,
                                                     const Vector3&,
                                                     const Vector3&,
                                                     const Surface&) {
  return ELossAtSurface{};
}

void Gx2fMaterialProperties::updateParameters(const Eigen::VectorXd& deltaParamsExtended) {
  const std::size_t stateIdx = gx2fSystemIndex();
  if (m_scatterer.isValid()) {
    m_scatPhi += deltaParamsExtended[stateIdx];
    m_scatTheta += deltaParamsExtended[stateIdx + 1ul];
  }
  if (m_eloss.isValid()) {
    const std::size_t eLossIdx = stateIdx + (nDim() - 1ul);
    m_lostEnergy += deltaParamsExtended[eLossIdx];
  }
}


void Gx2fMaterialProperties::updateTrackParameters(
    BoundTrackParameters& trackPars) {
  if (m_scatterer.isValid()) {
    trackPars.parameters()[eBoundDir0] += deltaPhi();
    trackPars.parameters()[eBoundDir1] += deltaTheta();
  }
  if (m_eloss.isValid()) {
    const ParticleHypothesis& hypot = trackPars.particleHypothesis();
    const double nextE =
        fastHypot(hypot.mass(), trackPars.absoluteMomentum()) - m_lostEnergy;
    const double qOverPBefore = trackPars.parameters()[eBoundQOverP];
    const double pAfter =
        (hypot.mass() < nextE) ? fastCathetus(nextE, hypot.mass()) : 0;

    if (pAfter <= s_epsilon) {
      // Fitted loss exceeds the available momentum: leave the parameters
      // untouched, and degrade to no contribution rather than a division by
      // zero.
      m_qOverPderiv = 0.;
      m_qOverPratio = 1.;
      return;
    }

    trackPars.parameters()[eBoundQOverP] =
        hypot.qOverP(pAfter, trackPars.charge());
     ///cache the derivative
    // of q/p with respect to energy loss for the Gx2f system and the qoverp
    // ratio before and after
    //  we are gonna need them for the bVecror and aMatrix for measurements
    //  after material surfaces the residuals of which depend on the updated q/p
    //  value after the energy loss
    // With omega = q/p and E = sqrt(p^2 + m^2):
    //   d(omega')/d(E_lost)  = q * E' / p'^3
    //   d(omega')/d(omega)   = (p / p')^3 * (E' / E)
    // which reduce to q/p'^2 and (omega'/omega)^2 for m -> 0.
    const double pBefore = std::abs(1. / qOverPBefore);
    const double eBefore = fastHypot(hypot.mass(), pBefore);
    m_qOverPderiv = trackPars.charge() * nextE / std::pow(pAfter, 3);
    m_qOverPratio = std::pow(pBefore,3) / std::pow(pAfter, 3) * (nextE / eBefore);
  }
}

void Gx2fMaterialProperties::contributionToGx2fSums(
    Gx2fSystem& extendedSystem, const double theta,
    const Logger& logger) const {
    const std::size_t stateIdx = gx2fSystemIndex();
    if (m_scatterer.isValid()) {
    const double invCovTheta = square(1. / m_scatterer.sigma());
    const double sinThetaLoc = std::sin(theta);
    const double invCovPhi = invCovTheta * square(sinThetaLoc);

    // Phi contribution
    extendedSystem.aMatrix()(stateIdx, stateIdx) += invCovPhi;
    extendedSystem.bVector()(stateIdx, 0) -= invCovPhi * deltaPhi();
    extendedSystem.chi2() += invCovPhi * square(deltaPhi());

    // Theta Contribution
    extendedSystem.aMatrix()(stateIdx + 1, stateIdx + 1) += invCovTheta;
    extendedSystem.bVector()(stateIdx + 1, 0) -= invCovTheta * deltaTheta();
    extendedSystem.chi2() += invCovTheta * square(deltaTheta());
    ACTS_VERBOSE("Scattering contributions in contributionToGx2fSums:\n"
                 << "     index: " << stateIdx << "-" << (stateIdx + 1) << " \n"
                 << "    invCov:        " << invCovPhi << "\n"
                 << "    sinThetaLoc:   " << sinThetaLoc << "\n"
                 << "    Phi:\n"
                 << "        scattering angle:     " << deltaPhi() << "\n"
                 << "        aMatrix contribution: " << invCovPhi << "\n"
                 << "        bVector contribution: " << invCovPhi * deltaPhi()
                 << "\n"
                 << "        chi2sum contribution: "
                 << invCovPhi * square(deltaPhi()) << "\n"
                 << "    Theta:\n"
                 << "        scattering angle:     " << deltaTheta() << "\n"
                 << "        aMatrix contribution: " << invCovTheta << "\n"
                 << "        bVector contribution: "
                 << invCovTheta * deltaTheta() << "\n"
                 << "        chi2sum contribution: "
                 << invCovTheta * square(deltaTheta()));
  }

  if (m_eloss.isValid()) {
    const std::size_t eLossIdx = stateIdx + (nDim() - 1ul);
    extendedSystem.aMatrix()(eLossIdx, eLossIdx) +=
        square(1. / m_eloss.lostSigma());
    extendedSystem.bVector()(eLossIdx, 0) -=
        square(1. / m_eloss.lostSigma()) *
        (m_lostEnergy - m_eloss.lostEnergy());
    extendedSystem.chi2() += square(
        (m_lostEnergy - m_eloss.lostEnergy()) / m_eloss.lostSigma());
    // The energy loss constraint to require only positive energy loss for the
    // free parameter: N * eps^2 * Theta(-eps), as in the write-up
    constexpr double Nepsilon = square(1. / 10._keV);
    if (m_lostEnergy < 0.) {
      ACTS_VERBOSE(
          "Add penalty term to the chi2 to push the energy loss above zero");
      extendedSystem.chi2() += Nepsilon * square(m_lostEnergy);
      extendedSystem.bVector()(eLossIdx, 0) -= Nepsilon * m_lostEnergy;
      extendedSystem.aMatrix()(eLossIdx, eLossIdx) += Nepsilon;
    }
    ACTS_VERBOSE("Energy loss contributions in contributionToGx2fSums:\n"
                 << "       index: " << eLossIdx << " \n"
                 << "       measured loss: " << m_eloss.lostEnergy() << "+-"
                 << (m_eloss.lostSigma()) << ", \n"
                 << "       currently estimated loss: " << m_lostEnergy << "\n"
                 << "  --> chi2 contribution: "
                 << square((m_lostEnergy - m_eloss.lostEnergy()) /
                                 m_eloss.lostSigma())
                 << "\n"
                 << "  --> aMatrix contribution: "
                 << square(1. / m_eloss.lostSigma()) << "\n"
                 << "  --> bVector contribution: "
                 << square(1. / m_eloss.lostSigma()) *
                        (m_lostEnergy - m_eloss.lostEnergy()));
  }
}
}