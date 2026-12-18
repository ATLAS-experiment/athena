/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef STOREGATE_VARHANDLEKEYARRAYPROPERTY
#define STOREGATE_VARHANDLEKEYARRAYPROPERTY 1

/**
 * @file StoreGate/VarHandleKeyArrayProperty.h
 * @author C. Leggett
 * @date Updated: Jun 17, 2016
 * @brief class to handle Properties for  VarHandleKeyArray
 */

#include "StoreGate/VarHandleKeyArray.h"
#include "StoreGate/ReadHandleKeyArray.h"
#include "StoreGate/WriteHandleKeyArray.h"
#include "Gaudi/Property.h"
#include <iostream>
#include <string_view>
#include <type_traits>

namespace Gaudi {
  namespace Parsers {
    namespace detail {
      /**
       * Implementation of property parsing for @c SG::VarHandleKey
       * derivatives; called from the constrained @c parse template below.
       */
      StatusCode parse(SG::VarHandleKeyArray& v, std::string_view s);
    }

    /**
     * @brief Gaudi function used to initialize a property from a string.
     *
     * Constrained template so that it matches @c SG::VarHandleKeyArray
     * derivatives exactly and the correct overload can be found by
     * Gaudi::Parsers::parse.
     */
    template <class T> requires std::is_base_of_v<SG::VarHandleKeyArray, T>
    StatusCode parse(T& v, std::string_view s) {
      return detail::parse(static_cast<SG::VarHandleKeyArray&>(v), s);
    }
  }
  
  namespace Utils {
    std::ostream& toStream(const SG::VarHandleKeyArray& v, std::ostream& o);    
  }
}

namespace SG {

  class VarHandleKeyArrayProperty
    : public ::PropertyWithHandlers <>
  {
  public:
 
    VarHandleKeyArrayProperty( const std::string& name, 
                               SG::VarHandleKeyArray& ref );
 
    VarHandleKeyArrayProperty& operator=( const SG::VarHandleKeyArray& value );
 
    VarHandleKeyArrayProperty* clone() const override;
 
    bool load( Gaudi::Details::PropertyBase& destination ) const override;
 
    bool assign( const Gaudi::Details::PropertyBase& source ) override;
 
    std::string toString() const override;
 
    void toStream(std::ostream& out) const override;
 
    StatusCode fromString(const std::string& s) override;
 
    const SG::VarHandleKeyArray& value() const;
 
    bool setValue( const SG::VarHandleKeyArray& value );
 
 
  private:
    /** Pointer to the real property. Reference would be better, 
     *  but Reflex does not support references yet
     */
    SG::VarHandleKeyArray* m_pValue;
  };


} // namespace SG

namespace Gaudi {
template<>
  class Property<SG::VarHandleKeyArray&> : public SG::VarHandleKeyArrayProperty
{
public:
    Property(const std::string& name, SG::VarHandleKeyArray& value) : 
    SG::VarHandleKeyArrayProperty(name, value) {}
    virtual ~Property() {}
};

template<typename T>
  class Property<SG::ReadHandleKeyArray<T>&> : public SG::VarHandleKeyArrayProperty
{
public:
    Property(const std::string& name, SG::ReadHandleKeyArray<T>& value) : 
    SG::VarHandleKeyArrayProperty(name, value) {}
    virtual ~Property() {}
};

template<typename T>
  class Property<SG::WriteHandleKeyArray<T>&> : public SG::VarHandleKeyArrayProperty
{
public:
    Property(const std::string& name, SG::WriteHandleKeyArray<T>& value) : 
    SG::VarHandleKeyArrayProperty(name, value) {}
    virtual ~Property() {}
};

}




#endif
