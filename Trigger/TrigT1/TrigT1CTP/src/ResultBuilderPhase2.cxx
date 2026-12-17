/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Local includes:
#include "ResultBuilderPhase2.h"
#include "CTPTriggerThreshold.h"
#include "CTPUtil.h"
#include "CTPTriggerItem.h"

#include "L1CTCommon/CTP_Constants.h"

// random number generator
#include "CLHEP/Random/RandomEngine.h"
#include "CLHEP/Random/RandFlat.h"

// STL includes:
#include <vector>
#include <map>
#include <stdexcept>

LVL1CTP::ResultBuilderPhase2::ResultBuilderPhase2( const std::string& type,
                                       const std::string& name,
                                       const IInterface* parent )
   : AthAlgTool(type, name, parent)
{
   ATH_MSG_DEBUG( "Phase 2 CTP data format:" );
   ATH_MSG_DEBUG( "  TIP words: " << LVL1::CTPDataformat::TIP_WORDS
                   << ", TBP words: " << LVL1::CTPDataformat::TBP_WORDS
                   << ", TAP words: " << LVL1::CTPDataformat::TAP_WORDS
                   << ", TAV words: " << LVL1::CTPDataformat::TAV_WORDS );
}



StatusCode
LVL1CTP::ResultBuilderPhase2::setConfiguration(const TrigConf::L1Menu& l1menu)
{
   ATH_MSG_DEBUG("Creating trigger configuration maps from given menu with " << l1menu.size() << " items and " << l1menu.thresholds().size() << " thresholds");

   // build map of name to ctp thresholds
   m_thrConfigMap = std::make_unique<ThresholdMap>( &l1menu );

   // build map of name to ctp items
   m_itemConfigMap = std::make_unique<ItemMap>( &l1menu );

   return StatusCode::SUCCESS;
}

StatusCode
LVL1CTP::ResultBuilderPhase2::constructTIPVector( const std::map<std::string, unsigned int> & /*thrMultiMap*/,
                                            std::vector<uint32_t> & tip ) const
{
   // TIP is left empty (all zeros): it is the output of the firmware switch matrix, which is
   // compiled per menu non-deterministically and not necessarily available to the simulation.
   tip.assign( LVL1::CTPDataformat::TIP_WORDS, 0 );
   return StatusCode::SUCCESS;
}



StatusCode
LVL1CTP::ResultBuilderPhase2::buildItemDecision( const std::map<std::string, unsigned int> & thrMultiMap,
                                           std::map<std::string, unsigned int> & itemDecisionMap,
                                           CLHEP::HepRandomEngine* rndmEngine,
                                           const TrigConf::L1PrescalesSet * prescales ) const
{
   itemDecisionMap.clear();

   try {
      for( const auto & itemName : m_itemConfigMap->itemNames() ) {
         auto ctpItem = m_itemConfigMap->getItem(itemName);

         bool pass_beforePrescale =  ctpItem->evaluate(thrMultiMap);
         bool pass_afterPrescale = false;
         bool pass_afterVeto = false;

         // Prescaling turns TBP into TAP. On average 1 event in PS passes, but not evenly spaced.
         if ( pass_beforePrescale ) {
            pass_afterPrescale = true;
            if ( prescales ) {
               auto ps = prescales->prescales().find( itemName );
               if ( ps != prescales->prescales().end() ) {
                  long random = CLHEP::RandFlat::shootInt( rndmEngine, 1L << LVL1::CTPConstants::PRESCALE_RANDOM_BITS );
                  pass_afterPrescale = ps->second.enabled && random >= ps->second.cut;
               }
            }
            pass_afterVeto = pass_afterPrescale; // dead time is not simulated
         }

         unsigned int result = (pass_beforePrescale ? TBP : 0) + (pass_afterPrescale ? TAP : 0) + (pass_afterVeto ? TAV : 0);

         itemDecisionMap[itemName] = result;
      }
   } catch (TrigConf::LogicParsingException & ex) {
      ATH_MSG_FATAL("Error in evaluating logic. " << ex.msg());
      return StatusCode::FAILURE;
   }
   return StatusCode::SUCCESS;
}

StatusCode
LVL1CTP::ResultBuilderPhase2::constructResultVectors( const std::map<std::string, unsigned int> & itemDecisionMap,
                                                std::vector<uint32_t> & tbp, std::vector<uint32_t> & tap, std::vector<uint32_t> & tav,
                                                uint16_t & triggerType ) const
{
   // start from zero: bits are ORed in below, so nothing the caller passed in can leak through
   tbp.assign( LVL1::CTPDataformat::TBP_WORDS, 0 );
   tap.assign( LVL1::CTPDataformat::TAP_WORDS, 0 );
   tav.assign( LVL1::CTPDataformat::TAV_WORDS, 0 );
   triggerType = 0;

   for( auto & entry : itemDecisionMap ) {
      const std::string & itemName = entry.first;
      unsigned int result = entry.second;
      bool passBP = (result & TBP) != 0;
      bool passAP = (result & TAP) != 0;
      bool passAV = (result & TAV) != 0;

      auto l1Item = m_itemConfigMap->getItem( itemName );

      if( passAV ) {
         triggerType |= l1Item->triggerType();
      }

      auto ctpId = l1Item->ctpId();
      unsigned int wordNr = ctpId / LVL1::CTPDataformat::BITS_PER_WORD;
      unsigned int posWithinWord = ctpId % LVL1::CTPDataformat::BITS_PER_WORD;

      if( passBP ) { tbp[wordNr] |= 1L << posWithinWord; }
      if( passAP ) { tap[wordNr] |= 1L << posWithinWord; }
      if( passAV ) { tav[wordNr] |= 1L << posWithinWord; }

      ATH_MSG_DEBUG( "  --> Trigger item " << itemName <<
                     " is " << ( !passBP ? "INACTIVE" : ( passAV ? "ACTIVE" : "ACTIVE (but PRESCALED)" ) ) );
   }
   ATH_MSG_DEBUG( "TriggerType byte is: 0x" << std::setw( 2 ) << std::setfill( '0' ) << std::hex << int(triggerType) );

   return StatusCode::SUCCESS;
}
