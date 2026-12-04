/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef INDETALIGNGENALGS_SIDISTWRITEALG_H
#define INDETALIGNGENALGS_SIDISTWRITEALG_H

#include <string>
#include "AthenaBaseComps/AthAlgorithm.h"

#include "Identifier/Identifier.h"

class PixelID;
class SCT_ID;

class SiDistWriteAlg : public AthAlgorithm {
 public:
  using AthAlgorithm::AthAlgorithm;

  StatusCode  initialize();    
  StatusCode  execute(const EventContext& ctx);
  StatusCode  finalize();  

private:

  const PixelID* m_pixid{nullptr};
  const SCT_ID* m_sctid{nullptr};
  bool m_first{true}; // first event flag
  // parameters
  BooleanProperty m_par_print{this, "Print", false}; // flag to print out information 
  IntegerProperty m_par_size{this, "ArraySize", 3}; // size of distortion array
  StringProperty m_par_readfile{this, "ReadFile", ""}; // text file to read for information
  StringProperty m_par_distkey{this, "KeyName", "/Indet/PixelDist"}; // SG key for distortion information

  // private methods
  bool readFile();
  bool makeIdent(const std::string& ident,
		 const Identifier32::value_type identhash, Identifier& identifier);
  void print();
};

#endif // INDETALIGNGENALGS_SIDISTWRITEALG_H
