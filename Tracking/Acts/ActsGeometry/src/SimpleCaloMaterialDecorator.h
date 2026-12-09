/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ACTSGEOMETRY_SIMPLECALOMATERIALDECORATOR_H
#define ACTSGEOMETRY_SIMPLECALOMATERIALDECORATOR_H


#include "ActsGeometryInterfaces/IRefineTrackingGeoTool.h"
#include "AthenaBaseComps/AthAlgTool.h"

#include "GeoModelKernel/GeoIntrusivePtr.h"
#include "GeoModelKernel/GeoMaterial.h"

namespace ActsTrk{
    class SimpleCaloMaterialDecorator : public extends <AthAlgTool, IRefineTrackingGeoTool> {
        public:
            /** @brief use the base class constructor */
            using base_class::base_class;
            /** @brief  */
            virtual ~SimpleCaloMaterialDecorator() = default;
            /** @brief */
            virtual void visitVolume(Acts::TrackingVolume& volume) override final;
            virtual StatusCode initialize() override final;
        private:
            Gaudi::Property<std::vector<std::string>> m_caloEnvelopes
            {this, "CaloEnvelopes", {"Tile", "LArBarrel",
                                    "LArEndcapPos", "LArEndcapNeg"}};
            
            GeoIntrusivePtr<const GeoMaterial> m_blendedMat{};
            
    };
}

#endif