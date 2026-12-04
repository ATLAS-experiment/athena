/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MDTCALIBINTEFACES_MDTCALIBINPUT_H
#define MDTCALIBINTEFACES_MDTCALIBINPUT_H

#include "GeoPrimitives/GeoPrimitives.h"

#include "CxxUtils/CachedValue.h"
#include "Identifier/Identifier.h"
#include "Identifier/IdentifierHash.h"
#include <concepts>
#include <variant>
///
namespace MuonGM{
  class MuonDetectorManager;
  class MdtReadoutElement;
}
namespace MuonGMR4{
  class MuonDetectorManager;
  class MdtReadoutElement;
}

namespace Trk {
  class StraightLineSurface;
}

namespace ActsTrk {
  class GeometryContext;
}

namespace MuonCalib::detail {
    /** @brief Generic concept of a class which carries mdt hit information */
    template <typename Mdt_t> concept MdtHit = requires(const Mdt_t& hit) {
        /** @brief Return the accumulated charge */
        { hit.adc() } -> std::integral;
        /** @brief Return the tdc count */
        { hit.tdc() } -> std::integral;
        /** @brief Return the hit Identifier (by value or by const reference) */
        { hit.identify() } -> std::convertible_to<const Identifier&>;
    };
    /** @brief Generic concept of a hit class that provides a pointer to the associated  
     *         readout element. The readout element will be used to position the hit 
     *         automatically */
    template <typename Mdt_t> concept MdtHitLegacy = MdtHit<Mdt_t> && requires(const Mdt_t& hit) {
        /** @brief Pointer to the readout element */
        { hit.detectorElement() } -> std::same_as<const MuonGM::MdtReadoutElement*>;
        /** @brief Return the hit's global position */
        { hit.globalPosition() } -> std::convertible_to<const Amg::Vector3D&>;
    };
    /** @brief Generic concept of a MdtCalibHit which provides a pointer to the
     *         associated Phase II readout geometry and also an interface method
     *         to position the hit in the local surface frame */
    template <typename Mdt_t> concept MdtHitPhaseII = MdtHit<Mdt_t> && requires(const Mdt_t& hit) {
        /** @brief Return the pointer to the readout element */
        { hit.readoutElement() } -> std::same_as<const MuonGMR4::MdtReadoutElement*>;
        /** @brief Return the local position  */
        { hit.localMeasurementPos() } -> std::convertible_to<const Amg::Vector3D&>;
    };
}

class MdtCalibInput {
    public:
      /** @brief Minimal constructor in the PhaseII geomerty setup. It takes all necessary ingredients to run
       *         later the calibration loop.
       *  @param id: Identifier of the hit to calibrate
       *  @param adc: Recorded adc counts from the tube
       *  @param tdc: Recorded tdc counts from the tube
       *  @param detMgr: Pointer to the associated readout element
       *  @param gctx: Geometry context to globally align the tube within ATLAS */
      MdtCalibInput(const Identifier& id,
                    const std::int16_t adc,
                    const std::int16_t tdc,
                    const MuonGMR4::MdtReadoutElement* reEle,
                    const ActsTrk::GeometryContext& gctx);
    
      /** @brief Minimal constructor in the legacy geomerty setup. It takes all necessary 
       *         ingredients to run later the calibration loop.
       *  @param id: Identifier of the hit to calibrate
       *  @param adc: Recorded adc counts from the tube
       *  @param tdc: Recorded tdc counts from the tube
       *  @param reEle: Pointer to the associated readout element  */
      MdtCalibInput(const Identifier& id,
                    const std::int16_t adc,
                    const std::int16_t tdc,
                    const MuonGM::MdtReadoutElement* reEle);

      /** @brief Construct the calib input from a generic hit
       *         which does not carry any information about the 
       *         actual position
       *  @param hit: The reference to the hit of interest
       *  @param detMgr: The muon detector manager refernce to connect the hit
       *                 with the geometry */
      template <MuonCalib::detail::MdtHit Hit_t>
          MdtCalibInput(const Hit_t& hit,
                        const MuonGM::MuonDetectorManager& detMgr):
             MdtCalibInput{hit.identify(),static_cast<std::int16_t>(hit.adc()), 
                           static_cast<std::int16_t>(hit.tdc()), 
                           getElement(hit.identify(), detMgr)} {}       
      /** @brief Construct the calib input from a generic hit
       *         which does not carry any information about the 
       *         actual position. 
       *  @param hit: The reference to the hit of interest
       *  @param detMgr: The muon detector manager refernce to connect the hit
       *                 with the phase-II geometry
       *  @param GeometryContext: The geometry context to align the hit in global space */
      template <MuonCalib::detail::MdtHit Hit_t>
          MdtCalibInput(const Hit_t& hit,
                        const MuonGMR4::MuonDetectorManager& detMgr,
                        const ActsTrk::GeometryContext& gctx):
             MdtCalibInput{hit.identify(), hit.adc(), hit.tdc(), 
                           getElement(hit.identify(), detMgr), gctx} {}       
      /** @brief Construct the MdtCalibInput from a generic Trk::MdtPrepData hit
       *  @param hit: Reference to the hit form which the data shall be constructed */
      template <MuonCalib::detail::MdtHitLegacy Hit_t>
      explicit MdtCalibInput(const Hit_t& hit):
          MdtCalibInput{hit.identify(), 
                        static_cast<std::int16_t>(hit.adc()), 
                        static_cast<std::int16_t>(hit.tdc()),
                        hit.detectorElement()} {
          m_approach = hit.globalPosition();
      }
      /** @brief Construct the MdtCalibInput from a phase-II like UncalibratedMEasurement
       *  @param hit: Reference to the hit form which the data shall be constructed
       *  @param gctx: The Geometry context to align the hit in global space */
      template <MuonCalib::detail::MdtHitPhaseII Hit_t>
      explicit MdtCalibInput(const Hit_t& hit,
                             const ActsTrk::GeometryContext& gctx):
        MdtCalibInput{hit.identify(), 
                      static_cast<std::int16_t>(hit.adc()),
                      static_cast<std::int16_t>(hit.tdc()),
                      hit.readoutElement(), gctx} {
            m_approach =localToGlobal() * hit.localMeasurementPos();
        }

