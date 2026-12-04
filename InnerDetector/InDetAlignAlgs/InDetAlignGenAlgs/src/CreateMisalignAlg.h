/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef INDETALIGNMENT_CREATEMISALIGNALG_H
#define INDETALIGNMENT_CREATEMISALIGNALG_H

// CreateMisalignAlg.h
//

// Gaudi includes
#include "AthenaBaseComps/AthAlgorithm.h"

#include "GaudiKernel/NTuple.h"
#include "GaudiKernel/ToolHandle.h"
#include "GaudiKernel/ServiceHandle.h"

// CLHEP includes
#include "CLHEP/Matrix/Vector.h"
#include "CLHEP/Geometry/Transform3D.h"
#include "CLHEP/Units/SystemOfUnits.h"

#include "Identifier/Identifier.h"
#include "InDetAlignGenTools/IInDetAlignDBTool.h"
#include "TRT_ConditionsServices/ITRT_AlignDbSvc.h"
#include "InDetReadoutGeometry/SiDetectorElementCollection.h"
#include "TRT_ReadoutGeometry/TRT_DetElementContainer.h"
#include "StoreGate/ReadCondHandleKey.h"
#include <vector>

//Forward declaration
class IdentifierHash;
class TTree;

class AtlasDetectorID;
class PixelID;
class SCT_ID;
class TRT_ID;

namespace InDetAlignment {
class CreateMisalignAlg : public AthAlgorithm {

public:

    //Gaudi style constructor and execution methods
    /** Standard Athena-Algorithm Constructor */
    using AthAlgorithm::AthAlgorithm;
    /** Default Destructor */
    ~CreateMisalignAlg();

    /** standard Athena-Algorithm method */
    StatusCode          initialize();
    /** standard Athena-Algorithm method */
    StatusCode          execute(const EventContext& ctx);
    /** standard Athena-Algorithm method */
    StatusCode          finalize();

private:
    // Data Members m_*
    const AtlasDetectorID                 *m_idHelper{nullptr};
    const PixelID                         *m_pixelIdHelper{nullptr};
    const SCT_ID                          *m_sctIdHelper{nullptr};
    const TRT_ID                          *m_trtIdHelper{nullptr};

    ToolHandle< IInDetAlignDBTool >        m_IDAlignDBTool{this, "IDAlignDBTool", "InDetAlignDBTool"};
    ServiceHandle<ITRT_AlignDbSvc>          m_trtaligndbservice{this, "TRTAlignDBService", "TRT_AlignDbSvc"};

    // algorithm parameters, possible to declare at runtime
    StringProperty                         m_asciiFileNameBase{this, "ASCIIFilenameBase", "MisalignmentSet"};  ///< filename basis for ASCII files with alignment constants
    StringProperty                         m_SQLiteTag{this, "SQLiteTag", "test_tag"};          ///< tag name for the ConditionsDB

