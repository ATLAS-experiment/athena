/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef TRIGT1CTP_RESULTBUILDERPHASE2_H
#define TRIGT1CTP_RESULTBUILDERPHASE2_H

// local includes
#include "ThresholdMap.h"
#include "ItemMap.h"

#include <stdint.h>

#include "L1CTCommon/CTP_Dataformat.h"

#include "AthenaBaseComps/AthAlgTool.h"

// L1 configuration data
#include "TrigConfData/L1Menu.h"
#include "TrigConfData/L1PrescalesSet.h"


#include "CLHEP/Random/RandomEngine.h"

namespace LVL1CTP {

   /**
    *
    *   @short Builds the CTP trigger words (TIP/TBP/TAP/TAV) from the menu
    *
    *   This class constructs and uses vectors of the following words to form the CTP output:
    *   - tbp: Trigger before prescale words
    *   - tap: Trigger after prescale words
    *   - tav: Trigger after veto words
    *   - tip: Trigger input pattern words
    *
    */

   class ResultBuilderPhase2 : public AthAlgTool {

   public:

      ResultBuilderPhase2( const std::string& type, const std::string& name, const IInterface* parent );

      StatusCode setConfiguration( const TrigConf::L1Menu& l1menu );

      //! @param thrMultiMap  multiplicity of every threshold the items use; a missing one makes the logic evaluator throw
      //! @param prescales    if nullptr, or an item is missing from it, the item is unprescaled
      StatusCode buildItemDecision( const std::map<std::string, unsigned int> & thrMultiMap,
                                    std::map<std::string, unsigned int> & itemDecisionMap,
                                    CLHEP::HepRandomEngine* rndmEngine,
                                    const TrigConf::L1PrescalesSet * prescales ) const;


      StatusCode constructResultVectors( const std::map<std::string, unsigned int> & itemDecisionMap,
                                         std::vector<uint32_t> & tbp, std::vector<uint32_t> & tap, std::vector<uint32_t> & tav,
                                         uint16_t & triggerType ) const;


      StatusCode constructTIPVector( const std::map<std::string, unsigned int> & thrMultiMap,
                                     std::vector<uint32_t> & tip ) const;




   private:

      enum WrdType { TBP = 0x01, TAP = 0x02, TAV = 0x04 };

      // configuration information
      std::unique_ptr<ThresholdMap>         m_thrConfigMap{ nullptr };    //!< threshold name -> TIP bit range (not yet set for Phase 2)
      std::unique_ptr<ItemMap>              m_itemConfigMap{ nullptr };   //!< item name -> logic, CTP ID, trigger type, bunch groups
   };

} // namespace LVL1CTP

#endif // TRIGT1CTP_RESULTBUILDERPHASE2_H
