/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/** 
 Authors: John Alison (johnda@hep.upenn.edu)

 Date: 22 Aug 2008

 Description: This algorithm loops over the Inner Detector elements 
   and prints thier global positions to a text file (IDgeometryTextFile.txt)

*/

#include "AthenaBaseComps/AthAlgorithm.h"

#include "InDetReadoutGeometry/SiDetectorElementCollection.h"
#include "StoreGate/ReadCondHandleKey.h"

#include <string>
#include <fstream>

namespace InDetDD {
  class TRT_DetectorManager; 
}

class TRT_ID;
class SCT_ID;
class PixelID;
class Identifier;

/////////////////////////////////////////////////////////////////////////////
class GetDetectorPositions:public AthAlgorithm {

 public:
    using AthAlgorithm::AthAlgorithm;
    StatusCode initialize();
    StatusCode execute(const EventContext& ctx);
    StatusCode finalize();

 private:
    
    /** Functions to get the data */
    void writePixelPositions();
    void writeSCTPositions();
    void writeTRTPositions();

    void writeSimpleTRTPositions();
    void writeDetailedTRTPositions(bool doDoubleSampling=false);
    void writeTRTPositions(Identifier const& trtId);
    void writeTwoTRTPositions(Identifier const& trtId);

    /** Name of the Output file */
    UnsignedIntegerProperty m_detailLevel{this, "DetailLevel", 0};
    BooleanProperty m_doTRT{this, "DoTRT", true};
    StringProperty m_outputFileName{this, "OutputTextFile", "IDgeometry.txt"};
    std::ofstream m_outputFile;

    /** Pixel Data */
    SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_pixelDetEleCollKey{this, "PixelDetEleCollKey", "PixelDetectorElementCollection", "Key of SiDetectorElementCollection for Pixel"};
    
    /** SCT Data */
    SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_SCTDetEleCollKey{this, "SCTDetEleCollKey", "SCT_DetectorElementCollection", "Key of SiDetectorElementCollection for SCT"};

    /** Tools */
    const PixelID *m_PixelHelper{nullptr};
    
    const SCT_ID *m_SCTHelper{nullptr};

    const TRT_ID *m_TRTHelper{nullptr};
    const InDetDD::TRT_DetectorManager *m_TRTDetectorManager{nullptr};
    
    /** Counter */
    int m_eventCount{-1};
    
};
