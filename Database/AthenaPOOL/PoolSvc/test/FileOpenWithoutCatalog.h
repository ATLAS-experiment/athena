/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef FILEOPENWITHOUTCATALOG_H
#define FILEOPENWITHOUTCATALOG_H

#include <string>
#include <vector>

#include "PersTestBase.h"
#include "SimpleTestClass.h"

class TestDriver : public PersTestBase {
public:
  TestDriver(const std::string& filename, const std::string& catname);

  int execute();

  void write();
  // read back using possibly a different path and name type
  void read(const std::string& fileName = "");  // by default use the name used for writing

  std::string m_fileName;

private:
  std::vector<SimpleTestClass> m_simpleTestClass;
};

#endif
