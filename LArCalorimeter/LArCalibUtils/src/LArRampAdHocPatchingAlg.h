/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-

/**
 * @file LArRampAdHocPatchingAlg.h
 * @author Marco Delmastro <Marco.Delmastro@cern.ch>
 * @date Mar 2010
 * @brief Algorithm implementing ad-hoc Ramp patches
 */

#ifndef LARRAMPADHOCPATCHINGALG_H
#define LARRAMPADHOCPATCHINGALG_H
 
#include "AthenaBaseComps/AthAlgorithm.h"
//#include "GaudiKernel/ToolHandle.h"
#include "LArRawConditions/LArRampComplete.h"

#include <vector>
#include <string>

class LArRampAdHocPatchingAlg : public AthAlgorithm 
{ 
 public:
  /**
   * @brief regular Algorithm constructor
   */
  using AthAlgorithm::AthAlgorithm;

  /**
   * @brief Destructor
   */
  ~LArRampAdHocPatchingAlg();

  /**
   * @brief Initialize method.
   * @return Gaudi status code.
   * Analyzes and verifies the jobOption settings
   */
  StatusCode initialize();

  /**
   * @brief Empty Execute method
   */
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;}

   /**
   * @brief Finalize method.
   * @return Gaudi status code.
   * All the job is done here
   */
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:

  typedef LArRampComplete::LArCondObj LArRampObj;

  const LArRampComplete* m_contIn{nullptr}; 
  LArRampComplete* m_contOut{nullptr};  

  StringProperty m_containerKey{this, "ContainerKey", ""};
  StringProperty m_newContainerKey{this, "NewContainerKey", ""};

  /*
  std::vector<HWIdentifier> m_channelsToBePatchedHG;
  std::vector<HWIdentifier> m_channelsToBePatchedMG;
  std::vector<HWIdentifier> m_channelsToBePatchedLG;
  */

  UnsignedIntegerArrayProperty m_channelsToBePatchedHG{this, "ChannelsToBePatchedHG", {}};
  UnsignedIntegerArrayProperty m_channelsToBePatchedMG{this, "ChannelsToBePatchedMG", {}};
  UnsignedIntegerArrayProperty m_channelsToBePatchedLG{this, "ChannelsToBePatchedLG", {}};

  UnsignedIntegerArrayProperty m_patchesToBeAppliedHG{this, "PatchesToBeAppliedHG", {}};
  UnsignedIntegerArrayProperty m_patchesToBeAppliedMG{this, "PatchesToBeAppliedMG", {}};
  UnsignedIntegerArrayProperty m_patchesToBeAppliedLG{this, "PatchesToBeAppliedLG", {}};

  Gaudi::Property<std::vector<std::vector<double>>> m_valuesToBeAppliedHG{this, "ValuesToBeAppliedHG", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_valuesToBeAppliedMG{this, "ValuesToBeAppliedMG", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_valuesToBeAppliedLG{this, "ValuesToBeAppliedLG", {}};

  enum patchMethod{
    ZeroIntercept,
    PutValues
  };

  
  bool ZeroTheIntercept(HWIdentifier chid, unsigned gain);
  bool PutTheValues(HWIdentifier chid, std::vector<double>& rvalues, unsigned gain);
  StatusCode ApplyAdHocPatches( std::vector<unsigned>& channelsToBePatched,  std::vector<unsigned>& patchesTobeApplied, std::vector<std::vector<double> >& valuesToBeApplied, unsigned gain );

  BooleanProperty m_useCorrChannel{this, "UseCorrChannels", false, "True: Use separate correction COOL channel, False: Correction + data in the same channel"};

};

#endif

