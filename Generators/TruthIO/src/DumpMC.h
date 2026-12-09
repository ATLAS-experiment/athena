/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRUTHIO_DUMPMC_H
#define TRUTHIO_DUMPMC_H

#include "GeneratorModules/GenBase.h"


/// Dump MC event record
class DumpMC : public GenBase {
public:

  using GenBase::GenBase;
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);

  Gaudi::Property<std::string> m_keyout{this, "McEventOutputKey", "GEN_EVENT"};
  Gaudi::Property<bool> m_VerboseOutput{this, "VerboseOutput", true};
  Gaudi::Property<bool> m_DeepCopy{this, "DeepCopy", false};
  Gaudi::Property<bool> m_EtaPhi{this, "EtaPhi", false};
  Gaudi::Property<bool> m_PrintQuasiStableParticles{this, "PrintQuasiStableParticles", false};
};

#endif
