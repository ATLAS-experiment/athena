/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGTOOLS_MATERIALPROPERTIES_H
#define MUONTRACKFINDINGTOOLS_MATERIALPROPERTIES_H

#include "Acts/Definitions/Algebra.hpp"
#include "Acts/Definitions/Tolerance.hpp"

#include "Acts/Utilities/CalibrationContext.hpp"
#include "Acts/Geometry/GeometryContext.hpp"
#include "Acts/Utilities/Delegate.hpp"
#include "Acts/Utilities/Logger.hpp"
#include "Acts/Geometry/GeometryIdentifier.hpp"
#include "Acts/EventData/BoundTrackParameters.hpp"
#include "Acts/Material/Interactions.hpp"


#include "MuonTrackFindingTools/Gx2fSystem.h"

#include <vector>
#include <optional>

namespace Acts{
    class Surface;
}

namespace MuonExperimental {
using namespace Acts;
using namespace Acts::UnitLiterals;

/// A container to store material properties for each material surface
///
/// This struct holds the scattering angles, the inverse covariance of the
/// material, and a validity flag indicating whether the material is valid for
/// the scattering process.
struct Gx2fMaterialProperties {
  /// Auxiliary struct to include the measured energy loss at a surface. If the
  /// fitter reaches a surface
  /// with material a delegate is called to evaluate the measured energy loss at
  /// the surface. If the struct is valid the measured loss and its associated
  /// uncertainty are plugged into the chi2 system. Otherwise, the energy loss
  /// from the tracking geometry material is taken.
  struct ELossAtSurface {
    /// Is the measured energy loss valid
    /// @returns Flag indicating the energy loss validity
    constexpr bool isValid() const { return m_isValid; }
    /// Is the energy loss sampled from a Landau distribution
    /// @returns Flag indicating whether the energy loss is 
    ///          sampled from a Landau distribution or measured
    constexpr bool isLandau() const { return m_isLandau; }
    /// The amount of lost energy (Bethe bloch / measurement)
    /// @returns The lost energy at the surface
    constexpr double lostEnergy() const { return m_lostEnergy; }
    /// The uncertainty on the energy loss. For an energy loss estimated from
    /// the material, the ionisation and radiative contributions are added in
    /// quadrature
    /// @return  Uncertainty on the lost energy at the surface
    double lostSigma() const { return fastHypot(m_lossSigma, m_radSigma); }

    /// Default constructor to construct an invalid energy loss
    ELossAtSurface() = default;

    /// Constructor taking the measured energy loss and its uncertainty
    /// @param energy: The measured lost energy at the corresponding surface
    /// @param sigma: The uncertainty on the measured lost energy
    explicit ELossAtSurface(const double energy, const double sigma) noexcept
        : m_lostEnergy{std::max(energy, 0.)},
          m_lossSigma{std::max(sigma, 0.)},
          m_isValid{std::min(energy, sigma) > s_epsilon} {}


    /// Constructor estimating the energy loss from the crossed material. The
    /// lost energy is the mean loss, i.e. Bethe-Bloch ionisation plus the
    /// radiative losses (bremsstrahlung and, for muons above 8 GeV, direct pair
    /// production & photonuclear interactions). The uncertainty has two parts
    /// which are added in quadrature:
    ///   - ionisation: Gaussian-equivalent sigma of the Landau FWHM (4 xi)
    ///   - radiation: radSigmaScale x the mean radiative loss
    /// @param slab: The crossed surface material
    /// @param particle: The particle hypothesis
    /// @param qOverP: The current particle's curvature
    /// @param radSigmaScale: Scale factor translating the mean radiative loss
    ///                       into its uncertainty
    explicit ELossAtSurface(const MaterialSlab& slab,
                            const ParticleHypothesis& particle,
                            const double qOverP,
                            const double radSigmaScale = 1.):
      m_lostEnergy{static_cast<double>(
                   computeEnergyLossMean(slab, particle.absolutePdg(), particle.mass(),
                                         static_cast<float>(qOverP),
                                         particle.absoluteCharge()))},
      m_lossSigma{static_cast<double>(computeEnergyLossLandauSigma(
                  slab, particle.mass(), static_cast<float>(qOverP),
                  particle.absoluteCharge()))},
      m_radSigma{std::max(radSigmaScale, 0.) *
                 static_cast<double>(computeEnergyLossRadiative(
                     slab, particle.absolutePdg(), particle.mass(),
                     static_cast<float>(qOverP), particle.absoluteCharge()))},
      m_isValid{m_lostEnergy > s_epsilon && m_lossSigma > s_epsilon},
      m_isLandau{true} {}

