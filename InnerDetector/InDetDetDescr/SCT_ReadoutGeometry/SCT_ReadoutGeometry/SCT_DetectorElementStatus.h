/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/* Dear emacs, this is -*-c++-*- */
#ifndef SCT_DETECTORELEMENTSTATUS_H
#define SCT_DETECTORELEMENTSTATUS_H
#include "InDetReadoutGeometry/SiDetectorElementStatus.h"
#include "ReadoutGeometryBase/SiCellId.h"

namespace InDetDD {
   class DetectorDesign;
}

namespace InDet {
   /** Event data to hold the status information for SCT modules.
    */
   class SCT_DetectorElementStatus : public InDet::SiDetectorElementStatus
   {
      static constexpr unsigned int NUM_CHIPS_PER_WAFER = 6;
   public:
      using BadCellKey_t = unsigned short;

      SCT_DetectorElementStatus(const SCT_DetectorElementStatus &detector_elements) = default;
      SCT_DetectorElementStatus(const InDetDD::SiDetectorElementCollection &detector_elements)
         : InDet::SiDetectorElementStatus(detector_elements)
      {}

      virtual std::vector<ModuleBadCellContainer_t >  &createBadCells() override {
         setMakeBadCellKey(getMakeKeyFunction());
         return resizeBadCellContainer<BadCellKey_t>();
      }
      BadCellKey_t makeBadCellKey(const InDetDD::DetectorDesign &design, const InDetDD::SiCellId &id) {
         return InDet::SiDetectorElementStatus::makeBadCellKey<BadCellKey_t>(design,id);
      }

   protected:
      static std::function<unsigned int(const InDetDD::DetectorDesign &, const InDetDD::SiCellId &)> getMakeKeyFunction() {
         return []([[maybe_unused]] const InDetDD::DetectorDesign &design, const InDetDD::SiCellId &diode_coordinates) -> unsigned int {
            assert( diode_coordinates.strip()>= 0 && diode_coordinates.strip() < (1<<15)); // bit 15 is the range indicator
            return static_cast<unsigned int>(diode_coordinates.strip());
         };
      }
    protected:
      virtual unsigned int numberOfChips([[maybe_unused]] const InDetDD::SiDetectorDesign& design) const override {
         // @TODO adjust for ITk
         return NUM_CHIPS_PER_WAFER;
      }

   };

}
#endif
