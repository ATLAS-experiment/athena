/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack

//
// includes
//

#include <ColumnarTestFixtures/ColumnReader.h>

#include <AsgMessaging/MessageCheck.h>
#include <ColumnarTestFixtures/Configuration.h>
#include <ColumnarTestFixtures/PerformanceData.h>
#include <TruthUtils/ParticleConstants.h>
#include <xAODBase/ObjectType.h>
#include <xAODMissingET/versions/MissingETBase.h>

#include <ROOT/RNTupleModel.hxx>

#include <boost/core/demangle.hpp>

//
// method implementations
//

namespace columnar 
{
  namespace TestUtils 
  {
    namespace
    {
      /// @brief the name of an output column in the format of @ref
      /// TestDefinition::outputColumns, i.e. `<container>.<decoration>`
      /// with the decoration name used in xAOD mode
      std::string xaodOutputName (const ColumnInfo& info)
      {
        const auto split = info.name.rfind ('.');
        if (split == std::string::npos)
          return info.name;
        // `replacesColumn` is a full column name, but only its last
        // component is the decoration name used in xAOD mode
        if (!info.replacesColumn.empty())
          return info.name.substr (0, split + 1) + info.replacesColumn.substr (info.replacesColumn.find_last_of ('.') + 1);
        return info.name;
      }
    }

    std::optional<std::string> claimOutputField (const std::unordered_map<std::string,ColumnInfo>& columnInfo, std::set<std::string>& requestedOutputs, const ColumnReader::OutputColumnInfo& column)
    {
      if (!column.enabled)
        return std::nullopt;
      auto infoIter = columnInfo.find (column.name);
      if (infoIter == columnInfo.end())
        return std::nullopt;
      auto requestIter = requestedOutputs.find (xaodOutputName (infoIter->second));
      if (requestIter == requestedOutputs.end())
        return std::nullopt;
      auto result = outputFieldName (*requestIter);
      requestedOutputs.erase (requestIter);
      return result;
    }

    struct ColumnReaderEventCount final : public TestUtils::ColumnReader
    {
      std::array<ColumnarOffsetType, 2> data = {0, 0};

      ColumnReaderEventCount ()
      {
        outputColumns.push_back ({.name = eventRangeColumnName, .isOffset = true});
      }

      virtual bool connect(Backend /*source*/, std::unordered_map<std::string,const std::vector<ColumnarOffsetType>*>& /*offsetColumns*/,std::unordered_map<std::string, ColumnInfo>& requestedColumns) override 
      {
        if (requestedColumns.contains(outputColumns.at(0).name))
        {
          requestedColumns.erase(outputColumns.at(0).name);
          outputColumns.at(0).enabled = true;
          return true;
        }
        return false;
      }
      virtual void clearColumns () override
      {
        data[0] = 0;
        data[1] = 0;
      }

      virtual void getEntry (Long64_t /*entry*/) override
      {
        data[1] += 1;
      }

      virtual void setData (ColumnVectorData& columnData) override
      {
        if (outputColumns.at(0).columnIndex != ColumnVectorHeader::nullIndex)
          columnData.setColumn (outputColumns.at(0).columnIndex, data.size(), data.data());
      }

      [[nodiscard]] virtual BranchPerfData getPerfData (float /*emptyTime*/) override
      {
        BranchPerfData result;
        result.name = "EventCount(auto)";
        return result;
      }

      virtual void collectColumnData () override
      {}
    };

    template <typename T>
    struct ColumnReaderOutVector final : public TestUtils::ColumnReader
    {
      T defaultValue;
      const std::vector<ColumnarOffsetType>* offsetColumn = nullptr;
      std::vector<T> outData;
      unsigned entries = 0;

      ColumnReaderOutVector (const std::string& val_columnName, const T& val_defaultValue)
        : defaultValue (val_defaultValue)
      {
        outputColumns.push_back ({.name = val_columnName});
      }

