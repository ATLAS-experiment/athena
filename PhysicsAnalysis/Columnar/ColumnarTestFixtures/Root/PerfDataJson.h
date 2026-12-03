/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


#ifndef COLUMNAR_TEST_FIXTURES_PERF_DATA_JSON_H
#define COLUMNAR_TEST_FIXTURES_PERF_DATA_JSON_H

// This is a private header of the package, since nlohmann_json is only
// a private dependency of ColumnarTestFixturesLib.

#include <nlohmann/json.hpp>

#include <optional>
#include <string>

namespace columnar
{
  namespace TestUtils
  {
    struct BranchPerfData;
    struct ToolPerfData;
    struct UserConfiguration;

    /// @brief convert a float to a JSON number
    ///
    /// This avoids the spurious digits a plain float to double
    /// conversion would show in the JSON output.
    nlohmann::json jsonFloat (float value);

    /// @brief set `json[key]` to the given value, if it has one
    void setOptional (nlohmann::json& json, const std::string& key, const std::optional<float>& value);
    void setOptional (nlohmann::json& json, const std::string& key, const std::optional<unsigned>& value);

    /// @brief the JSON representation of the performance data, leaving
    /// out values that are not set
    nlohmann::json toJson (const BranchPerfData& data);
    nlohmann::json toJson (const ToolPerfData& data);

    /// @brief make the performance data JSON for the current test,
    /// filled with the test name, the given mode and the configuration
    nlohmann::json makePerfDataJson (const UserConfiguration& userConfiguration, const std::string& mode);

    /// @brief write the performance data JSON made with @ref
    /// makePerfDataJson, if @ref UserConfiguration::perfDataDir is set
    void writePerfDataJson (const UserConfiguration& userConfiguration, const nlohmann::json& json);
  }
}

#endif
