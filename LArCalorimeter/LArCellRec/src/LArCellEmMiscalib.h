/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCELLREC_LARCELLEMMISCALIB_H
#define LARCELLREC_LARCELLEMMISCALIB_H

/*! \class LArCellEmMiscalib 
 *
 * @brief Apply miscalibration in EM calorimeter at cell level
 *
 * \ G.Unal (based on other similar tools from K.Voss)
 *
 *  \date   October 25, 2006 
 */

#include <utility>
#include <vector>

#include "StoreGate/StoreGateSvc.h"
#include "CaloUtils/CaloCellCorrection.h"

#include "CaloDetDescr/CaloDetDescrManager.h"

#include "AthenaKernel/IAthRNGSvc.h"

class LArEM_ID;
class CaloIdManager;

namespace CLHEP {
  class HepRandomEngine;
}

class LArCellEmMiscalib :  public CaloCellCorrection

{
 
 public:    
  
  LArCellEmMiscalib(const std::string& type, 
		    const std::string& name, 
		    const IInterface* parent) ;

  virtual ~LArCellEmMiscalib()=default;
  
  /*! Constructor */
  virtual StatusCode initialize() override;
  
  virtual void MakeCorrection (CaloCell* theCell,
                               const EventContext& ctx) const override;
  
 private:

  static int region(int barrelec, double eta, double phi);
  void smearingPerRegion (CLHEP::HepRandomEngine* engine);

  const LArEM_ID*   m_larem_id{nullptr};
  const CaloIdManager* m_caloIdMgr = nullptr;
  const CaloDetDescrManager* m_calodetdescrmgr = nullptr;

  ServiceHandle<IAthRNGSvc> m_rngSvc
    { this, "RndmSvc", "AthRNGSvc", "" };

  Gaudi::Property<int> m_seed{this, "Seed", 1234, "seed : should always be the same"};
  Gaudi::Property<double> m_sigmaPerRegion{this, "SigmaPerRegion", 0.005, "smearing per region"};
  Gaudi::Property<double> m_sigmaPerCell{this, "SigmaPerCell", 0.007, "smearing per cell "};
  Gaudi::Property<bool> m_undo{this, "UndoMisCalib", false, "Apply opposite sign to undo miscalibration"};

  unsigned int m_ncellem{0};
  std::vector<float> m_spread1;
  std::vector<float> m_calib;

  mutable std::once_flag m_initOnce;
  void initOnce (const EventContext& ctx); 
  SG::ReadCondHandleKey<CaloDetDescrManager> m_caloMgrKey{this,"CaloDetDescrManager", "CaloDetDescrManager"};
};

#endif // not LARCELLREC_LARCELLEMMISCALIB_H
