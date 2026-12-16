/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @file EMECConstruction.h
 *
 * @brief Declaration of EMECConstruction class
 *
 * $Id: EMECConstruction.h,v 1.9 2009-02-10 16:50:53 tsulaia Exp $
 */

#ifndef LARGEOENDCAP_EMECCONSTRUCTION_H
#define LARGEOENDCAP_EMECCONSTRUCTION_H

#include "AthenaBaseComps/AthMessaging.h"
#include <vector>
#include <string>
class GeoFullPhysVol;
class GeoMaterial;

namespace LArGeo {

  /** @class LArGeo::EMECConstruction
      @brief GeoModel description of the LAr EMEC envelope and the active part (custom shapes)
   */
  class EMECConstruction
    : public AthMessaging
  {
  public:

    EMECConstruction(bool is_tb = false, bool has_inner = true, bool has_outer = true);
    virtual ~EMECConstruction();

    // Get the envelope containing this detector.
    virtual GeoIntrusivePtr<GeoFullPhysVol> GetEnvelope(bool bPos = true);

    // Set fullGeo flag
    void setFullGeo(bool flag);

    void setInnerVariant(const std::string &v){ m_innerWheelVariant = v; }
    void setOuterVariant(const std::string &v){ m_outerWheelVariant = v; }

  private:
    bool        m_fullGeo{true};  // true->FULL, false->RECO

    bool	    m_isTB{false};
    bool	    m_hasInnerWheel{true};
    bool	    m_hasOuterWheel{true};

    std::string m_innerWheelVariant;
    std::string m_outerWheelVariant;

    static void place_custom_solids(
        GeoIntrusivePtr<GeoFullPhysVol>fullPV,
        const std::vector<std::string> &absorbers,
        const std::vector<std::string> &electrodes,
        int multilayered_absorbers,
        const GeoMaterial *Absorber, const GeoMaterial *Electrode,
        const GeoMaterial *Glue, const GeoMaterial *Lead
    );

  };

} // namespace LArGeo

#endif // __EMECConstruction_H__