      /** @brief Default the move constructor */
      MdtCalibInput(MdtCalibInput&& other) = default;
      /** @brief Default the move assignment operator */
      MdtCalibInput& operator=(MdtCalibInput&& other) = default;

      ~MdtCalibInput();
      /// Returns the Identifier of the hit
      const Identifier& identify() const;
      /// Returns the tdc counts of the hit
      std::int16_t tdc() const;
      /// Returns the amount of accumulated charge
      std::int16_t adc() const;
      /// Returns the legacy readout element
      const MuonGM::MdtReadoutElement* legacyDescriptor() const;
      /// Returns the R4 readout element
      const MuonGMR4::MdtReadoutElement* decriptor() const;
    
      /// Returns the point of closest approach to the wire
      const Amg::Vector3D& closestApproach() const;
      /// Sets the closest approach
      void setClosestApproach(const Amg::Vector3D& approach);

      /// Returns the track direction (Can be zero)
      const Amg::Vector3D& trackDirection() const;
      /** @brief Sets the direction of the externally determined track
       *  @param trackDir: Direction vector of the track (global frame)
       *  @param hasPhi: Flag whether the track direction contains phi information*/
      void setTrackDirection(const Amg::Vector3D& trackDir,
                             bool hasPhi);
      /** @brief Returns whether the track has a phi constaint or not */
      bool trackDirHasPhi() const;

      /// Returns the time of flight
      double timeOfFlight() const;
      /// Sets the time of flight (Usually globPos.mag() * inverseSpeed of light)
      void setTimeOfFlight(const double toF);

      /// Returns the trigger offset time
      double triggerTime() const;
      /// Sets the trigger offset time
      void setTriggerTime(const double trigTime);
      /// Returns the distance to track (signed)
      double distanceToTrack() const;
      enum class BFieldComp{
        alongWire = 0,
        alongTrack = 1,
      };
      /// Splits the B-field into the components that point along the transverse
      /// track direction & along the tube wire
      Amg::Vector2D projectMagneticField(const Amg::Vector3D& fieldInGlob) const;
      /// Calculates the distance that the signal has to travel along the wire
      double signalPropagationDistance() const;
      /// Returns the assocaited ideal surface  (Throw exception if no legacy RE is available)
      const Trk::StraightLineSurface& legacySurface() const;
      /// Returns the tube length
      double tubeLength() const;
      /// Returns the sign of the readout position in local coordinates
      double readOutSide() const;
      /// Returns the inner tube radius
      double innerTubeR() const;

      friend std::ostream& operator<<(std::ostream& ostr, const MdtCalibInput& input) {
          input.print(ostr);
          return ostr;
      }
  private:
    /** @brief Helper function to fetch the readout element */
    static const MuonGM::MdtReadoutElement* getElement(const Identifier& id,
                                                       const MuonGM::MuonDetectorManager& detMgr);
    /** @brief Helper function to fetch the readout element */
    static const MuonGMR4::MdtReadoutElement* getElement(const Identifier& id,
                                                         const MuonGMR4::MuonDetectorManager& detMgr);
    /** @brief Print the object on screen
     *  @param ostr: Outstream into which the object is piped  */
    void print(std::ostream& ostr) const;
    /** @brief Local to global transformation of the tube. Returned by value,
     *         because the R4 geometry gives an Amg::Isometry3D and the legacy
     *         geometry an Amg::Transform3D. */
    Amg::Transform3D localToGlobal() const;
    /** @brief Tube identifier */
    Identifier m_id{};
    /** @brief Adc counts of the hit */
    std::int16_t m_adc{0};
    /** @brief Tdc counts of the hit */
    std::int16_t m_tdc{0};

    /** @brief Geometry context, needed to fetch the alignment */
    const ActsTrk::GeometryContext* m_gctx{nullptr};
    /** @brief Variant type to store the legacy & Phase-II style readout geometry in a single variable */
    using ReadoutEle_t = std::variant<const MuonGM::MdtReadoutElement*, const MuonGMR4::MdtReadoutElement*>;
    /** @brief Pointer to the associated readout element */
    ReadoutEle_t m_RE{};
    /** @brief Measurement hash of the Identifier (needed for Phase II) */
    IdentifierHash m_hash{};
    /** @brief Point of closest approach of the track */  
    CxxUtils::CachedValue<Amg::Vector3D> m_approach{};
    /** @brief Global track direction */
    Amg::Vector3D m_trackDir{Amg::Vector3D::Zero()};
    /** @brief Does the track direction contain a phi constraint */
    bool m_trackHasPhi{false};
    /// Time of flight 
    CxxUtils::CachedValue<double> m_ToF{};
    /// Trigger time
    double m_trigTime{0.};
    /// Distance to track (signed)
    double m_distToTrack{0.};

};




#endif