      virtual bool connect(Backend /*source*/, std::unordered_map<std::string, const std::vector<ColumnarOffsetType>*>& offsetColumns, std::unordered_map<std::string, ColumnInfo>& requestedColumns) override
      {
        auto iter = requestedColumns.find (outputColumns.at(0).name);
        if (iter == requestedColumns.end())
          return false;
        outputColumns.at(0).enabled = true;

        const auto & offsetName = iter->second.offsetName;
        if (offsetName.empty())
          throw std::runtime_error ("missing offset column for: " + outputColumns.at(0).name);

        if (auto offsetIter = offsetColumns.find (offsetName); offsetIter != offsetColumns.end())
          offsetColumn = offsetIter->second;
        else
          throw std::runtime_error ("missing offset column for: " + outputColumns.at(0).name + " (offset column: " + offsetName + ")");

        // IMPORTANT: This has to be erased at the end of the function,
        // since erasing it earlier would invalidate the offsetName
        // reference.
        requestedColumns.erase (iter);
        return true;
      }

      virtual void clearColumns () override
      {
        outData.clear ();
      }

      virtual void getEntry (Long64_t /*entry*/) override
      {
        outData.resize (offsetColumn->back(), defaultValue);
      }

      virtual void setData (ColumnVectorData& columnData) override
      {
        if (outputColumns.at(0).columnIndex != ColumnVectorHeader::nullIndex)
          columnData.setColumn (outputColumns.at(0).columnIndex, outData.size(), outData.data());
      }

      [[nodiscard]] virtual BranchPerfData getPerfData (float /*emptyTime*/) override
      {
        BranchPerfData result;
        result.name = outputColumns.at(0).name + "(out)";
        result.entries = entries;
        return result;
      }

      virtual void collectColumnData () override
      {
        entries += outData.size();
      }

      std::shared_ptr<std::vector<T>> outField;

      virtual void addOutputFields (ROOT::RNTupleModel& model, const std::unordered_map<std::string,ColumnInfo>& columnInfo, std::set<std::string>& requestedOutputs) override
      {
        if (auto fieldName = claimOutputField (columnInfo, requestedOutputs, outputColumns.at(0)))
          outField = model.MakeField<std::vector<T>> (*fieldName);
      }

      virtual void fillOutputFields (std::size_t eventInBatch) override
      {
        if (outField)
          outField->assign (outData.begin() + (*offsetColumn)[eventInBatch], outData.begin() + (*offsetColumn)[eventInBatch+1]);
      }
    };

    /// @brief a reader for per-event scalar output columns (e.g. EventInfo
    /// decorations), filled with a default value for each event
    template <typename T>
    struct ColumnReaderOutScalar final : public TestUtils::ColumnReader 
    {
      T defaultValue;
      std::vector<T> outData;
      unsigned entries = 0;

      ColumnReaderOutScalar (const std::string& val_columnName, const T& val_defaultValue)
        : defaultValue (val_defaultValue)
      {
        outputColumns.push_back ({.name = val_columnName});
      }

      virtual bool connect(Backend /*source*/, std::unordered_map<std::string, const std::vector<ColumnarOffsetType>*>& /*offsetColumns*/, std::unordered_map<std::string, ColumnInfo>& requestedColumns) override 
      {
        auto iter = requestedColumns.find (outputColumns.at(0).name);
        if (iter == requestedColumns.end())
          return false;
        outputColumns.at(0).enabled = true;
        requestedColumns.erase (iter);
        return true;
      }

      virtual void clearColumns () override
      {
        outData.clear ();
      }

      virtual void getEntry (Long64_t /*entry*/) override
      {
        outData.push_back (defaultValue);
      }

      virtual void setData (ColumnVectorData& columnData) override
      {
        if (outputColumns.at(0).columnIndex != ColumnVectorHeader::nullIndex)
          columnData.setColumn (outputColumns.at(0).columnIndex, outData.size(), outData.data());
      }

      [[nodiscard]] virtual BranchPerfData getPerfData (float /*emptyTime*/) override
      {
        BranchPerfData result;
        result.name = outputColumns.at(0).name + "(out)";
        result.entries = entries;
        return result;
      }

      virtual void collectColumnData () override
      {
        entries += outData.size();
      }

      std::shared_ptr<T> outField;

