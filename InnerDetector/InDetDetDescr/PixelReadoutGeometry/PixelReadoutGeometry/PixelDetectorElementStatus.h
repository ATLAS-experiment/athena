/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/* Dear emacs, this is -*-c++-*- */
#ifndef PIXELDETECTORELEMENTSTATUS_H
#define PIXELDETECTORELEMENTSTATUS_H
#include "InDetReadoutGeometry/SiDetectorElementStatus.h"
#include "PixelReadoutGeometry/PixelModuleDesign.h"

namespace InDet {
   /** Event data to hold the status information for Pixel modules.
    */
   class PixelDetectorElementStatus : public InDet::SiDetectorElementStatus
   {
   public:
      using BadCellKey_t = unsigned int;

      PixelDetectorElementStatus(const PixelDetectorElementStatus &si_detector_element_status) = default;
      PixelDetectorElementStatus(const InDetDD::SiDetectorElementCollection &detector_elements)
         : InDet::SiDetectorElementStatus(detector_elements)
      {}

      virtual std::vector<ModuleBadCellContainer_t >  &createBadCells() override;

      BadCellKey_t makeBadCellKey(const InDetDD::DetectorDesign &design, const InDetDD::SiCellId &id) {
         return InDet::SiDetectorElementStatus::makeBadCellKey<BadCellKey_t>(design,id);
      }

    protected:
      static std::function<unsigned int(const InDetDD::DetectorDesign &, const InDetDD::SiCellId &)>
      getMakeKeyFunction();

      virtual unsigned int numberOfChips(const InDetDD::SiDetectorDesign& design) const override {
         // @TODO eliminate the dynamic cast when not in debug build
         const InDetDD::PixelModuleDesign &pixel_design=dynamic_cast<const InDetDD::PixelModuleDesign &>(design);
         // number of circuits reported for FEI3 is only the number of circuits per half-module
         return pixel_design.numberOfCircuits() * (pixel_design.getReadoutTechnology() ==  InDetDD::PixelReadoutTechnology::FEI3 ? 2 : 1);
      }

   };

}
#endif
