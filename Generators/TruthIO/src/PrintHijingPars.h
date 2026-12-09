/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRUTHIO_PRINTHIJINGPARS_H
#define TRUTHIO_PRINTHIJINGPARS_H

#include "GeneratorModules/GenBase.h"

#include <cstdint>

class PrintHijingPars:public GenBase {
public:
        using GenBase::GenBase;
        StatusCode initialize();
        StatusCode execute(const EventContext& ctx);
        StatusCode finalize();

private:

  // Setable Properties:-
  Gaudi::Property<std::string> m_key{this, "HijingParamsKey", "Hijing_event_params"};
  Gaudi::Property<bool> m_VerboseOutput{this, "VerboseOutput", true};
  Gaudi::Property<uint64_t> m_firstEvt{this, "FirstEvent", 1};
  Gaudi::Property<uint64_t> m_lastEvt{this, "LastEvent", 100000000};
};

#endif