      virtual void addOutputFields (ROOT::RNTupleModel& model, const std::unordered_map<std::string,ColumnInfo>& columnInfo, std::set<std::string>& requestedOutputs) override
      {
        if (auto fieldName = claimOutputField (columnInfo, requestedOutputs, outputColumns.at(0)))
          outField = model.MakeField<T> (*fieldName);
      }

      virtual void fillOutputFields (std::size_t eventInBatch) override
      {
        if (outField)
          *outField = outData.at (eventInBatch);
      }
    };

    struct ColumnReaderOutputMet final : public TestUtils::ColumnReader 
    {
     std::vector<std::string> termNames;
      const std::vector<ColumnarOffsetType>* offsetColumns = nullptr;
      std::vector<ColumnarOffsetType> offsets = {0};
      std::vector<ColumnarOffsetType> namesOffsets = {0};
      std::vector<char> namesData;
      std::vector<std::size_t> namesHash;

      ColumnReaderOutputMet (const std::string& val_columnName, std::vector<std::string> val_termNames)
        : termNames (std::move (val_termNames))
      {
        outputColumns.push_back ({.name = val_columnName, .isOffset = true});
        outputColumns.push_back ({.name = val_columnName + ".name.data"});
        outputColumns.push_back ({.name = val_columnName + ".name.offset", .isOffset = true});
        outputColumns.push_back ({.name = val_columnName + ".nameHash"});
      }

      virtual bool connect([[maybe_unused]]Backend source, std::unordered_map<std::string, const std::vector<ColumnarOffsetType>*>& offsetColumns, std::unordered_map<std::string, ColumnInfo>& requestedColumns) override 
      {
       if (auto iter = requestedColumns.find (outputColumns.at(0).name);
            iter != requestedColumns.end())
          requestedColumns.erase (iter);
        else
          return false;
        outputColumns.at(0).enabled = true;

        if (auto iter = requestedColumns.find (outputColumns.at(1).name);
            iter != requestedColumns.end())
        {
          outputColumns.at(1).enabled = true;
          requestedColumns.erase (iter);
        }

        if (auto iter = requestedColumns.find (outputColumns.at(2).name);
            iter != requestedColumns.end())
        {
          outputColumns.at(2).enabled = true;
          requestedColumns.erase (iter);
        }

        if (auto iter = requestedColumns.find (outputColumns.at(3).name);
            iter != requestedColumns.end())
        {
          outputColumns.at(3).enabled = true;
          requestedColumns.erase (iter);
        }

        // For multi-tool support, skip if offset column already registered
        if (auto offsetIter = offsetColumns.find (outputColumns.at(0).name); offsetIter == offsetColumns.end())
          offsetColumns.emplace (outputColumns.at(0).name, &offsets);

        return true;
      }

      virtual void clearColumns () override
      {
        offsets.clear ();
        offsets.push_back (0);
        namesData.clear ();
        namesOffsets.clear ();
        namesOffsets.push_back (0);
        namesHash.clear ();
      }

      virtual void getEntry (Long64_t /*entry*/) override
      {
        for (const auto& termName : termNames)
        {
          namesData.insert (namesData.end(), termName.begin(), termName.end());
          namesOffsets.push_back (namesData.size());
          namesHash.push_back (std::hash<std::string> () (termName));
        }
        offsets.push_back (namesHash.size());
      }

      virtual void setData (ColumnVectorData& colData) override
      {
        if (outputColumns.at(0).columnIndex != ColumnVectorHeader::nullIndex)
          colData.setColumn (outputColumns.at(0).columnIndex, offsets.size(), offsets.data());
        if (outputColumns.at(1).columnIndex != ColumnVectorHeader::nullIndex)
          colData.setColumn (outputColumns.at(1).columnIndex, namesData.size(), namesData.data());
        if (outputColumns.at(2).columnIndex != ColumnVectorHeader::nullIndex)
          colData.setColumn (outputColumns.at(2).columnIndex, namesOffsets.size(), namesOffsets.data());
        if (outputColumns.at(3).columnIndex != ColumnVectorHeader::nullIndex)
          colData.setColumn (outputColumns.at(3).columnIndex, namesHash.size(), namesHash.data());
      }

