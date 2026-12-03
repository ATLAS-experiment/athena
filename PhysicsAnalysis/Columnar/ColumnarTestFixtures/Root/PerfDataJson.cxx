/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


//
// includes
//

#include "PerfDataJson.h"

#include <ColumnarTestFixtures/Benchmark.h>
#include <ColumnarTestFixtures/Configuration.h>
#include <ColumnarTestFixtures/PerformanceData.h>

#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

//
// method implementations
//

namespace columnar
{
  namespace TestUtils
  {
    nlohmann::json jsonFloat (float value)
    {
      // std::format gives the shortest representation that reads back
      // as the same float
      return std::stod (std::format ("{}", value));
    }

    void setOptional (nlohmann::json& json, const std::string& key, const std::optional<float>& value)
    {
      if (value)
        json[key] = jsonFloat (value.value());
    }

    void setOptional (nlohmann::json& json, const std::string& key, const std::optional<unsigned>& value)
    {
      if (value)
        json[key] = value.value();
    }

    nlohmann::json toJson (const BranchPerfData& data)
    {
      nlohmann::json result;
      result["name"] = data.name;
      setOptional (result, "timeRead", data.timeRead);
      setOptional (result, "timeReadAgain", data.timeReadAgain);
      setOptional (result, "timeUnpack", data.timeUnpack);
      setOptional (result, "timeShallowCopy", data.timeShallowCopy);
      setOptional (result, "timeShallowRegister", data.timeShallowRegister);
      setOptional (result, "entrySize", data.entrySize);
      setOptional (result, "uncompressedSize", data.uncompressedSize);
      setOptional (result, "numBaskets", data.numBaskets);
      setOptional (result, "entries", data.entries);
      setOptional (result, "nullEntries", data.nullEntries);
      return result;
    }

    nlohmann::json toJson (const ToolPerfData& data)
    {
      nlohmann::json result;
      result["name"] = data.name;
      setOptional (result, "timeGetEntry", data.timeGetEntry);
      setOptional (result, "timeRetrieve", data.timeRetrieve);
      setOptional (result, "timeCopyRecord", data.timeCopyRecord);
      setOptional (result, "timeCheck", data.timeCheck);
      setOptional (result, "timeCall", data.timeCall);
      setOptional (result, "timeCall2", data.timeCall2);
      setOptional (result, "timeClear", data.timeClear);
      setOptional (result, "timeEmptyClear", data.timeEmptyClear);
      return result;
    }

    nlohmann::json makePerfDataJson (const UserConfiguration& userConfiguration, const std::string& mode)
    {
      nlohmann::json result;
      result["test"] = currentTestName ();
      result["mode"] = mode;
      auto& config = result["config"];
      config["inputFile"] = userConfiguration.getInputFileName ();
      config["isrntuple"] = userConfiguration.isrntuple;
      config["targetTime"] = userConfiguration.targetTime.count();
      config["batchSize"] = userConfiguration.batchSize;
      config["runToolTwice"] = userConfiguration.runToolTwice;
      config["skipShallowCopies"] = userConfiguration.skipShallowCopies;
      config["measureNonAccessForEmpty"] = userConfiguration.measureNonAccessForEmpty;
      result["tickDuration"] = jsonFloat (Benchmark::getTickDuration ());
      return result;
    }

    void writePerfDataJson (const UserConfiguration& userConfiguration, const nlohmann::json& json)
    {
      const auto fileName = userConfiguration.getPerfDataFileName ("_" + json.at("mode").get<std::string>());
      if (fileName.empty())
        return;
      std::cout << "writing performance data to: " << fileName << std::endl;
      std::ofstream file (fileName);
      if (!file.is_open())
        throw std::runtime_error ("failed to open performance data file: " + fileName);
      file << json.dump (2) << std::endl;
      if (!file)
        throw std::runtime_error ("failed to write performance data file: " + fileName);
    }
  }
}
