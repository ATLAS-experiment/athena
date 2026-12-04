/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef INDETALIGNGENALGS_INDETALIGNCOG_H
#define INDETALIGNGENALGS_INDETALIGNCOG_H

/** @file InDetAlignCog.h
 *  @brief Algorithm for ID cog calculation
 *  @author Sergio Gonzalez-Sevilla <sevilla@cern.ch>
 *  Chi2-based version:
 *  Pawel Bruckman de Renstrom <bruckman@cern.ch>
 **/


#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/AlgTool.h"
#include "GaudiKernel/ToolHandle.h"
#include "GaudiKernel/ServiceHandle.h"
#include "InDetAlignGenTools/IInDetAlignDBTool.h"
#include "TRT_ConditionsServices/ITRT_AlignDbSvc.h"

#include <GeoPrimitives/GeoPrimitives.h>
#include <EventPrimitives/EventPrimitives.h>

#include "InDetReadoutGeometry/SiDetectorElementCollection.h"
#include "TRT_ReadoutGeometry/TRT_DetElementContainer.h"
#include "StoreGate/ReadCondHandleKey.h"

class PixelID;
class SCT_ID;
class TRT_ID;
class ITRT_AlignDbSvc;

namespace InDetDD {
  class TRT_BaseElement;
  class SiDetectorElement;
}

class InDetAlignCog : public AthAlgorithm {
 public:
  using AthAlgorithm::AthAlgorithm;
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();
  
 private:
  class Params_t 
  {
  public:
    Params_t () {
      m_V1.setZero();
      m_V2.setZero();
      m_A1.setZero();
      m_A2.setZero();
      m_M1.setZero();
      m_M2.setZero();
    }

    AmgVector(6) m_V1;
    AmgVector(6) m_V2;
    AmgVector(6) m_A1;
    AmgVector(6) m_A2;
    AmgSymMatrix(6) m_M1;
    AmgSymMatrix(6) m_M2;
  };


  StatusCode getSiElements(const InDetDD::SiDetectorElementCollection*,const bool, InDetAlignCog::Params_t &params);
  StatusCode getTRT_Elements(const InDetDD::TRT_DetElementCollection*,const bool, InDetAlignCog::Params_t &params);  
  StatusCode shiftIDbyCog();
  void addL1();

  void enableCoG(Amg::Transform3D&, bool, bool, bool, bool, bool, bool);
  StatusCode normalizeTransform(Amg::Transform3D&, const int);
  void scaleTransform(Amg::Transform3D&, const float);
  
  Amg::Transform3D sumTransforms(const Amg::Transform3D&,
			       const Amg::Transform3D&) const;

  void prepareDerivative(const Amg::Transform3D&, const bool=false);
  void accumulate(const Amg::Transform3D&, double* );
  void accumulateChi2(const Amg::Transform3D&, AmgSymMatrix(6)&, AmgVector(6)&, const double* );

  std::string printTransform(const Amg::Transform3D&) const;
  bool testIdentity(const Amg::Transform3D&,double,double) const;
  const Amg::Transform3D getL1Transform(int bec);
 
 private:

  
  // helpers
  const PixelID *m_pixid{nullptr};
  const SCT_ID *m_sctid{nullptr};
  const TRT_ID *m_trtid{nullptr};

  // IInDetAlignDBTool
  PublicToolHandle <IInDetAlignDBTool> m_IDAlignDBTool{this, "InDetAlignDBTool", "InDetAlignDBTool"}; 

  // TRTAlignDbTool
  // ToolHandle<ITRTAlignDbTool> m_TRTAlignDbTool; 
  ServiceHandle<ITRT_AlignDbSvc> m_TRTAlignDbTool{this, "TRTAlignDbTool", "TRT_AlignDbSvc"}; 

  SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_pixelDetEleCollKey{this, "PixelDetEleCollKey", "PixelDetectorElementCollection", "Key of SiDetectorElementCollection for Pixel"};
  SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_SCTDetEleCollKey{this, "SCTDetEleCollKey", "SCT_DetectorElementCollection", "Key of SiDetectorElementCollection for SCT"};
  SG::ReadCondHandleKey<InDetDD::TRT_DetElementContainer> m_trtDetEleContKey{this, "TRTDetEleContKey", "TRT_DetElementContainer", "Key of TRT_DetElementContainer for TRT"};
  
  // Select which detectors will be considered for cog calculation 
  IntegerProperty m_det{this, "Det", 99};       //!< Pixel=1, SCT=2, Pixel+SCT=12, TRT=3, all (silicon and TRT)=99
  IntegerProperty m_Si_bec{this, "SiBec", 99};    //!< Barrel=1, Endcaps=+-2, all (silicon)=99
  IntegerProperty m_TRT_bec{this, "TRT_Bec", 99};   //!< Barrel=-1, Endcaps=+-2, all (TRT)=99
  IntegerProperty m_Si_layer{this, "SiLayer", 99};  //!< a particular silicon layer or all (silicon)=99
  IntegerProperty m_TRT_layer{this, "TRT_Layer", 99}; //!< a particular TRT layer or all (TRT)=99

