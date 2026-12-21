/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack


//
// includes
//

#include <AsgTools/AsgComponentFactories.h>

#include <AsgTools/IAsgTool.h>
#include <AsgTools/MessageCheckAsgTools.h>
#include <TSystem.h>
#include <ranges>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <regex>
#include <sstream>
#include <tbb/concurrent_unordered_map.h>
#include <unordered_set>

//
// method implementations
//

namespace asg
{
#ifdef XAOD_STANDALONE

  namespace
  {
    struct Factory final
    {
      std::string componentType;
      std::function<std::unique_ptr<AsgComponent>(const std::string& name)> create;
    };
    tbb::concurrent_unordered_map<std::string,Factory> s_factories;
    /// type -> (module, component type), from the component factory maps
    tbb::concurrent_unordered_map<std::string,std::pair<std::string,std::string>> s_typeMap;

    struct ModuleData final
    {
      std::atomic<bool> loaded{false};
      std::mutex mutex;
    };
    tbb::concurrent_unordered_map<std::string,ModuleData> s_modules;
  }



  StatusCode registerComponentFactory (const std::string& componentType, const std::string& type, const std::function<std::unique_ptr<AsgComponent>(const std::string& name)>& factory)
  {
    using namespace msgComponentConfig;
    if (!s_factories.emplace (type, Factory{componentType, factory}).second)
    {
      ANA_MSG_ERROR ("attempt to register a factory for type " << type << " that already has a factory");
      return StatusCode::FAILURE;
    }
    return StatusCode::SUCCESS;
  }



  namespace
  {
    /// load all component factory maps in LD_LIBRARY_PATH (only once)
    void loadComponentFactoryMaps ()
    {
      using namespace msgComponentConfig;
      static std::once_flag flag;
      std::call_once (flag, [&] () {
        const char *path = gSystem->Getenv ("LD_LIBRARY_PATH");
        if (!path) return;
        std::regex pathRegex ("\\.asgcomponents$");
        for (auto&& part : std::views::split(std::string_view(path), ':'))
        {
          std::string_view p(&*part.begin(), std::ranges::distance(part));
          if (p.empty()) continue;
          std::error_code ec;
          if (!std::filesystem::exists(p, ec))
          {
            ANA_MSG_DEBUG ("skipping non-existent directory for component factory maps: " << p);
            continue;
          }
          ANA_MSG_DEBUG ("checking for component factory map in " << p);
          // find all files that end in ".asgcomponents"
          for (auto const& entry : std::filesystem::directory_iterator(p))
          {
            if (std::regex_search (entry.path().filename().string(), pathRegex))
              loadComponentFactoryMap (entry.path());
          }
        }
      });
    }
  }



  const std::function<std::unique_ptr<AsgComponent>(const std::string& name)> *getComponentFactory (const std::string& type)
  {
    using namespace msgComponentConfig;
    if (auto iter = s_factories.find (type); iter != s_factories.end())
      return &iter->second.create;
    loadComponentFactoryMaps ();
    if (auto iter = s_typeMap.find (type); iter != s_typeMap.end())
    {
      ANA_MSG_DEBUG ("loading component factory module for type " << type << " from " << iter->second.first);
      loadComponentFactoryModule (iter->second.first);
    } else
    {
      ANA_MSG_DEBUG ("no component factory module known for type " << type);
      return nullptr;
    }
    if (auto iter = s_factories.find (type); iter != s_factories.end())
      return &iter->second.create;
    else
    {
      ANA_MSG_WARNING ("no component factory found for type " << type << " even after loading its module");
      return nullptr;
    }
  }



  std::string getComponentType (const std::string& type)
  {
    loadComponentFactoryMaps ();
    auto iter = s_typeMap.find (type);
    return iter != s_typeMap.end() ? iter->second.second : "";
  }



  std::vector<std::pair<std::string,std::string>> getLoadedComponentFactoryTypes ()
  {
    using namespace msgComponentConfig;
    ANA_MSG_DEBUG ("getting component factory types");
    std::vector<std::pair<std::string,std::string>> result;
    result.reserve (s_factories.size());
    for (const auto& [type, factory] : s_factories)
      result.emplace_back (type, factory.componentType);
    std::sort (result.begin(), result.end());
    return result;
  }



  void loadComponentFactoryModule (const std::string& moduleName, const std::string& modulePath)
  {
    using namespace msgComponentConfig;
    ANA_MSG_DEBUG ("loading component factory module " << moduleName);

    auto [iter, inserted] = s_modules.emplace(std::piecewise_construct, std::forward_as_tuple(moduleName), std::forward_as_tuple());
    if (iter->second.loaded == true)
    {
      ANA_MSG_DEBUG ("component factory module " << moduleName << " already loaded");
      return;
    }
    std::scoped_lock lock(iter->second.mutex);
    if (iter->second.loaded == true)
    {
      ANA_MSG_DEBUG ("component factory module " << moduleName << " already loaded");
      return;
    }

    // Load the module and register its factories
    std::string path;
    if (!modulePath.empty())
      path = modulePath + "/" + moduleName;
    else
      path = gSystem->DynamicPathName (moduleName.c_str());
    ANA_MSG_DEBUG ("loading component factory module from " << path);
    if (gSystem->Load (path.c_str()) < 0)
    {
      ANA_MSG_FATAL ("failed to preload component factory module " << moduleName);
      std::terminate();
    }
    iter->second.loaded = true;
  }



  void loadComponentFactoryMap (const std::string& path)
  {
    using namespace msgComponentConfig;
    ANA_MSG_DEBUG ("loading component factory map from " << path);

    std::ifstream inputStream (path);
    if (!inputStream)
    {
      ANA_MSG_FATAL ("failed to open component factory map file " << path);
      std::abort();
    }
    std::unordered_set<std::string> foundModules;
    std::unordered_set<std::string> skippedModules;
    std::string line;
    while (std::getline (inputStream, line))
    {
      std::istringstream lineStream (line);
      std::string moduleName, typeName, componentType;
      if (!(lineStream >> moduleName >> typeName >> componentType))
      {
        ANA_MSG_FATAL ("invalid line in component factory map " << path << ": " << line);
        std::abort();
      }

      // If the module is already known from another component factory
      // map, we skip it. This is for a niche case in which we drop a
      // component factory map in our local version that exists in the
      // release.
      if (auto iter = s_modules.find(moduleName); iter != s_modules.end())
      {
        if (skippedModules.emplace(moduleName).second)
          ANA_MSG_DEBUG ("skipping information on " << moduleName << " from " << path << " because it has already been described in another file");
        continue;
      }
      foundModules.insert(moduleName);
      ANA_MSG_DEBUG ("registering component factory type " << typeName << " from module " << moduleName);
      auto [iter, success] = s_typeMap.emplace (typeName, std::make_pair (moduleName, componentType));
      if (!success)
      {
        if (iter->second.first != moduleName)
        {
          ANA_MSG_FATAL ("conflicting component factory module for type " << typeName
                         << ": already registered from " << iter->second.first
                         << ", but trying to register from " << moduleName);
          std::abort();
        } else
        {
          ANA_MSG_DEBUG ("component factory type " << typeName << " registered twice for module " << moduleName);
        }
      }
    }
    for (const auto& moduleName : foundModules)
      s_modules.emplace(std::piecewise_construct, std::forward_as_tuple(moduleName), std::forward_as_tuple());
  }

#endif
}
