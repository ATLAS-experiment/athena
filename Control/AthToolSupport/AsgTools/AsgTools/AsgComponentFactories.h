/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/// @author Nils Krumnack

#ifndef ASG_TOOLS__ASG_COMPONENT_FACTORIES_H
#define ASG_TOOLS__ASG_COMPONENT_FACTORIES_H

#include <AsgMessaging/StatusCode.h>
#include <AsgTools/MessageCheckAsgTools.h>
#include <functional>
#include <memory>

namespace EL
{
  class AnaAlgorithm;
  class AnaReentrantAlgorithm;
  namespace Detail
  {
    class Module;
  }
}

namespace asg
{
  class AsgComponent;
  class AsgService;
  class AsgTool;

#ifdef XAOD_STANDALONE

  /// @brief register a factory for the given tool type
  ///
  /// The component type is the base type of the component ("AnaAlgorithm",
  /// "AnaReentrantAlgorithm", "AsgTool", "AsgService" or "ELModule").
  StatusCode registerComponentFactory (const std::string& componentType, const std::string& type, const std::function<std::unique_ptr<AsgComponent>(const std::string& name)>& factory);

  /// @brief get the factory for the given tool type (or null if none exists)
  const std::function<std::unique_ptr<AsgComponent>(const std::string& name)> *getComponentFactory (const std::string& type);

  /// @brief get the component type of the given type (or an empty string
  /// if the type is not known)
  ///
  /// This comes from the component factory maps, without loading the
  /// module of the type. This allows python configuration code to know
  /// the component type without a dictionary for it.
  std::string getComponentType (const std::string& type);


  /// @brief simple helpers to register factories via templates
  ///
  /// There is one for each component type, as they can differ in their constructor.
  ///
  /// @{
  template<typename T> StatusCode registerToolFactory (const std::string& type)
  {
    return registerComponentFactory ("AsgTool", type, [] (const std::string& name) -> std::unique_ptr<AsgComponent> { return std::make_unique<T> (name); });
  }
  template<typename T> StatusCode registerServiceFactory (const std::string& type)
  {
    return registerComponentFactory ("AsgService", type, [] (const std::string& name) -> std::unique_ptr<AsgComponent> { return std::make_unique<T> (name, nullptr); });
  }
  template<typename T> StatusCode registerAlgorithmFactory (const std::string& type)
  {
    return registerComponentFactory (std::is_base_of_v<EL::AnaReentrantAlgorithm,T> ? "AnaReentrantAlgorithm" : "AnaAlgorithm",
                                     type, [] (const std::string& name) -> std::unique_ptr<AsgComponent> { return std::make_unique<T> (name, nullptr); });
  }
  template<typename T> StatusCode registerELModuleFactory (const std::string& type)
  {
    return registerComponentFactory ("ELModule", type, [] (const std::string& name) -> std::unique_ptr<AsgComponent> { return std::make_unique<T> (name); });
  }
  /// @}

  /// more generic versions of factory registration
  /// @{
  template<typename T> requires std::is_base_of_v<AsgTool,T>
  StatusCode registerGenericComponentFactory (const std::string& type)
  {
    return registerToolFactory<T> (type);
  }
  template<typename T> requires std::is_base_of_v<EL::AnaAlgorithm,T> || std::is_base_of_v<EL::AnaReentrantAlgorithm,T>
  StatusCode registerGenericComponentFactory (const std::string& type)
  {
    return registerAlgorithmFactory<T> (type);
  }
  template<typename T> requires std::is_base_of_v<AsgService,T>
  StatusCode registerGenericComponentFactory (const std::string& type)
  {
    return registerServiceFactory<T> (type);
  }
  template<typename T> requires std::is_base_of_v<EL::Detail::Module,T>
  StatusCode registerGenericComponentFactory (const std::string& type)
  {
    return registerELModuleFactory<T> (type);
  }
  /// @}

  /// @brief a helper class to automatically register a component factory
  ///
  /// This is mostly useful to match the Gaudi/Athena convention with
  /// the `DECLARE_COMPONENT` macro.
  template<typename T> class AutoRegisterComponentFactory final
  {
  public:
    AutoRegisterComponentFactory (const std::string& name)
    {
      using namespace asg::msgComponentConfig;
      if (!asg::registerGenericComponentFactory<T>(name).isSuccess())
      {
        ANA_MSG_FATAL("Failed to register component factory for " << name);
        std::terminate();
      } else
      {
        ANA_MSG_DEBUG("Registered component factory for " << name);
      }
    }
  };
  #define DECLARE_COMPONENT_JOIN(x,y) DECLARE_COMPONENT_JOIN2(x,y)
  #define DECLARE_COMPONENT_JOIN2(x,y) x ## y
  #define DECLARE_COMPONENT_IMP(TYPE) \
    namespace { \
      asg::AutoRegisterComponentFactory<TYPE> DECLARE_COMPONENT_JOIN(autoRegisterComponent,__LINE__) (#TYPE); \
    }
  #define DECLARE_COMPONENT(TYPE) DECLARE_COMPONENT_IMP(TYPE)

  /// @brief get the list of loaded component factory types, with their
  /// component types
  std::vector<std::pair<std::string,std::string>> getLoadedComponentFactoryTypes ();

  /// @brief load a component factory module, optionally specifying the module path name
  void loadComponentFactoryModule (const std::string& moduleName, const std::string& modulePath = "");

  /// @brief load a component factory map from the given path
  void loadComponentFactoryMap (const std::string& path);

#endif
}

#endif
