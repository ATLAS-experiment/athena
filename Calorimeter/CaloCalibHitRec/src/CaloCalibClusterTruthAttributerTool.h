/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CALOCALIBHITREC_CALOCALIBCLUSTERTRUTHATTRIBUTERTOOL_H
#define CALOCALIBHITREC_CALOCALIBCLUSTERTRUTHATTRIBUTERTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "CaloCalibHitRec/ICaloCalibClusterTruthAttributerTool.h"
#include "LArElecCalib/ILArfSampl.h"
#include "StoreGate/ReadCondHandleKey.h"

/** Concrete tool that calculates calibration hit truth energies in xAOD::CaloCluster */

class CaloCalibClusterTruthAttributerTool : public extends<AthAlgTool, ICaloCalibClusterTruthAttributerTool> {

public:

  CaloCalibClusterTruthAttributerTool(const std::string& type,const std::string& name,const IInterface* parent);
  virtual ~CaloCalibClusterTruthAttributerTool();

  virtual StatusCode initialize() override;
  
  /** This calculates the truth energies of N leading truth particles in a topocluster */
  virtual StatusCode calculateTruthEnergies(const EventContext& ctx
					    , const xAOD::CaloCluster& theCaloCluster
					    , unsigned int numTruthParticles
					    , const std::map<Identifier,std::vector<const CaloCalibrationHit*> >& identifierToCaloHitMap
					    , std::vector<std::pair<unsigned int, double > >& truthIDTrueCalHitEnergy) const override;

private:
   /** Toggle storage of invisible and escaped energy - by default this is false, and hence we do not store the invisible or escaped calibration hit truth (ctt) energy. Hence only the EM and nonEM truth ctt energy is stored by default */
  Gaudi::Property<bool> m_fullTruthEnergy{this,"storeFullTruthEnergy",false,"Toggle storage of invisible and escaped energy"};

  /** Toggle whether to use cell weights or not to calculate calibration hit contribution */
  Gaudi::Property<bool> m_useCellWeights{this,"useCellWeights",false,"Toggle whether to use cell weights or not to calculate calibration hit contribution"};

  /** If true, the hits are in-time pile-up hits whose particle ID is already k * stride + unique ID
      (see MergeCalibHitsTool) and is used as it is. False (default): standard behaviour. */
  Gaudi::Property<bool> m_pileUpHits{this,"pileUpHits",false,"Hits are in-time pile-up hits whose particle ID is used as it is (see MergeCalibHitsTool)"};

  /** If true, only presampler cells are used and each hit is weighted by (1/fSampl - 1),
      i.e. the energy a 1/fSampl presampler correction would add. */
  Gaudi::Property<bool> m_presamplerExtraOnly{this,"presamplerExtraOnly",false,"Only presampler cells, weighted by (1/fSampl - 1)"};

  /** LAr sampling fractions, only used if presamplerExtraOnly is true */
  SG::ReadCondHandleKey<ILArfSampl> m_fSamplKey{this,"fSamplKey","LArfSamplSym","SG key for the LAr sampling fractions"};

};
#endif
