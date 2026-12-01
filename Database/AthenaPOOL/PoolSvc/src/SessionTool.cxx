/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "SessionTool.h"
#include "Database.h"

#include "PoolSvc/FileCatalogUtils.h"

#include "StorageSvc/IStorageTool.h"
#include "StorageSvc/DbConnection.h"
#include "StorageSvc/DbDatabase.h"
#include "StorageSvc/DbOption.h"
#include "StorageSvc/DbType.h"

#include "PersistentDataModel/Token.h"
#include "PersistentDataModel/Placement.h"

SessionTool::SessionTool(const std::string& type,
                         const std::string& name,
                         const IInterface* parent)
  : AthAlgTool(type, name, parent),
        m_catalog(nullptr),
        m_ageLimit(-1),
        m_transactionType(Io::INVALID) {
}

void SessionTool::setupFC( Gaudi::IFileCatalog& fileCatalog, int ageLimit ) {
  m_catalog = &fileCatalog;
  m_ageLimit = ageLimit;
}

SessionTool::~SessionTool() {
  closeSession();
}

void SessionTool::closeSession() {
  // order is important
  disconnectAll();
  m_transactionType = Io::INVALID;
  m_dbStorageMap.clear();
}

StatusCode SessionTool::finalize() {
  closeSession();
  return AthAlgTool::finalize();
}

void* SessionTool::readObject( const Token& token, void* object ) {
  if( m_transactionType != Io::READ ) {
    return 0;
  }
  Database* dbH = connectForRead( "FID:" + token.dbID().toString(), token.technology() );
  if (dbH) {
    return dbH->readObject( token, object );
  }
  return 0;
}

Database* SessionTool::connectForRead( const std::string& fileName , long tech ) {
  Database* dbH = 0;
  if (fileName.starts_with("LFN:")) {
    dbH = lookupByLFN(fileName.substr(4));
  } else if (fileName.starts_with("FID:")) {
    dbH = lookupByFID(fileName.substr(4));
    if (!dbH) { // Connect new FID
      std::string pfn;
      std::string technology;
      FileCatalogUtils::getFirstPFN( fileCatalog(), fileName.substr(4), pfn, technology );
      if ( pfn.empty() ) {
        return 0;
      }
      dbH = connect( tech, openMode(), fileName.substr(4), pfn );
    }
  } else {
    const std::string pfn = fileName.starts_with("PFN:") ? fileName.substr(4) : fileName;
    dbH = lookupByPFN(pfn);
    if (!dbH) { // Connect new PFN
      std::string fid;
      std::string technology;
      FileCatalogUtils::lookupFileByPFN( fileCatalog(), pfn.substr(0, pfn.find('?')), fid, technology );
      if ( fid.empty() ) { // Not in catalog
        fid = fidForPfn( tech, pfn );
      }
      dbH = connect( tech, openMode(), fid, pfn );
    }
  }
  return dbH;
}

Token* SessionTool::registerForWrite( const Placement& place,
                                      const void* object,
                                      const RootType& type ) {
  if( m_transactionType != Io::WRITE && m_transactionType != Io::APPEND ) {
    return 0;
  }
  Database* dbH = connectForWrite( place.fileName(), place.technology() );
  if (dbH) {
    return dbH->writeObject( place.containerName(), place.technology(), object, type );
  }
  return 0;
}

Database* SessionTool::connectForWrite( const std::string& fileName , long tech ) {
  Database* dbH = 0;
  if (fileName.starts_with("LFN:")) {
    dbH = lookupByLFN(fileName.substr(4));
  } else if (fileName.starts_with("FID:")) {
    dbH = lookupByFID(fileName.substr(4));
  } else {
    const std::string pfn = fileName.starts_with("PFN:") ? fileName.substr(4) : fileName;
    dbH = lookupByPFN(pfn);
    if (!dbH) { // Connect new PFN
      std::string fid;
      std::string technology;
      const std::string& pfn = fileName.substr(0, fileName.find('?'));
      FileCatalogUtils::lookupFileByPFN( fileCatalog(), pfn, fid, technology );
      if (fid.empty()) {
        DbType dbType( tech );
        DbType dbTypeMajor( dbType.majorType() );
        FileCatalogUtils::registerPFN( fileCatalog(), pfn, dbTypeMajor.storageName(), fid );
      }
      if ( fid.empty() ) {
        return 0;
      }
      dbH = connect( tech, openMode(), fid, fileName );
    }
  }
  return dbH;
}

void SessionTool::registerDatabase( Database* dbH, const std::string& lfn ) {
  std::set< Database* >::iterator iDatabase = m_databases.find( dbH );
  if ( iDatabase == m_databases.end() ) {
    iDatabase = m_databases.insert( dbH ).first;
    m_fidToDb.insert( std::make_pair( dbH->fid(), dbH ) );
    m_pfnToDb.insert( std::make_pair( dbH->pfn(), dbH ) );
    m_fidToLfns.insert( std::make_pair( dbH->fid(), std::set< std::string >() ) );
  }
  if ( ! lfn.empty() ) {
    m_fidToLfns.find( dbH->fid() )->second.insert( lfn );
    m_lfnToDb.insert( std::make_pair( lfn, *iDatabase ) );
  }
}

void SessionTool::deregisterDatabase( Database* dbH ) {
  m_fidToDb.erase( dbH->fid() );
  m_pfnToDb.erase( dbH->pfn() );
  std::map< std::string, std::set< std::string > >::iterator iLfnSet = m_fidToLfns.find( dbH->fid() );
  if ( iLfnSet != m_fidToLfns.end() ) {
    for ( std::set< std::string >::iterator iLfn = iLfnSet->second.begin(); iLfn != iLfnSet->second.end(); ++iLfn ) {
      m_lfnToDb.erase( *iLfn );
    }
    m_fidToLfns.erase( iLfnSet );
  }
}

