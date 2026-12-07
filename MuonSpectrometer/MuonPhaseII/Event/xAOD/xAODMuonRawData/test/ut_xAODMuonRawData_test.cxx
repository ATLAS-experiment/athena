/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#undef NDEBUG
#include <cassert>
#include <iostream>
#include <memory>
#include <type_traits>

#include "AthContainers/ConstDataVector.h"
#include "xAODMuonRawData/MdtRDO.h"
#include "xAODMuonRawData/MmRDOAuxContainer.h"
#include "xAODMuonRawData/MmRDOContainer.h"
#include "xAODMuonRawData/MuonRobHeaderAuxContainer.h"
#include "xAODMuonRawData/MuonRobHeaderContainer.h"
#include "xAODMuonRawData/sTgcRDOAuxContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

using TechIdx = Muon::MuonStationIndex::TechnologyIndex;

namespace {

  void testMm(xAOD::MmRDOContainer& mm) {
    xAOD::MmRDO* rdo = mm.push_back(std::make_unique<xAOD::MmRDO>());
    rdo->setIdentifierHash(IdentifierHash{42});
    rdo->setStatus(0);
    rdo->setGasGap(3);
    rdo->setChannel(5000);
    rdo->setTdo(200);
    rdo->setPdo(1023);
    rdo->setRelBcId(7);
    rdo->setFlag(xAOD::MuonRDO::Flag::Saturated);
    rdo->setNeighbor();

    const xAOD::MmRDO& c = *mm.back();
    assert(c.technology() == TechIdx::MM);
    assert(c.identifierHash() == IdentifierHash{42});
    assert(c.gasGap() == 3 && c.channel() == 5000 && c.tdo() == 200 && c.pdo() == 1023 && c.relBcId() == 7);
    assert(c.neighbor());
    assert(c.hasFlag(xAOD::MuonRDO::Flag::Saturated) && !c.hasFlag(xAOD::MuonRDO::Flag::ParityError));
    assert(c.isGood());  // saturated hits are good
    assert(c.status() == ((1U << 2) | (1U << 8)));

    rdo->setNeighbor(false);
    rdo->setFlag(xAOD::MuonRDO::Flag::ParityError);
    assert(!c.neighbor() && !c.isGood());

    // hit of a ROB that is not valid (flagged by the decoding)
    rdo->setFlag(xAOD::MuonRDO::Flag::ParityError, false);
    assert(c.isGood());
    rdo->setFlag(xAOD::MuonRDO::Flag::BadRob);
    assert(c.hasFlag(xAOD::MuonRDO::Flag::BadRob) && !c.isGood());
    assert(c.status() == ((1U << 2) | (1U << 4)));
    rdo->setFlag(xAOD::MuonRDO::Flag::BadRob, false);
  }

  void testStgc(xAOD::sTgcRDOContainer& stgc) {
    for (const auto type : {xAOD::sTgcRDO::ChannelType::Pad, xAOD::sTgcRDO::ChannelType::Strip, xAOD::sTgcRDO::ChannelType::Wire}) {
      xAOD::sTgcRDO* rdo = stgc.push_back(std::make_unique<xAOD::sTgcRDO>());
      rdo->setIdentifierHash(IdentifierHash{7});
      rdo->setStatus(0);
      rdo->setGasGap(1);
      rdo->setChannelType(type);
      rdo->setChannel(100);
      rdo->setTdo(1);
      rdo->setPdo(2);
      rdo->setRelBcId(3);
      rdo->setFlag(xAOD::MuonRDO::Flag::Masked);
    }
    assert(stgc.size() == 3);
    assert(stgc[0]->channelType() == xAOD::sTgcRDO::ChannelType::Pad);
    assert(stgc[2]->channelType() == xAOD::sTgcRDO::ChannelType::Wire);
    assert(stgc[1]->technology() == TechIdx::STGC);
    assert(!stgc[1]->isGood() && !stgc[1]->neighbor());
  }

  void testRobHeader() {
    xAOD::MuonRobHeaderContainer robs;
    xAOD::MuonRobHeaderAuxContainer robsAux;
    robs.setStore(&robsAux);
    xAOD::MuonRobHeader* rob = robs.push_back(std::make_unique<xAOD::MuonRobHeader>());
    rob->setSourceId(0x6B0003);
    rob->setTechnology(TechIdx::MM);
    rob->setL1Id(0x123456);
    rob->setBcId(0xABC);
    rob->setRobStatus(0);
    rob->setRodStatus(0);
    rob->setNRDOs(1);
    rob->setFlags(0);
    assert(rob->isValid());
    assert(rob->technology() == TechIdx::MM && rob->l1Id() == 0x123456 && rob->bcId() == 0xABC);
    rob->setFlag(xAOD::MuonRobHeader::Flag::L1IdMismatch);
    rob->setTechFlag(3, true);
    assert(!rob->isValid() && rob->flags() == ((1U << 3) | (1U << 19)));
    rob->setFlag(xAOD::MuonRobHeader::Flag::L1IdMismatch, false);
    rob->setTechFlag(3, false);
    assert(rob->isValid());
  }

}  // namespace

int main() {
  xAOD::MmRDOContainer mm;
  xAOD::MmRDOAuxContainer mmAux;
  mm.setStore(&mmAux);
  testMm(mm);

  xAOD::sTgcRDOContainer stgc;
  xAOD::sTgcRDOAuxContainer stgcAux;
  stgc.setStore(&stgcAux);
  testStgc(stgc);

  // view over the RDOs of all the technologies through the common base
  ConstDataVector<xAOD::MuonRDOContainer> all{SG::VIEW_ELEMENTS};
  for (const xAOD::MmRDO* rdo : mm) all.push_back(rdo);
  for (const xAOD::sTgcRDO* rdo : stgc) all.push_back(rdo);
  assert(all.size() == 4);
  assert(all[0]->technology() == TechIdx::MM && all[0]->identifierHash() == IdentifierHash{42});
  for (std::size_t i = 1; i < all.size(); ++i) {
    assert(all[i]->technology() == TechIdx::STGC && all[i]->identifierHash() == IdentifierHash{7});
  }

  // placeholder of the other technologies
  static_assert(std::is_base_of_v<xAOD::MuonRDO, xAOD::MdtRDO>);

  testRobHeader();

  std::cout << "ut_xAODMuonRawData: OK" << std::endl;
  return 0;
}
