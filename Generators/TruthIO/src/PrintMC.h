/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRUTHIO_PRINTMC_H
#define TRUTHIO_PRINTMC_H

#include "GeneratorModules/GenBase.h"
#include "GeneratorModules/GenData.h"
#include "xAODEventInfo/EventInfo.h"

#include <memory>
#include <cstdint>
/// Print MC event details for a range of event numbers
class PrintMC : public GenBase {
public:

  using GenBase::GenBase;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) override;

private:
  SG::ReadHandleKey<xAOD::EventInfo> m_evtInfoKey{this
      , "EventInfo"
      , "EventInfo"
      , "ReadHandleKey for xAOD::EventInfo" };
  
  std::string m_keyout;
  Gaudi::Property<bool> m_VerboseOutput{this, "VerboseOutput", true, "Print out detailed information or not"};
  Gaudi::Property<std::string> m_printsty{this, "PrintStyle", "Barcode", "Type of info to print out: 'Barcode' or 'Vertex'"};
  Gaudi::Property<bool> m_vertexinfo{this, "VertexInfo", false, "Print out vertex information"};
  Gaudi::Property<uint64_t> m_firstEvt{this, "FirstEvent", 1, "Lowest event number to print"};
  Gaudi::Property<uint64_t> m_lastEvt{this, "LastEvent", 100000000, "Highest event number to print"};
  Gaudi::Property<bool> m_trustHepMC{this, "TrustHepMC", false, "Use the event numbers in the HepMC record to choose the events to print"};
  std::shared_ptr<GenData> m_gendata{nullptr};

};

#endif
