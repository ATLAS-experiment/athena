/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARBADFEBMASKER_H
#define LARBADFEBMASKER_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ToolHandle.h"
#include "Identifier/HWIdentifier.h" 
#include "LArRecConditions/LArBadChannelCont.h"
#include "LArRecConditions/ILArBadFebMasker.h"

#include "StoreGate/ReadCondHandleKey.h"

class LArBadFebMasker : public extends<AthAlgTool, ILArBadFebMasker>
{
public:

   using base_class::base_class;
   virtual ~LArBadFebMasker();

   virtual StatusCode initialize() override;

   virtual bool febMissing( const HWIdentifier& febId) const override final;
   virtual bool shouldbeMasked(const  HWIdentifier& febId) const override final;
   virtual LArBadFeb febStatus(const  HWIdentifier& febId) const override final;

   virtual bool isMaskingOn() const override final//allow the client code to check in order to optimize
      {return m_doMasking;}

private:

   typedef LArBadFebEnum::BitWord BitWord;

   void buildBitMask();
   static const std::vector<std::string>& defaultProblems();

   SG::ReadCondHandleKey<LArBadFebCont> m_bfContKey{this, "BFKey", "LArBadFeb", "Key of the BadFebContainer in the conditions store"};
   BitWord                      m_bitMask{0};        // The list of problems from m_problemWords, in bit form.
   Gaudi::Property<std::vector<std::string>> m_problemWords{this, "ProblemsToMask", defaultProblems(), "List of FEB problems to be masked."};
   Gaudi::Property<bool> m_doMasking{this, "DoMasking", false, "Flag to turn FEB masking on or off."};

};

#endif
