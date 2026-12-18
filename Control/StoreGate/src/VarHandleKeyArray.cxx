/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "StoreGate/VarHandleKeyArray.h"

namespace SG {


std::ostream& operator<<(std::ostream& s, const SG::VarHandleKeyArray& m) {
  std::print (s, "{}", m);
  return s;
}


} //namespace SG
