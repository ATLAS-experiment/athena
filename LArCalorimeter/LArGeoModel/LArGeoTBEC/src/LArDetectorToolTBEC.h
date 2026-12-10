/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARGEOMODEL_LARDETECTORTOOLTBEC_H
#define LARGEOMODEL_LARDETECTORTOOLTBEC_H

#include "GeoModelUtilities/GeoModelTool.h"

class LArDetectorToolTBEC final : public GeoModelTool {

public:

    // Standard Constructor
    using GeoModelTool::GeoModelTool;

    // Standard Destructor
    virtual ~LArDetectorToolTBEC() override final;

    // Create Method:
    virtual StatusCode create() override final;
	
 private:
    
    Gaudi::Property<int> m_ecVisLimit{this, "ECVisLimit", -1};

};

#endif 
