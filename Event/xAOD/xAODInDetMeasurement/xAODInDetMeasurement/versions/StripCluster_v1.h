/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODINDETMEASUREMENT_VERSION_STRIPCLUSTER_V1_H
#define XAODINDETMEASUREMENT_VERSION_STRIPCLUSTER_V1_H

#include "GeoPrimitives/GeoPrimitives.h"
#include "Identifier/Identifier.h"
#include "xAODMeasurementBase/versions/UncalibratedMeasurement_v1.h"
#include "AthContainers/JaggedVecAccessor.h"
#include <span>

namespace xAOD {

/// @class StripCluster_v1
/// Class describing strip clusters

class StripCluster_v1 : public UncalibratedMeasurement_v1 {

   public:
    /// Default constructor
    StripCluster_v1() = default;
    /// Virtual destructor
    virtual ~StripCluster_v1() = default;

    /// @name Functions to get strip cluster properties
    /// @{

    /// Returns the type of the strip cluster as a simple enumeration
    xAOD::UncalibMeasType type() const override final {
        return xAOD::UncalibMeasType::StripClusterType;
    }
    unsigned int numDimensions() const override final { return 1; }

    /// Returns the global position of the strip cluster
    ConstVectorMap<3> globalPosition() const;
    VectorMap<3> globalPosition();

    /// Returns the list of identifiers of the channels building the cluster
    SG::ConstAccessor<SG::JaggedVecElt<Identifier::value_type> >::element_type
    rdoList() const;

    /// Returns the number of strips of the cluster
    int channelsInPhi() const;
    /// Returns the length of the cluster across the strips, in the unit of the
    /// local measurement coordinate (mm, or rad on annulus modules)
    float widthInPhi() const;

    /// @}

    /// @name Functions to set pixel cluster properties
    /// @{
  
       /// Sets the list of identifiers of the channels building the cluster
    void setRDOlist(const std::vector<Identifier>& rdolist);

    /// Setter with std::move if the value_type is already available
    void setRDOlist(std::vector<Identifier::value_type>&& rdolist);

    /// Setter with std::move if the value_type is already available
    void setRDOlist(std::span<Identifier::value_type> rdolist);

   /// Sets the number of strips of the cluster
    void setChannelsInPhi(int channelsInPhi);
    /// Sets the length of the cluster across the strips
    void setWidthInPhi(float widthInPhi);

    /// @}
    static const SG::Accessor<SG::JaggedVecElt<Identifier::value_type> > rdoListAcc() { return s_rdoListAcc; }
protected:
    static const SG::Accessor<SG::JaggedVecElt<Identifier::value_type> > s_rdoListAcc;
};


inline
SG::ConstAccessor<SG::JaggedVecElt<Identifier::value_type> >::element_type
StripCluster_v1::rdoList() const {
   return s_rdoListAcc(*this);
}

}  // namespace xAOD
#include "AthContainers/DataVector.h"
DATAVECTOR_BASE(xAOD::StripCluster_v1, xAOD::UncalibratedMeasurement_v1);

#endif
