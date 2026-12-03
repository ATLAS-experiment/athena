/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack

#ifndef COLUMNAR_TEST_FIXTURES_PERFORMANCE_DATA_H
#define COLUMNAR_TEST_FIXTURES_PERFORMANCE_DATA_H

#include <optional>
#include <string>

namespace columnar
{
  namespace TestUtils
  {
    /// the performance data for reading a single branch/column
    struct BranchPerfData final
    {
      std::string name;
      std::optional<float> timeRead;
      std::optional<float> timeReadAgain;
      std::optional<float> timeUnpack;
      std::optional<float> timeShallowCopy;
      std::optional<float> timeShallowRegister;
      std::optional<float> entrySize;
      std::optional<float> uncompressedSize;
      std::optional<unsigned> numBaskets;
      std::optional<unsigned> entries;
      std::optional<unsigned> nullEntries;
    };

    /// the performance data for running a single tool
    struct ToolPerfData final
    {
      std::string name;
      std::optional<float> timeGetEntry;
      std::optional<float> timeRetrieve;
      std::optional<float> timeCopyRecord;
      std::optional<float> timeCheck;
      std::optional<float> timeCall;
      std::optional<float> timeCall2;
      std::optional<float> timeClear;
      std::optional<float> timeEmptyClear;
    };

    /// @brief make a markdown table delimiter row matching the given
    /// header row
    ///
    /// Every character other than `|` gets replaced by `-`, so the
    /// delimiter has the same layout as the header in the terminal.  If
    /// `rightAlign` is set, all columns but the first end in `:`, so
    /// that markdown renderers right-align the numbers in them.  Without
    /// it this can also serve as a divider row inside the table.
    inline std::string markdownTableDelimiter (const std::string& header, bool rightAlign = true)
    {
      std::string result = header;
      unsigned pipeCount = 0;
      for (std::size_t i = 0; i < result.size(); ++i)
      {
        if (result[i] == '|')
        {
          if (rightAlign && pipeCount >= 2 && i > 0 && result[i-1] == '-')
            result[i-1] = ':';
          ++ pipeCount;
        } else
          result[i] = '-';
      }
      return result;
    }
  }
}

#endif
