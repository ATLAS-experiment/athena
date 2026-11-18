/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#include "PixelReadoutGeometry/PixelDetectorElementStatus.h"

#include <array>
#include <cstdint>

namespace InDet {
   std::function<unsigned int(const InDetDD::DetectorDesign &, const InDetDD::SiCellId &)> PixelDetectorElementStatus::getMakeKeyFunction() {
         return [](const InDetDD::DetectorDesign &design, const InDetDD::SiCellId &diodeCoordinates) -> unsigned int {
            const InDetDD::PixelModuleDesign& pixelModuleDesign = dynamic_cast<const InDetDD::PixelModuleDesign&>(design);
                std::array<std::int16_t,3> circuitCoordinates
                   =pixelModuleDesign.diodeToCircuitCoordinates(std::array<InDetDD::PixelDiodeTree::IndexType,2>{diodeCoordinates.phiIndex(),
                                                                                                                 diodeCoordinates.etaIndex()});
                constexpr unsigned int kChip = 0;
                constexpr unsigned int kRow = 1;
                constexpr unsigned int kColumns = 2;
                assert(diodeCoordinates.phiIndex() < pixelModuleDesign.rows());
                assert(diodeCoordinates.etaIndex() < pixelModuleDesign.columns());
                assert(circuitCoordinates[kChip] < pixelModuleDesign.numberOfCircuits());
                assert(circuitCoordinates[kRow]>=0     && circuitCoordinates[kRow]     < (1<<12));
                assert(circuitCoordinates[kColumns]>=0 && circuitCoordinates[kColumns] < (1<<12));
                assert(circuitCoordinates[kChip]>=0    && circuitCoordinates[kChip]    < (1<<4));
                return (static_cast<unsigned int>(circuitCoordinates[kChip])<<24)
                      |(static_cast<unsigned int>(circuitCoordinates[kColumns]<<12))
                      |(static_cast<unsigned int>(circuitCoordinates[kRow]));
         };
   }

   std::vector<InDet::SiDetectorElementStatus::ModuleBadCellContainer_t >  &PixelDetectorElementStatus::createBadCells() {
      setMakeBadCellKey(getMakeKeyFunction());
      return resizeBadCellContainer<PixelDetectorElementStatus::BadCellKey_t>();
   }
}