    /// Absorb the energy loss from another object.
    ELossAtSurface& operator+=(const ELossAtSurface& other) noexcept {
      if (&other == this) {
          return *this;
      }
      if (!isValid()) {
          (*this) = other;
      } else if (other.isValid()) {
        if (m_isLandau && other.m_isLandau) {
          /// The lost energies are mean values, which simply add up. The
          /// most-probable-value shift of formula (7) of MUON-PUB-2008-002
          /// must not be applied to means. The widths of two convolved Landau
          /// distributions add linearly (formula (8)). The stored ionisation
          /// sigma is proportional to the Landau width xi, so it adds linearly
          /// as well. The radiative uncertainties are added in quadrature.
          m_lostEnergy = m_lostEnergy + other.m_lostEnergy;
          m_lossSigma = m_lossSigma + other.m_lossSigma;
          m_radSigma = fastHypot(m_radSigma, other.m_radSigma);
        } else {
          m_lostEnergy = m_lostEnergy + other.m_lostEnergy;
          m_lossSigma = fastHypot(lostSigma(), other.lostSigma());
          m_radSigma = 0.;
          m_isLandau = false;
        }
      }
      return *this;
    }

    /// Function that satisfies the @ref eLossAccumulator delegate pattern and the produces an invalid energy loss
    /// at any passed material surface
    /// @param geoContext:The geometry context to align the material surface
    /// @param calibContext: The calibration context to retrieve the detector conditions to apply the calibration on the
    ///                      contributing calorimeter cells
    /// @param pos: Current position along the trajectory (global frame)
    /// @param dir:  Trajectory direction at the current position (glboal frame)
    /// @param matSurface: The material surface at which the propagtions stops
    /// @return An invalid EnergyLoss such that the loss will be estimated from the Bethe-Bloch formula
    static ELossAtSurface invalidELoss(const GeometryContext& geoContext,
                                       const CalibrationContext& calibContext,
                                       const Vector3& pos, const Vector3& dir,
                                       const Surface& matSurface);

   private:
    /// The amount of lost energy at a given surface
    double m_lostEnergy{0.};
    /// The uncertainty on the lost energy (ionisation / measurement)
    double m_lossSigma{0.};
    /// The uncertainty on the lost energy from the radiative processes
    double m_radSigma{0.};
    /// Flag toggling whether the parameters are valid
    bool m_isValid{m_lossSigma > s_epsilon && m_lostEnergy > s_epsilon};
    /// Flag toggling whether the energy loss
    /// is sampled from a Landau distribution
    bool m_isLandau{false};
  };

  /// Auxiliary struct to describe the material scattering at a surface
  struct ScatteringAtSurface {
    /// Is the scattering uncertainty valid
    constexpr bool isValid() const { return m_isValid; }
    /// Uncertainty on the scattering angle
    constexpr double sigma() const { return m_sigma; }
    /// Default constructor to construct an invalid scatterer
    ScatteringAtSurface() = default;
    /// Constructor taking the inputs to estimate the scattering 
    /// uncertainty using the Highland formula. The class can later
    /// be added with another one to reduce the number of scatterers
    /// @param slab: The crossed surface material
    /// @param particle: The hypothesiss of the particle to be 
    ///                   used for the mass evaluation
    /// @param qOverP: The current particle's curvatture
    explicit ScatteringAtSurface(const MaterialSlab& slab, 
                                 const ParticleHypothesis& particle,
                                 const double qOverP)
      : m_slab{slab}, m_particle{particle}, m_qOverP{qOverP} { evaluate(); }

    ScatteringAtSurface& operator+=(const ScatteringAtSurface& other) {
        if (&other == this || !other.isValid()) {
          return *this;
        }
        if (!isValid()) { 
          *this = other; 
          return *this; 
        }
        m_slab = MaterialSlab::combineLayers(m_slab, other.m_slab);
        evaluate();
        return *this;
    }
 private:
    /// Calculate the expected scattering uncertainty
    void evaluate() {
      m_sigma = m_slab.isVacuum() ? 0. :
        computeMultipleScatteringTheta0(m_slab, m_particle.absolutePdg(), m_particle.mass(),
                                        static_cast<float>(m_qOverP), m_particle.absoluteCharge());
      m_isValid = m_sigma > s_epsilon;
    }
    /// The crossed material 
    MaterialSlab m_slab{MaterialSlab::Nothing()};
    /// The particle hypothesis in use 
    ParticleHypothesis m_particle{ParticleHypothesis::pion()};
    /// The current particle's curvature
    double m_qOverP{0.};
    /// The inverse uncertainty on the scattering angles calculated
    /// using e.g. the Highland formula
    double m_sigma{0.};
    /// Flag toggling whether the scatterer is valid
    bool m_isValid{false};
  };

  /// Empty default constructor
  Gx2fMaterialProperties() = default;
  /// Constructor with an assigned Geometry Identifier
  explicit Gx2fMaterialProperties(const GeometryIdentifier& geoId): m_geoId{geoId}{}
  /// Accessor for the material validity flag
  /// @return True if material is valid for scattering calculations, false for vacuum or zero thickness
  constexpr bool isValid() const {
    return (m_scatterer.isValid() || m_eloss.isValid()) && m_materialSurfNo.has_value();
  }