      [[nodiscard]] virtual BranchPerfData getPerfData (float /*emptyTime*/) override
      {
        BranchPerfData result;
        result.name = outputColumns.at(0).name + "(met-out)";
        return result;
      }

      virtual void collectColumnData () override
      {}
    };



    /// @brief a reader filling the event-index column for an offset
    /// map
    ///
    /// This has to run after the reader for the offset column itself,
    /// so that the entries for the current event are known.
    struct ColumnReaderEventIndex final : public TestUtils::ColumnReader
    {
      const std::vector<ColumnarOffsetType>* offsetColumn = nullptr;
      std::vector<ColumnarOffsetType> data;
      ColumnarOffsetType currentEvent = 0;
      unsigned entries = 0;

      explicit ColumnReaderEventIndex (const std::string& val_columnName)
      {
        outputColumns.push_back ({.name = val_columnName});
      }

      virtual bool connect(Backend /*source*/, std::unordered_map<std::string, const std::vector<ColumnarOffsetType>*>& offsetColumns, std::unordered_map<std::string, ColumnInfo>& requestedColumns) override
      {
        auto iter = requestedColumns.find (outputColumns.at(0).name);
        if (iter == requestedColumns.end())
          return false;

        const auto& offsetName = iter->second.offsetName;
        if (auto offsetIter = offsetColumns.find (offsetName); offsetIter != offsetColumns.end())
          offsetColumn = offsetIter->second;
        else if (iter->second.isOptional)
          return false;
        else
          throw std::runtime_error ("missing offset column for: " + outputColumns.at(0).name + " (offset column: " + offsetName + ")");
        outputColumns.at(0).enabled = true;

        // IMPORTANT: This has to be erased at the end of the function,
        // since erasing it earlier would invalidate the offsetName
        // reference.
        requestedColumns.erase (iter);
        return true;
      }

      virtual void clearColumns () override
      {
        data.clear ();
        currentEvent = 0;
      }

      virtual void getEntry (Long64_t /*entry*/) override
      {
        // all entries added to the offset column for this event belong
        // to the current event
        data.resize (offsetColumn->back(), currentEvent);
        ++ currentEvent;
      }

      virtual void setData (ColumnVectorData& columnData) override
      {
        if (outputColumns.at(0).columnIndex != ColumnVectorHeader::nullIndex)
          columnData.setColumn (outputColumns.at(0).columnIndex, data.size(), data.data());
      }

      [[nodiscard]] virtual BranchPerfData getPerfData (float /*emptyTime*/) override
      {
        BranchPerfData result;
        result.name = outputColumns.at(0).name + "(event-index)";
        result.entries = entries;
        return result;
      }

      virtual void collectColumnData () override
      {
        entries += data.size();
      }
    };



    void makeCommonColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns)
    {
      knownColumns.push_back (std::make_shared<ColumnReaderEventCount> ());
    }

