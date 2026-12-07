/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGGER_VERSIONS_GLOBALCTPAUXINFO_V1_H
#define XAODTRIGGER_VERSIONS_GLOBALCTPAUXINFO_V1_H

// System include(s):
#include <cstdint>
#include <vector>

// EDM include(s):
#include "xAODCore/AuxInfoBase.h"

// Local include(s):
#include "xAODTrigger/versions/GlobalCTP_v1.h"

namespace xAOD {

   /**
   * @class GlobalCTPAuxInfo_v1
   * @brief Auxiliary store for GlobalCTP_v1.
   *
   * Stores data from the 8 optical link inputs from global to the CTP
   */

   class GlobalCTPAuxInfo_v1 : public AuxInfoBase {

   public:
      /// Default constructor
      GlobalCTPAuxInfo_v1();

   private:

      std::vector<uint64_t> optLinkData;

   }; // class GlobalCTPAuxInfo_v1

} // namespace xAOD

// Declare the inheritance of the type:
#include "xAODCore/BaseInfo.h"
SG_BASE( xAOD::GlobalCTPAuxInfo_v1, xAOD::AuxInfoBase );

#endif // XAODTRIGGER_VERSIONS_GLOBALCTPAUXINFO_V1_H
