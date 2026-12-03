/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


#ifndef COLUMNAR_TEST_FIXTURES__COLUMNAR_PHYS_LITE_TEST_H
#define COLUMNAR_TEST_FIXTURES__COLUMNAR_PHYS_LITE_TEST_H

#include <AsgTools/AsgTool.h>
#include <ColumnarCore/ColumnarDef.h>
#include <ColumnarInterfaces/ColumnInfo.h>
#include <ColumnarInterfaces/IColumnarTool.h>
#include <ColumnarTestFixtures/Configuration.h>
#include <ColumnarTestFixtures/IXAODToolCaller.h>
#include <ROOT/RNTupleDescriptor.hxx>
#include <ROOT/RNTupleInspector.hxx>
#include <ROOT/RNTupleReader.hxx>
#include <ROOT/RPageStorageFile.hxx>
#include <gtest/gtest.h>

#include <functional>
#include <span>
#include <string>
#include <vector>

class TFile;
class TTree;

namespace columnar
{
  class ColumnVectorHeader;
  class ToolColumnVectorMap;

  namespace TestUtils
  {
    class ColumnReader;
    struct RNTupleBackend;
  }


  struct ColumnarPhysLiteTest : testing::Test
  {
    // cppcheck-suppress uninitMemberVarNoCtor; false positive
    const std::type_info& columnar_mode_type;
    std::unique_ptr<TFile> file;
    TTree *tree = nullptr;
    std::unique_ptr<ROOT::RNTupleReader> rntreader;
    std::unique_ptr<ROOT::Experimental::RNTupleInspector> inspector;
    columnar::TestUtils::RNTupleBackend* rntbackend = nullptr;
    std::vector<std::shared_ptr<TestUtils::ColumnReader>> knownColumns;
    /// the number of readers at the start of @ref knownColumns that
    /// read input columns (and provide container offsets), i.e. that
    /// come before the event-index and output column readers
    std::size_t numInputColumnReaders = 0;
    /// the readers for the fixed columns of the test definitions (see
    /// @ref TestUtils::TestDefinition::fixedColumns), also in @ref
    /// knownColumns
    std::vector<std::shared_ptr<TestUtils::ColumnReader>> fixedColumnReaders;
    std::vector<std::shared_ptr<TestUtils::ColumnReader>> usedColumns;
    std::unordered_map<std::string,const std::vector<ColumnarOffsetType>*> offsetColumns;

    /// @warning Do **not** try to replace this parameter with
    /// referencing ColumnarMode directly in the source file. This
    /// construct is meant to make the `ColumnarTestFixturesLib` library
    /// have no direct dependency on `ColumnarMode`.
    ColumnarPhysLiteTest (const std::type_info& val_columnar_mode_type = typeid(ColumnarMode));
    ~ColumnarPhysLiteTest ();

    /// \brief make a unique tool name to be used in unit tests
    std::string makeUniqueName ();

    /// @brief check whether we have the right mode
    static bool checkMode ();

    void setupKnownColumns (std::span<const TestUtils::TestDefinition> testDefinitions, const ColumnVectorHeader& columnHeader);

    void setupColumns (const ColumnVectorHeader& columnHeader);

    void doCall (const TestUtils::TestDefinition& testDefinition);

    void doCallMulti (const std::vector<TestUtils::TestDefinition>& testDefinitions);
  };
}

#endif
