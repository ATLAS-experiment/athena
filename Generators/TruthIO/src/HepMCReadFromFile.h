/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRUTHIO_HEPMCREADFROMFILE_H
#define TRUTHIO_HEPMCREADFROMFILE_H

#include "GeneratorModules/GenBase.h"
#include "AtlasHepMC/IO_GenEvent.h"
#include <memory>

class StoreGateSvc;

class HepMCReadFromFile : public GenBase {
public:

  using GenBase::GenBase;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) override;
  virtual StatusCode finalize() override;

private:

  Gaudi::Property<std::string> m_input_file{this, "InputFile", "events.hepmc"};
  int m_event_number{0};
  double m_sum_xs{0};
  
  std::shared_ptr<HepMC3::Reader> m_hepmcio;
};

#endif
