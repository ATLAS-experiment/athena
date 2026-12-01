/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef POOLSVC_DATABASEHANDLER_H
#define POOLSVC_DATABASEHANDLER_H

#include "GaudiKernel/IFileMgr.h"
#include "GaudiKernel/ToolHandle.h"
#include "DataModelRoot/RootType.h"
#include "StorageSvc/FileDescriptor.h"

#include <vector>
#include <set>
#include <string>
#include <utility>

class IStorageTool;
class Guid;
class Token;
class Container;

/** @class Database
 *
 * Database is a class taking care of the micro-connections
 * and the micro transactions for a given database.
 * It also gives access to the underlying containers.
 */

class Database final {
public:
  /// Constructor. Connects to the database
  Database( const ToolHandle<IStorageTool>& storageTool,
            long technology,
            const std::string& fid,
            const std::string& pfn,
            Io::IoFlag accessmode );

  /// Destructor. Disconnects from the database
  ~Database();

  /// Commits the transaction
  bool commitTransaction();

  /// Commits and holds the transaction
  bool commitAndHoldTransaction();

  /// Disconnects the transaction
  bool disconnectTransaction();

  /// Gives the list of containers
  std::vector< std::string > containers();

  /// Returns a container handle
  Container* container( const std::string& containerName );

  /// Returns the physical file name
  const std::string& pfn() const;

  /// Returns the file identifier
  const std::string& fid() const;

  /// Returns the technology identifier
  long technology() const;

  /// Returns the access mode
  Io::IoFlag accessMode() const;

  // expose FileDescriptor object for the technology specific DB implementation
  FileDescriptor& fileDescriptor() { return m_fileDescriptor; }

  /// Writes an object and returns a token
  Token* writeObject( const std::string& containerName,
                      long minorTechnology,
                      const void* object,
                      const RootType& type );

  /// Reads an object given a token
  void* readObject( const Token& token, void* object = 0 );

  /// Returns an attribute
  bool attributeOfType( const std::string& attributeName,
                        void* data,
                        const std::type_info& typeInfo,
                        const std::string& option );

  /// Sets an attrtibute
  bool setAttributeOfType( const std::string& attributeName,
                           const void* data,
                           const std::type_info& typeInfo,
                           const std::string& option );

private:
  /// IStorageTool reference
  ToolHandle<IStorageTool>  m_storageTool;
  /// File descriptor for this database
  FileDescriptor            m_fileDescriptor;
  /// Technology identifier
  long                      m_technology;
  /// Current access mode
  Io::IoFlag                m_accessMode;
};

#endif
