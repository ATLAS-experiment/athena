/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack

#include <ColumnarTestFixtures/Configuration.h>

#include <TString.h>
#include <TSystem.h>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <algorithm>

#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace columnar
{
  namespace TestUtils
  {
    namespace
    {
      /// @brief the name of a per-test output file in the given
      /// directory, or an empty string if the directory is empty
      ///
      /// The directory name has its environment variables expanded and
      /// gets created if needed.
      std::string testOutputFileName (const std::string& dir, const std::string& modeTag, const std::string& extension)
      {
        if (dir.empty())
          return "";
        TString dirName = dir;
        if (gSystem->ExpandPathName (dirName))
          throw std::runtime_error ("failed to expand output directory name: " + dir);
        gSystem->mkdir (dirName.Data(), true);

        std::string testName = currentTestName ();
        std::replace (testName.begin(), testName.end(), '/', '_');
        return std::string (dirName.Data()) + "/" + testName + modeTag + extension;
      }
    }



    void UserConfiguration ::
    loadFromFile (const std::string& filename)
    {
      std::ifstream file (filename);
      if (!file.is_open())
        throw std::runtime_error ("failed to open configuration file: " + filename);

      auto json = nlohmann::json::parse (file);

      if (json.contains ("targetTime"))
        targetTime = std::chrono::seconds (json["targetTime"].get<int>());
      if (json.contains ("batchSize"))
        batchSize = json["batchSize"].get<unsigned int>();
      if (json.contains ("runToolTwice"))
        runToolTwice = json["runToolTwice"].get<bool>();
      if (json.contains ("skipShallowCopies"))
        skipShallowCopies = json["skipShallowCopies"].get<bool>();
      if (json.contains ("measureNonAccessForEmpty"))
        measureNonAccessForEmpty = json["measureNonAccessForEmpty"].get<bool>();
      if (json.contains("isrntuple"))
        isrntuple = json["isrntuple"].get<bool>();
      if (json.contains ("inputFile"))
        inputFile = json["inputFile"].get<std::string>();
      if (json.contains ("outputNtupleDir"))
        outputNtupleDir = json["outputNtupleDir"].get<std::string>();
      if (json.contains ("perfDataDir"))
        perfDataDir = json["perfDataDir"].get<std::string>();
    }

    std::string UserConfiguration ::
    getInputFileName () const
    {
      if (!inputFile.empty())
      {
        TString fileName = inputFile;
        if (gSystem->ExpandPathName (fileName))
          throw std::runtime_error ("failed to expand input file name: " + inputFile);
        return fileName.Data();
      }
      const std::string defaultEnvVar = isrntuple ? "ASG_TEST_FILE_RNTUPLE_LITE_MC" : "ASG_TEST_FILE_LITE_RUN3_MC";
      const char *fileName = std::getenv (defaultEnvVar.c_str());
      if (fileName == nullptr)
        throw std::runtime_error ("missing " + defaultEnvVar + " (alternatively set \"inputFile\" in the COLUMNAR_TEST_CONFIG file)");
      return fileName;
    }

    std::string UserConfiguration ::
    getOutputNtupleFileName (const std::string& modeTag) const
    {
      return testOutputFileName (outputNtupleDir, modeTag, ".root");
    }

    std::string UserConfiguration ::
    getPerfDataFileName (const std::string& modeTag) const
    {
      return testOutputFileName (perfDataDir, modeTag, ".json");
    }

    std::string currentTestName ()
    {
      std::string testName = "unknown";
      if (const auto *testInfo = ::testing::UnitTest::GetInstance()->current_test_info())
        testName = std::string (testInfo->test_suite_name()) + "." + testInfo->name();
      return testName;
    }

    std::string outputFieldName (const std::string& outputColumn)
    {
      std::string result = outputColumn;
      std::replace (result.begin(), result.end(), '.', '_');
      return result;
    }

    UserConfiguration UserConfiguration :: fromEnvironment ()
    {
      UserConfiguration config;
      const char *envPath = std::getenv ("COLUMNAR_TEST_CONFIG");
      if (envPath != nullptr && envPath[0] != '\0')
        config.loadFromFile (envPath);
      return config;
    }
  }
}