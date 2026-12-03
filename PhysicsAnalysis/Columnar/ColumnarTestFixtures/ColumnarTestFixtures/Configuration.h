/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


#ifndef COLUMNAR_TEST_FIXTURES_CONFIGURATION_H
#define COLUMNAR_TEST_FIXTURES_CONFIGURATION_H

#include <chrono>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace asg
{
  class AsgTool;
}

namespace columnar
{
  namespace TestUtils
  {
    /// @brief a struct holding user configuration for the PHYSLITE tests
    ///
    /// Eventually I can hopefully make this configurable at runtime,
    /// but for now this should at least allow me to share the settings
    /// between different files, so that they don't need to be all in
    /// the same file.

    struct UserConfiguration final
    {
      // the target time to run a given tool
      std::chrono::seconds targetTime = std::chrono::seconds(5);

      // the number of events per batch in columnar mode
      unsigned int batchSize = 1000;

      // whether to run the tool a second time to get a "warm" cache measurement
      bool runToolTwice = false;

      // whether to skip all shallow copies in xAOD array mode
      bool skipShallowCopies = false;

      /// whether to measure non-retrieval for empty containers
      bool measureNonAccessForEmpty = false;
      
      /// whether to use rntuple file as input
      bool isrntuple = false;

      /// @brief the input file to read
      ///
      /// If empty, the default `ASG_TEST_FILE_*` environment variable
      /// for the chosen input format is used.  Environment variables
      /// in the name (`$VAR`, `${VAR}`) are expanded.
      std::string inputFile;

      /// @brief the directory to write the tool output n-tuples to
      ///
      /// If empty (the default), no output is written.  Otherwise each
      /// test writes the columns listed in @ref
      /// TestDefinition::outputColumns for all events of the first pass
      /// through the input file into an RNTuple, so that the output of
      /// the different columnar modes can be compared.  Tests that
      /// don't set any output columns fail if this is set.  Environment
      /// variables in the name are expanded.
      std::string outputNtupleDir;

      /// @brief the directory to write the performance data to
      ///
      /// If empty (the default), no performance data is written.
      /// Otherwise each test writes the raw performance data it
      /// collected (the numbers in the printed benchmark tables, at
      /// full precision) into a JSON file, so that it can be processed
      /// without parsing the log output.  Environment variables in the
      /// name are expanded.
      std::string perfDataDir;

      /// @brief get the name of the input file to read
      ///
      /// This is @ref inputFile if set (with environment variables
      /// expanded), otherwise the content of the default
      /// `ASG_TEST_FILE_*` environment variable for the chosen input
      /// format.  Throws if neither is available.
      std::string getInputFileName () const;

      /// @brief get the name of the output n-tuple file for the
      /// current test, or an empty string if no output is configured
      ///
      /// The file is placed in @ref outputNtupleDir (which gets
      /// created if needed), and named after the current gtest test and
      /// the given mode tag (e.g. `_xaod` or `_array`).
      std::string getOutputNtupleFileName (const std::string& modeTag) const;

      /// @brief get the name of the performance data file for the
      /// current test, or an empty string if none is configured
      ///
      /// The file is placed in @ref perfDataDir (which gets created if
      /// needed), and named after the current gtest test and the given
      /// mode tag (e.g. `_xaod` or `_array`).
      std::string getPerfDataFileName (const std::string& modeTag) const;

      /// @brief load configuration overrides from a JSON file
      ///
      /// Only fields present in the JSON are overridden; others keep
      /// their defaults.
      void loadFromFile (const std::string& filename);

      /// @brief create a UserConfiguration, loading from the file
      /// pointed to by the COLUMNAR_TEST_CONFIG environment variable
      ///
      /// If the environment variable is not set, returns defaults.
      /// If it is set but the file does not exist, throws an error.
      static UserConfiguration fromEnvironment ();
    };



    class IXAODToolCaller;

    /// @brief the general configuration for a single test
    /// @brief the value of a column in @ref TestDefinition::fixedColumns
    ///
    /// The alternative has to be the type of the column, e.g. a column
    /// of `std::uint16_t` needs the value spelled as
    /// `std::uint16_t (xAOD::Type::Muon)`.
    using FixedColumnValue = std::variant<float, char, std::uint16_t, std::uint32_t, std::uint64_t>;

    struct TestDefinition final
    {
      /// @brief the tool being tested
      asg::AsgTool *tool = nullptr;

      /// @brief the name identifier for the test
      std::string name = {};

      /// @brief the callback for calling the tool in xAOD mode
      IXAODToolCaller *xAODToolCaller = nullptr;

      /// @brief the container name remappings to apply
      ///
      /// This is also used to set the names when the container is
      /// referenced in links (see `IColumnarTool::setLinkTargetName`).
      /// For our tests this ought to always be the same, as we directly
      /// use the names from the input file.
      std::vector<std::pair<std::string,std::string>> containerRenames = {};

      /// @brief the systematic variation to apply (empty for nominal)
      std::string sysName = {};

      /// @brief the MET output term names (if empty, MET output columns are omitted)
      std::vector<std::string> metTermNames = {};

      /// @brief columns not in the input file, filled with a fixed value
      ///
      /// The key is `<container>.<column>`, with the container name
      /// after the renames, i.e. as in the input file.  Per-object
      /// columns get the value for every object, per-event columns
      /// once per event.  This is only used in array mode, in xAOD mode
      /// the objects provide these columns themselves.  Columns no tool
      /// requests are ignored, so a common set can be used for several
      /// tools.  It is an error to give a column that is in the input
      /// file, or to give it a value of a different type than the tool
      /// expects.
      std::map<std::string,FixedColumnValue> fixedColumns = {};

      /// @brief skip the repeat call even when runToolTwice is enabled
      bool noRepeatCall = false;

      /// @brief the tool output columns to write to the output n-tuple
      ///
      /// Each entry has the form `<container>.<decoration>`, with the
      /// container name as it is in the input file and the decoration
      /// name as it is in xAOD mode (i.e. `replacesColumn` if the
      /// column sets it).  In xAOD mode the decoration is read from the
      /// shallow copy recorded under `<container>Call`.  This only has
      /// an effect if @ref UserConfiguration::outputNtupleDir is set.
      std::vector<std::string> outputColumns = {};
    };

    /// @brief the name of the currently running gtest test, as
    /// `<Suite>.<Test>` (or `unknown` outside of a test)
    std::string currentTestName ();

    /// @brief the RNTuple field name for an entry in @ref
    /// TestDefinition::outputColumns
    std::string outputFieldName (const std::string& outputColumn);

    /// @brief the name of the RNTuple holding the tool output
    inline constexpr const char *outputNtupleName = "tooloutput";
  }
}

#endif