    void makeCommonLateColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, const std::vector<std::string>& allMetTermNames)
    {
      if (!allMetTermNames.empty())
        knownColumns.push_back(std::make_shared<ColumnReaderOutputMet>("OutputMET",allMetTermNames));

      // For METMaker we need various extra columns to run. This may need
      // some work to avoid, but would likey be worth it.
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<std::uint16_t>>("AnalysisMuons.objectType", xAOD::Type::Muon));
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<float>>("AnalysisMuons.m", ParticleConstants::muonMassInMeV));
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<std::uint16_t>>("AnalysisJets.objectType", xAOD::Type::Jet));

      // These are columns that represent variables that are normally held
      // by METAssociationHelper, or alternatively are decorated on the
      // MET terms (even though they are per object).
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<float>>("AnalysisMuons.MetObjectWeight", 0));
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<float>>("AnalysisJets.MetObjectWeight", 0));
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<float>>("AnalysisJets.MetObjectWeightSoft", 0));
      knownColumns.push_back(std::make_shared<ColumnReaderOutVector<MissingETBase::Types::bitmask_t>>("METAssoc_AnalysisMET.useObjectFlags", 0));
    }

    std::vector<std::shared_ptr<ColumnReader>> makeFixedColumnReaders (const ColumnVectorHeader& columnHeader, const std::map<std::string,FixedColumnValue>& fixedColumns)
    {
      std::vector<std::shared_ptr<ColumnReader>> result;
      const auto requestedColumns = columnHeader.getAllColumnInfo();
      for (const auto& [name, value] : fixedColumns)
      {
        auto infoIter = requestedColumns.find (name);
        if (infoIter == requestedColumns.end())
          continue;
        const auto& info = infoIter->second;
        if (!info.fixedDimensions.empty())
          throw std::runtime_error ("fixed column " + name + " has fixed dimensions, which are not supported for fixed columns");
        const bool perEvent = info.offsetName == eventRangeColumnName;
        result.push_back (std::visit ([&] <typename T> (const T& val) -> std::shared_ptr<ColumnReader>
        {
          if (*info.type != typeid(T))
            throw std::runtime_error ("fixed column " + name + " is given as " + boost::core::demangle (typeid(T).name()) + ", but the tool expects " + boost::core::demangle (info.type->name()));
          if (perEvent)
            return std::make_shared<ColumnReaderOutScalar<T>> (name, val);
          return std::make_shared<ColumnReaderOutVector<T>> (name, val);
        }, value));
      }
      return result;
    }

    void makeEventIndexColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, const ColumnVectorHeader& columnHeader)
    {
      for (auto& [name, info] : columnHeader.getAllColumnInfo())
      {
        if (info.isEventIndex)
          knownColumns.push_back (std::make_shared<ColumnReaderEventIndex> (name));
      }
    }

    /// @brief create an output column reader of the given template for
    /// the type of the column, or nullptr if the type is not handled
    template <template <typename> class ReaderTemplate>
    std::shared_ptr<TestUtils::ColumnReader> makeOutputColumnReader (const ColumnInfo& info)
    {
      if (*info.type == typeid(float))
        return std::make_shared<ReaderTemplate<float>>(info.name, 0);
      if (*info.type == typeid(char))
        return std::make_shared<ReaderTemplate<char>>(info.name, 0);
      if (*info.type == typeid(std::int32_t))
        return std::make_shared<ReaderTemplate<std::int32_t>>(info.name, 0);
      if (*info.type == typeid(std::uint16_t))
        return std::make_shared<ReaderTemplate<std::uint16_t>>(info.name, 0);
      if (*info.type == typeid(std::uint32_t))
        return std::make_shared<ReaderTemplate<std::uint32_t>>(info.name, 0);
      if (*info.type == typeid(std::uint64_t))
        return std::make_shared<ReaderTemplate<std::uint64_t>>(info.name, 0);
      return nullptr;
    }

    void makeOutputColumnReaders (std::vector<std::shared_ptr<TestUtils::ColumnReader>>& knownColumns, const ColumnVectorHeader& columnHeader)
    {
      using namespace asg::msgUserCode;

      // Get all column info directly from the header (all tools have already
      // registered their columns via ToolColumnVectorMap)
      auto requestedColumns = columnHeader.getAllColumnInfo();

      for (auto& [name, info] : requestedColumns)
      {
        if (info.accessMode != ColumnAccessMode::output || !info.fixedDimensions.empty())
          continue;
        std::shared_ptr<TestUtils::ColumnReader> myColumn;
        if (info.offsetName == eventRangeColumnName)
        {
          // a per-event scalar output (e.g. an EventInfo decoration)
          myColumn = makeOutputColumnReader<ColumnReaderOutScalar> (info);
        } else
        {
          auto offsetIter = requestedColumns.find(info.offsetName);
          if (offsetIter == requestedColumns.end() || offsetIter->second.offsetName != eventRangeColumnName)
          {
            ANA_MSG_WARNING ("skipping column {} as it is neither a scalar per-event output nor a scalar decoration on a global container", name);
            continue;
          }
          myColumn = makeOutputColumnReader<TestUtils::ColumnReaderOutVector> (info);
        }
        if (!myColumn)
        {
          ANA_MSG_WARNING("unhandled column type: " << info.name << " "<< info.type->name());
          continue;
        }
        knownColumns.push_back(myColumn);
      }
    }
  }
}
