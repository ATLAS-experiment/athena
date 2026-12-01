/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "Database.h"
#include "Container.h"
#include "PersistentDataModel/Token.h"
#include "StorageSvc/IStorageTool.h"
#include "StorageSvc/DbDatabase.h"
#include "StorageSvc/DbOption.h"
#include "StorageSvc/DbConnection.h"

#include <exception>
#include <memory>

Database::Database( const ToolHandle<IStorageTool>& storageTool,
                    long technology,
                    const std::string& fid,
                    const std::string& pfn,
                    Io::IoFlag accessmode ) :
        m_storageTool( storageTool ),
        m_fileDescriptor( fid, pfn ),
        m_technology( technology ),
        m_accessMode( accessmode ) {
   if ( ! m_storageTool->connect( m_accessMode, m_fileDescriptor ).isSuccess() ) {
      throw std::runtime_error( "Could not connect to the database (APR: \" Database::Database \" from \" PersistencySvc \")" );
   }
}

//An exception of type GaudiException may be thrown
//coverity[UNCAUGHT_EXCEPT]
Database::~Database() {
   Io::IoFlag mode = Io::INVALID;
   if( m_storageTool->openMode(m_fileDescriptor, mode).isSuccess() ) {
      m_storageTool->disconnect( m_fileDescriptor ).ignore();
   }
}

bool Database::commitTransaction() {
   return m_storageTool->endTransaction( m_fileDescriptor, Transaction::TRANSACT_COMMIT ).isSuccess() &&
          m_storageTool->endTransaction( m_fileDescriptor, Transaction::TRANSACT_FLUSH ).isSuccess();
}

bool Database::commitAndHoldTransaction() {
   return m_storageTool->endTransaction( m_fileDescriptor, Transaction::TRANSACT_COMMIT ).isSuccess();
}

bool Database::disconnectTransaction() {
   return ( m_storageTool->disconnect( m_fileDescriptor ).isSuccess() );
}

std::vector< std::string > Database::containers() {
   std::vector< std::string > result;
   std::vector<const Token*> containerTokens;
   DbDatabase dbH( m_fileDescriptor.dbc()->handle() );
   if( !dbH.containers(containerTokens, false).isSuccess() ) {
      return result;
   }
   for ( std::vector<const Token*>::const_iterator iToken = containerTokens.begin();
         iToken != containerTokens.end(); ++iToken ) {
      result.push_back( m_storageTool->getContName(m_fileDescriptor, *(*iToken)) );
   }
   return result;
}

Container* Database::container( const std::string& containerName ) {
   // Check the existence of a given container.
   std::vector< std::string > allContainers = this->containers();
   for ( std::vector< std::string >::const_iterator iName = allContainers.begin();
         iName != allContainers.end(); ++iName ) {
      if ( *iName == containerName ) {
         return new Container( m_fileDescriptor, containerName );
      }
   }
   return 0;
}

const std::string& Database::pfn() const {
   return m_fileDescriptor.PFN();
}

const std::string& Database::fid() const {
   return m_fileDescriptor.FID();
}

long Database::technology() const {
   return m_technology;
}

Io::IoFlag Database::accessMode() const {
   return m_accessMode;
}

Token* Database::writeObject( const std::string& containerName,
                              long minorTechnology,
                              const void* object,
                              const RootType& type ) {
  Token* token = nullptr;
  if( !m_storageTool->write( m_fileDescriptor,
                           containerName,
                           minorTechnology,
                           object,
                           type,
                           token ).isSuccess() ) {
     return nullptr;
  }
  return token;
}

void* Database::readObject( const Token& token, void* object ) {
   void* result( object );
   if( !m_storageTool->read( m_fileDescriptor, token, &result ).isSuccess() ) {
      return nullptr;
   }
   return result;
}

bool Database::attributeOfType( const std::string& attributeName,
                                void* data,
                                const std::type_info& typeInfo,
                                const std::string& option ) {
   DbOption databaseOption( attributeName, option );
   DbDatabase dbH( m_fileDescriptor.dbc()->handle() );
   if( !dbH.getOption(databaseOption).isSuccess() ) return false;
   return databaseOption.i_getValue(typeInfo, data).isSuccess();
}

bool Database::setAttributeOfType( const std::string& attributeName,
                                   const void* data,
                                   const std::type_info& typeInfo,
                                   const std::string& option ) {
   DbOption databaseOption( attributeName, option );
   if( !databaseOption.i_setValue( typeInfo, const_cast<void*>( data ) ).isSuccess() ) return false;
   DbDatabase dbH( m_fileDescriptor.dbc()->handle() );
   return dbH.setOption(databaseOption).isSuccess();
}