    bool                                   m_firstEvent{true};         //!< Flag for Setup of AlignModuleList (1st event)
    BooleanProperty                        m_createFreshDB{this, "CreateFreshDB", true};      ///< Flag to call the createDB method of DBTool
                                                                 ///< (to be switched off when adding misalignments to a given geometry)
    IntegerProperty                        m_MisalignmentMode{this, "MisalignMode", 0};   //!< Flag which Misalignment mode is to be generated
    long int                               m_nEvents{0};
    DoubleArrayProperty                    m_translation{this, "Translation_Scale", {0.1, 0.1, 0.1}};        ///< Flag which turns on misalignment with translation 
    DoubleArrayProperty                    m_rotation{this, "Rotation_Scale", {0.1, 0.1, 0.1}};           ///< Flag which turns on misalignment with rotation 
    DoubleArrayProperty                    m_local_translation{this, "Local_Translation", {0., 0., 0.}};        ///< Specify misalignment with translation
    DoubleArrayProperty                    m_local_rotation{this, "Local_Rotation", {0., 0., 0.}};           ///< Specify misalignment with rotation
    StringProperty                         m_index{this, "Index", ""};              ///< Generate misalignment according to module indices
    Gaudi::Property<double> m_Misalign_x {this,"MisalignmentX",0.0,"Fixed X shift (mode 1 and 2)"};
    Gaudi::Property<double> m_Misalign_y {this,"MisalignmentY",0.0,"Fixed Y shif (model 1 and 2)"};       
    Gaudi::Property<double> m_Misalign_z {this,"MisalignmentZ",0.0,"Fixed Z shift (mode 1 and 2)"};
    Gaudi::Property<double> m_Misalign_alpha {this,"MisalignmentAlpha",0.0,"Fixed Alpha shift (model 1 and 2)"};
    Gaudi::Property<double> m_Misalign_beta {this,"MisalignmentBeta",0.0,"Fixed Beta shift (mode 1 and 2)"};
    Gaudi::Property<double> m_Misalign_gamma {this,"MisalignmentGamma",0.0,"Fixed Gamma shift (model 1 and 2)"};     
    Gaudi::Property<double> m_RndmMisalignWidth_x {this,"RandomMisalignmentWidthX",0.1,"Gaussian width of X random misalignments (mode 2)"};
    Gaudi::Property<double> m_RndmMisalignWidth_y {this,"RandomMisalignmentWidthY",0.1,"Gaussian width of Y random misalignments (mode 2)"};
    Gaudi::Property<double> m_RndmMisalignWidth_z {this,"RandomMisalignmentWidthZ",0.1,"Gaussian width of Z random misalignments (mode 2)"};
    Gaudi::Property<double> m_RndmMisalignWidth_alpha {this,"RandomMisalignmentWidthAplha",0.1,"Gaussian width of Alpha random misalignments (mode 2)"};
    Gaudi::Property<double> m_RndmMisalignWidth_beta {this,"RandomMisalignmentWidthBeta",0.1,"Gaussian width of Beta random misalignments (mode 2)"};
    Gaudi::Property<double> m_RndmMisalignWidth_gamma {this,"RandomMisalignmentWidthGamma",0.1,"Gaussian width of Gamma random misalignments (mode 2)"};
    DoubleProperty                         m_Misalign_maxShift{this, "MaxShift", 1*CLHEP::mm};  //!< Maximum shift for global modes
    DoubleProperty                         m_Misalign_maxShift_Inner{this, "MaxShiftInner", 50*CLHEP::micrometer};  //!< Maximum shift of the Pixel B-layer in curl (d0 bias!)
    DoubleProperty                         m_ScalePixelIBL{this, "ScalePixelIBL", 1.};
    DoubleProperty                         m_ScalePixelDBM{this, "ScalePixelDBM", 1.};
    DoubleProperty                         m_IBLBowingTshift{this, "IBLBowingTshift", 0.};    //!< The relative temp shift of set point that intriduces bowing (sign is important)
    IntegerProperty                        m_targetLayer{this, "TargetLayer", 0};         //!< ITk barrel layer selector for dedicated ITk modes (-1 means all layers)
    IntegerProperty                        m_targetLayerMax{this, "TargetLayerMax", -999};      //!< Upper ITk barrel layer selector for layer-range modes (-999 means unused)
    StringProperty                         m_endcapShiftConvention{this, "EndcapShiftConvention", "outward"}; //!< Endcap z-shift convention for mode 41
    DoubleProperty                         m_radialShift{this, "RadialShift", 0.};        //!< Barrel radial shift for mode 43
    StringProperty                         m_radialShiftConvention{this, "RadialShiftConvention", "outward"}; //!< Barrel radial shift convention for mode 43
    StringProperty                         m_radialSubdetector{this, "RadialSubdetector", "Pixel"};  //!< Subdetector selector for mode 43: Pixel, Strip, or Both
    DoubleProperty                         m_ScalePixelBarrel{this, "ScalePixelBarrel", 1.};
    DoubleProperty                         m_ScalePixelEndcap{this, "ScalePixelEndcap", 1.};
    DoubleProperty                         m_ScaleSCTBarrel{this, "ScaleSCTBarrel", 1.};
    DoubleProperty                         m_ScaleSCTEndcap{this, "ScaleSCTEndcap", 1.};
    DoubleProperty                         m_ScaleTRTBarrel{this, "ScaleTRTBarrel", 1.};
    DoubleProperty                         m_ScaleTRTEndcap{this, "ScaleTRTEndcap", 1.};


