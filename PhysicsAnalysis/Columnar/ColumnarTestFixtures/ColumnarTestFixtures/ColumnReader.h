/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


#ifndef COLUMNAR_TEST_FIXTURES_COLUMN_READER_H
#define COLUMNAR_TEST_FIXTURES_COLUMN_READER_H

#include <ColumnarInterfaces/ColumnarDef.h>
#include <ColumnarTestFixtures/Configuration.h>
#include <ColumnarToolWrapper/ColumnVectorWrapper.h>
#include <ColumnarToolWrapper/ColumnarToolHelpers.h>

#include <Rtypes.h>

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <variant>

class TTree;
namespace ROOT
{
  class RNTupleModel;
  class RNTupleReader;
  namespace Experimental
  {
    class RNTupleInspector;
  }
}

namespace columnar
{
  class ColumnVectorData;

  namespace TestUtils
  {
    struct BranchPerfData;
    struct TestDefinition;

    struct RNTupleBackend {
      ROOT::RNTupleReader* reader = nullptr;
      ROOT::Experimental::RNTupleInspector* inspector = nullptr;
    };

    using Backend = std::variant<TTree*, RNTupleBackend*>;

    class ColumnReader
    {
    public:

      struct OutputColumnInfo
      {
        std::string name;
        bool isOffset = false;
        bool primary = false;
        bool enabled = false;
        std::size_t columnIndex = ColumnVectorHeader::nullIndex;
      };
      std::vector<OutputColumnInfo> outputColumns;

      virtual ~ColumnReader () noexcept = default;

      virtual bool connect(Backend source, std::unordered_map<std::string, const std::vector<ColumnarOffsetType>*>& offsetColumns, std::unordered_map<std::string, ColumnInfo>& requestedColumns) = 0;

      /// @brief connect this reader only to provide the offsets of its
      /// container, if they are requested but nobody provides them
      ///
      /// This is for containers that get requested without any of their
      /// columns, e.g. containers that are only the target of links. It
      /// gets called after @ref connect has been called on all readers,
      /// and readers that can't do this return false.
      virtual bool connectOffsetsOnly (Backend /*source*/, std::unordered_map<std::string, const std::vector<ColumnarOffsetType>*>& /*offsetColumns*/, std::unordered_map<std::string, ColumnInfo>& /*requestedColumns*/)
      {
        return false;
      }

      /// @brief lookup and store column indices from the header for all enabled output columns
      void connectColumnIndices (const ColumnVectorHeader& header)
      {
        for (auto& col : outputColumns)
        {
          if (col.enabled)
            col.columnIndex = header.getColumnIndex (col.name);
        }
      }

      virtual void clearColumns () = 0;

      virtual void getEntry (Long64_t entry) = 0;

      virtual void setData (ColumnVectorData& columnData) = 0;

      [[nodiscard]] virtual BranchPerfData getPerfData (float emptyTime) = 0;

      virtual void collectColumnData () = 0;

      /// @brief add fields to the output n-tuple model for those of the
      /// requested output columns this reader provides
      ///
      /// The requested columns are in the format of @ref
      /// TestDefinition::outputColumns, and the ones handled get
      /// removed from `requestedOutputs`.  This gets called after @ref
      /// connect.  The default is to provide no output fields.
      virtual void addOutputFields (ROOT::RNTupleModel& /*model*/, const std::unordered_map<std::string,ColumnInfo>& /*columnInfo*/, std::set<std::string>& /*requestedOutputs*/)
      {}

      /// @brief set the values of the output fields added in @ref
      /// addOutputFields for the given event in the current batch
      virtual void fillOutputFields (std::size_t /*eventInBatch*/)
      {}
    };

    /// @brief check whether the given column of a reader is one of the
    /// requested output columns, and if so remove it from
    /// `requestedOutputs` and return its output field name
    ///
    /// This is the common part of @ref ColumnReader::addOutputFields
    /// for the readers that provide a single output field.
    [[nodiscard]] std::optional<std::string> claimOutputField (const std::unordered_map<std::string,ColumnInfo>& columnInfo, std::set<std::string>& requestedOutputs, const ColumnReader::OutputColumnInfo& column);

    void makeCommonColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns);
    void makeTTreeColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, TTree *tree);
    void makeRNTupleColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, RNTupleBackend* rntbackend);
    void makeCommonLateColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, const std::vector<std::string>& allMetTermNames);
    /// @brief make the readers for the fixed columns (see @ref
    /// TestDefinition::fixedColumns) that are requested in the header
    ///
    /// These need to come after the readers providing the offsets of
    /// their containers.  As they are only made for requested columns,
    /// a reader that then doesn't get connected means its column is
    /// provided by another reader (i.e. the input file).
    [[nodiscard]] std::vector<std::shared_ptr<ColumnReader>> makeFixedColumnReaders (const ColumnVectorHeader& columnHeader, const std::map<std::string,FixedColumnValue>& fixedColumns);

    void makeEventIndexColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, const ColumnVectorHeader& columnHeader);
    void makeOutputColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, const ColumnVectorHeader& columnHeader);
  }
}

#endif