  bool operator<(const Gx2fMaterialProperties& other) const {
     if (isValid() != other.isValid()) {
        return isValid();
     }
     if (materialSurfaceNumber().value_or(0) != other.materialSurfaceNumber().value_or(0)) {
         return materialSurfaceNumber().value_or(0) < other.materialSurfaceNumber().value_or(0);
     }
     return geometryId() < other.geometryId();
  }
  /// Number of dimensions from the material scatterer
  /// @return Number of dimensions from the material scatterer to the parameter vector
  constexpr std::size_t nDim() const {
    return (m_scatterer.isValid() ? 2ul : 0ul) +
           (m_eloss.isValid() ? 1ul : 0ul);
  }
  /// Reference to the scattering uncertainty
  /// @return Scattering information
  const ScatteringAtSurface& scatterer() const { return m_scatterer; }
  /// Reference to the measured energy loss and its uncertainty
  /// @return Energy loss information
  const ELossAtSurface& energyLoss() const { return m_eloss; }

  /// Replace the exisiting scatterer with a new one 
  /// @param newScattering The new uncertainty on the scattering angle
  void updateScatterer(ScatteringAtSurface&& newScattering) {
      m_scatterer = std::move(newScattering);
  }
  /// Replace the energy loss measurement. If the first time a valid
  /// measurement is passed. The lost energy is updated
  /// @param newELoss: The energy loss to be put
  void updateELossMeasurement(ELossAtSurface && newELoss) {
      setLostEnergy(m_eloss.isValid()
                   ? m_lostEnergy + newELoss.lostEnergy() - m_eloss.lostEnergy()
                   : newELoss.lostEnergy());
      m_eloss = std::move(newELoss);
  }
  ///
  void setLostEnergy(const double eLoss) { m_lostEnergy = eLoss; }
  
  /// Return the geometryIdentifier of the surface to which the Properties
  /// are assigned to
  /// @return 
  constexpr GeometryIdentifier geometryId() const { return m_geoId; }
  
  /// @brief Return th
  constexpr const std::optional<std::size_t>& materialSurfaceNumber() const {return m_materialSurfNo; }
  /// @brief Return the Gx2fSystem index
  constexpr std::size_t gx2fSystemIndex() const { return m_gx2fSystemIdx; }

  ///   
  void setMaterialSurfaceNumber(const std::size_t number) { 
      m_materialSurfNo = number; 
  }
  void resetMaterialSurfaceNumber() { m_materialSurfNo.reset(); }
  ///
  void setGx2fSystemIndex(const std::size_t systemIdx) {
    assert(m_materialSurfNo.has_value() && systemIdx >= eBoundSize && 
          (systemIdx - eBoundSize) <= 3ul * m_materialSurfNo.value());
    m_gx2fSystemIdx = systemIdx; 
  }
  
  /// The scattering correction to theta 
  /// @return  Theta scattering angle
  constexpr double deltaTheta() const { return m_scatTheta; }

  constexpr double deltaPhi() const { return m_scatPhi; }

  constexpr double lostEnergy() const { return m_lostEnergy; }

  constexpr double qOverPderiv() const { return m_qOverPderiv; }

  constexpr double qOverPratio() const { return m_qOverPratio; }

  /// Update the track parameters with the scattering angles and
  //  subtract the energy loss from the q/p parameters
  /// @param trackPars The bound track parameters fetched from the stepper which
  /// will be fed back to the stepper to adjust the trajectory position
  void updateTrackParameters(BoundTrackParameters& trackPars);

  void contributionToGx2fSums(Gx2fSystem& extendedSystem, const double theta,
                              const Logger& logger) const;

  void updateParameters(const Eigen::VectorXd& deltaParamsExtended);

 private:
  /// The geometry identifier to which the Properties are associated to
  GeometryIdentifier m_geoId{};
  /// Count to which surface number the material map is associated
  std::optional<std::size_t> m_materialSurfNo{};
  /// Index in the Gx2f system
  std::size_t m_gx2fSystemIdx{};
  /// Description of the scattering angles
  ScatteringAtSurface m_scatterer{};
  /// Description of the energy loss
  ELossAtSurface m_eloss{};

  ///
  /// Fitted parameters
  ///

  /// Fitted energy loss at the surface
  double m_lostEnergy{0.};
  /// Fitted delta theta scattering
  double m_scatTheta{0.};
  /// Fitted delta phi scattering
  double m_scatPhi{0.};
  /// qOverP derivative with respect to eloss
  double m_qOverPderiv{0.};
  // qoverP ratio after and before the energy loss
  double m_qOverPratio{1.};
};


using Gx2fMaterialMap_t = std::vector<Gx2fMaterialProperties>;

}
#endif