    std::map<Identifier, HepGeom::Point3D<double> >  m_ModuleList;        //!< map of all SiIdentifiers to be misaligned and their centerpoints in global coordinates

    // Generated Initial Alignment NTuple
    TTree * m_VisualizationLookupTree{nullptr};

    int         m_AthenaHashedID{-1};
    int         m_HumanReadableID{-1};

    NTuple::Item<double> m_AlignResults_x;                    //!< Alignment parameter sensitive coordinate
    NTuple::Item<double> m_AlignResults_y;                    //!< AP not-so-sensitive coordinate
    NTuple::Item<double> m_AlignResults_z;                    //!< AP normal to module plane
    NTuple::Item<double> m_AlignResults_alpha;                //!< AP rotation around x-axis
    NTuple::Item<double> m_AlignResults_beta;                 //!< AP rotation aorund y-axis
    NTuple::Item<double> m_AlignResults_gamma;                //!< AP rotation around z-axis
    NTuple::Item<long>   m_AlignResults_Identifier_ID;        //!< ID information for this module
    NTuple::Item<long>   m_AlignResults_Identifier_PixelSCT;  //!< ID information for this module
    NTuple::Item<long>   m_AlignResults_Identifier_BarrelEC;  //!< ID information for this module
    NTuple::Item<long>   m_AlignResults_Identifier_LayerDisc; //!< ID information for this module
    NTuple::Item<long>   m_AlignResults_Identifier_Phi;       //!< ID information for this module
    NTuple::Item<long>   m_AlignResults_Identifier_Eta;       //!< ID information for this module

    NTuple::Item<double> m_Initial_center_x;             //!< Initial global center of module
    NTuple::Item<double> m_Initial_center_y;             //!< Initial global center of module
    NTuple::Item<double> m_Initial_center_z;             //!< Initial global center of module


    NTuple::Item<double> m_Global_center_x;             //!< Misaligned global center of module
    NTuple::Item<double> m_Global_center_y;             //!< Misaligned global center of module
    NTuple::Item<double> m_Global_center_z;             //!< Misaligned global center of module

    // Member Functions

    void setupSCT_AlignModule(int&);
    void setupPixel_AlignModule(int&);
    void setupTRT_AlignModule(int&);

    /// builds a HepGeom::Transform3D from the 6 Alignment Parameters
    const HepGeom::Transform3D BuildAlignTransform(const CLHEP::HepVector &);

    const Identifier reduceTRTID(Identifier id);
    const Identifier reduceTRTID(IdentifierHash &hash);

    // IBL bowing functions
    double getBowingMagParam(double temp_shift);
    double getBowingTx(double p1, double z);
  
    /// the main function which calculates and applies a transformation to each detector element
    StatusCode GenerateMisaligment();
    
    bool m_doPix{true};
    bool m_doStrip{true};
    bool m_doTRT{true};

    SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_pixelDetEleCollKey{this, "PixelDetEleCollKey", "PixelDetectorElementCollection", "Key of SiDetectorElementCollection for Pixel"};
    SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_SCTDetEleCollKey{this, "SCTDetEleCollKey", "SCT_DetectorElementCollection", "Key of SiDetectorElementCollection for SCT"};
    SG::ReadCondHandleKey<InDetDD::TRT_DetElementContainer> m_trtDetEleCollKey{this, "TRTDetEleCollKey", "TRT_DetElementContainer", "Key of TRT_DetElementContainer for TRT"};

};

} // end of namespace bracket
#endif // INDETALIGNMENT_CREATEMISALIGNALG_H
