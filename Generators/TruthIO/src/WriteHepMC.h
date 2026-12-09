/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRUTHIO_WRITEHEPMC_H
#define TRUTHIO_WRITEHEPMC_H

#include "GeneratorModules/GenBase.h"
#include "AtlasHepMC/IO_GenEvent.h"
#include <memory>

/// Write the MC event record to file
class WriteHepMC : public GenBase {
public:

  using GenBase::GenBase;
  StatusCode initialize() override;
  StatusCode execute(const EventContext& ctx) override;

  Gaudi::Property<std::string> m_outfile{this, "OutputFile", "events.hepmc"};
  Gaudi::Property<int> m_precision{this, "Precision", 8};
  Gaudi::Property<std::string> m_format{this, "Format", "hepmc3"};
  Gaudi::Property<std::string> m_units{this, "Units", "MEVMM"};

  std::shared_ptr<HepMC3::Writer> m_hepmcio;
  HepMC3::Units::MomentumUnit m_momentumunit{};
  HepMC3::Units::LengthUnit m_lengthunit{};
};

#endif