Database* SessionTool::lookupByFID( const std::string& fid ) {
  std::map< std::string, Database* >::iterator idb = m_fidToDb.find( fid );
  return idb == m_fidToDb.end() ? 0 : idb->second;
}

Database* SessionTool::lookupByPFN( const std::string& pfn ) {
  std::map< std::string, Database* >::iterator idb = m_pfnToDb.find( pfn );
  return idb == m_pfnToDb.end() ? 0 : idb->second;
}

Database* SessionTool::lookupByLFN( const std::string& lfn ) {
  std::map< std::string, Database* >::iterator idb = m_lfnToDb.find( lfn );
  return idb == m_lfnToDb.end() ? 0 : idb->second;
}

bool SessionTool::disconnectAll() {
  bool ret = true;
  for ( auto dbH : m_databases ) {
    deregisterDatabase( dbH );
    delete dbH;
  }
  m_databases.clear();
  return ret;
}

bool SessionTool::startTransaction( Io::IoFlag type ) {
  if( m_transactionType != Io::INVALID ) return false;
  m_transactionType = type;
  return true;
}

bool SessionTool::commit() {
  if( m_transactionType != Io::INVALID ) {
    bool OK = true;
    for( auto db : m_databases ) {
      bool bCommit = db->commitTransaction(); // This has to be replaced with a two phase commit
      if ( ! bCommit ) {
        ATH_MSG_ERROR("Could not commit the transaction for the database with:" << endmsg
                      << "FID = " << db->fid() << endmsg   << "PFN = " << db->pfn() );
      }
      OK = OK && bCommit;
    }
    m_transactionType = Io::INVALID;
    return OK;
  }
  return false;
}

bool SessionTool::commitAndHold() {
  if( m_transactionType != Io::INVALID ) {
    bool OK = true;
    for( auto db : m_databases ) {
      bool bCommit = db->commitAndHoldTransaction(); // This has to be replaced with a two phase commit
      if ( ! bCommit ) {
        ATH_MSG_ERROR("Could not commit and hold the transaction for the database with:" << endmsg
            << "FID = " << db->fid() << endmsg  << "PFN = " << db->pfn() );
      }
      OK = OK && bCommit;
    }
    return OK;
  }
  return false;
}

Gaudi::IFileCatalog& SessionTool::fileCatalog() {
  return *m_catalog;
}

ToolHandle<IStorageTool>& SessionTool::storageTool( long technology ) {
  DbType dbType( technology );
  long majorType = dbType.majorType();
  auto mapEntry = m_dbStorageMap.find( majorType );
  if ( mapEntry != m_dbStorageMap.end() ) {
    return (mapEntry->second);
  }
  ToolHandle<IStorageTool> storageTool = ToolHandle<IStorageTool>("DbStorageTool/StorageTool"/*storageName()*/, this);
  if( !storageTool.retrieve().isSuccess()
      || !storageTool->startSession(openMode(), technology, m_ageLimit).isSuccess() ) {
    throw std::runtime_error( "PoolSvc could not initialize StorageTool " + storageTool.name() );
  }
  m_dbStorageMap.insert( std::make_pair( majorType, storageTool ) );
  mapEntry = m_dbStorageMap.find( majorType );
  return (mapEntry->second);
}

Database* SessionTool::connect( long technology,
                                Io::IoFlag mode,
                                const std::string& fid,
                                const std::string& pfn ) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool( technology );
  Database* dbH = 0;
  try {
    dbH = new Database( storageTool, technology, fid, pfn, mode );
  } catch( const std::runtime_error& /* error */) {
    delete dbH;
    return nullptr;
  }
  registerDatabase( dbH );
  return dbH;
}

void SessionTool::disconnect( Database* dbH ) {
  deregisterDatabase( dbH );
  m_databases.erase( dbH );
  delete dbH;
  return;
}

std::string SessionTool::fidForPfn( long technology, const std::string& pfn ) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool( technology );
  std::string fid = "";
  FileDescriptor fd( pfn, pfn );
  // this is only a temporary FID so use a special pattern to make that clear
  fd.setFID( fd.FID().substr(0,24) + "0FF0FF0FF0FF" );
  if ( storageTool->connect(Io::READ, fd).isSuccess() ) {
    DbDatabase dbH( fd.dbc()->handle() );
    if ( ! dbH.param( "FID", fid ).isSuccess() ) fid = "";
    storageTool->disconnect( fd ).ignore();
  }
  return fid;
}

bool SessionTool::attributeOfType( long technology,
                                   const std::string& attributeName,
                                   void* data,
                                   const std::type_info& typeInfo,
                                   const std::string& option ) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool( technology );
  DbOption domainOption( attributeName, option );
  if( !storageTool->getDomainOption(domainOption).isSuccess() ) return false;
  return domainOption.i_getValue(typeInfo, data).isSuccess();
}

bool SessionTool::setAttributeOfType( long technology,
                                      const std::string& attributeName,
                                      const void* data,
                                      const std::type_info& typeInfo,
                                      const std::string& option ) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool( technology );
  DbOption domainOption( attributeName, option );
  if( !domainOption.i_setValue( typeInfo, const_cast<void*>( data ) ).isSuccess() ) return false;
  return storageTool->setDomainOption(domainOption).isSuccess();
}