  bool m_firstEvent{true};
  BooleanProperty m_fullMatrix{this, "PrintFullMatrix", false};
  BooleanProperty m_printDB{this, "PrintDB", false};
  BooleanProperty m_SiTxtOutput{this, "SiTextOutput", false};  //!< output  Si constants to txt file ?
  BooleanProperty m_TRT_TxtOutput{this, "TRT_TextOutput", false};//!< output TRT constants to txt file ?
  BooleanProperty m_useChi2{this, "UseChi2", true};      // if to use the Chi2 fit

  DoubleProperty m_errTrans{this, "ErrorTranslation", 1e-3}; //!< acceptable value for residual global translation
  DoubleProperty m_errRot{this, "ErrorRotation", 1e-6};   //!< acceptable value for residual global rotation angles
  DoubleProperty m_sigXpixB{this, "SXpixBarrel", 0.1}; //!< assumed error for Pixel barrel local X matchnig in the Xi2 method
  DoubleProperty m_sigYpixB{this, "SYpixBarrel", 0.1};
  DoubleProperty m_sigZpixB{this, "SZpixBarrel", 0.1};
  DoubleProperty m_sigXpixE{this, "SXpixEndcap", 0.1}; //!< assumed error for Pixel endcap local X matchnig in the Xi2 method
  DoubleProperty m_sigYpixE{this, "SYpixEndcap", 0.1};
  DoubleProperty m_sigZpixE{this, "SZpixEndcap", 0.1};
  DoubleProperty m_sigXsctB{this, "SXsctBarrel", 0.1}; //!< assumed error for SCT barrel local X matchnig in the Xi2 method
  DoubleProperty m_sigYsctB{this, "SYsctBarrel", 0.1};
  DoubleProperty m_sigZsctB{this, "SZsctBarrel", 0.1};
  DoubleProperty m_sigXsctE{this, "SXsctEndcap", 0.1};
  DoubleProperty m_sigYsctE{this, "SYsctEndcap", 0.1};
  DoubleProperty m_sigZsctE{this, "SZsctEndcap", 0.1};
  DoubleProperty m_sigXtrtB{this, "SXtrtBarrel", 0.1}; //!< assumed error for TRT barrel local X matchnig in the Xi2 method
  DoubleProperty m_sigYtrtB{this, "SYtrtBarrel", 0.1};
  DoubleProperty m_sigZtrtB{this, "SZtrtBarrel", 0.1};
  DoubleProperty m_sigXtrtE{this, "SXtrtEndcap", 0.1};
  DoubleProperty m_sigYtrtE{this, "SYtrtEndcap", 0.1};
  DoubleProperty m_sigZtrtE{this, "SZtrtEndcap", 0.1};

  BooleanProperty m_doTX{this, "DoTX", true};
  BooleanProperty m_doTY{this, "DoTY", true};
  BooleanProperty m_doTZ{this, "DoTZ", true};      //!< enable/disable writing of indivitual DoF's to the db
  BooleanProperty m_doRX{this, "DoRX", true};
  BooleanProperty m_doRY{this, "DoRY", true};
  BooleanProperty m_doRZ{this, "DoRZ", true};

  BooleanProperty m_doCoG{this, "DoCoG", true};    //!< enable/disable introducing the CoG correction to the output objects
  BooleanProperty m_doL1{this, "DoL1", false};     //!< enable/disable introducing the arbitrary L1 correction to the output objects


  DoubleProperty m_traX{this, "TraX", 0.0};
  DoubleProperty m_traY{this, "TraY", 0.0};
  DoubleProperty m_traZ{this, "TraZ", 0.0};     //!< translation/rotation values (CLHEP::mm, CLHEP::rad) for the arbitrary transformation
  DoubleProperty m_rotX{this, "RotX", 0.0};
  DoubleProperty m_rotY{this, "RotY", 0.0};
  DoubleProperty m_rotZ{this, "RotZ", 0.0};


  int     m_counter{};  //!< normalization factor

  StringProperty m_sitxtfile{this, "SiTextFile", "cog_si_file.txt"}; //!< text file with dump of Si alignment constants after cog shift
  StringProperty m_trt_txtfile{this, "TRT_TextFile", "cog_trt_file.txt"}; //!< text file with dump of TRT alignment constants after cog shift
  StringProperty m_SQLiteTag{this, "SQLiteTag", "cog_tag"}; //!< SQLite tag name

  // infinitesimal global transformations used to calculate derivatives
  Amg::Transform3D m_glob_x;
  Amg::Transform3D m_glob_y;
  Amg::Transform3D m_glob_z;
  Amg::Transform3D m_grot_x;
  Amg::Transform3D m_grot_y;
  Amg::Transform3D m_grot_z;

  // Center-of-gravity 
  double         m_cog[6]{};
  Amg::Transform3D m_CoG;

  // residual global transformation
  double         m_resglob[6]{};
  Amg::Transform3D m_ResGlob;

  // Chi2 specific stuff:


};

#endif // INDETALIGNGENALGS_INDETALIGNCOG_H
