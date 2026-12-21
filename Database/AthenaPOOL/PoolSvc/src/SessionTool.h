/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef POOLSVC_SESSIONTOOL_H
#define POOLSVC_SESSIONTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "DataModelRoot/RootType.h"
#include "GaudiKernel/IFileMgr.h"
#include "GaudiKernel/ToolHandle.h"

#include <map>
#include <memory>
#include <set>
#include <string>

namespace Gaudi { class IFileCatalog; }

class FileDescriptor;
class IStorageTool;
class Placement;
class Token;

/** @class SessionTool
 */
class SessionTool : virtual public AthAlgTool {
public:
  /// Constructors
  explicit SessionTool(const std::string& type, const std::string& name, const IInterface* parent);

  /// Destructor
  virtual ~SessionTool();

  virtual void setupFC(Gaudi::IFileCatalog& fileCatalog, int ageLimit = -1);
  virtual void setupTech(int technology);

  StatusCode finalize() override final;

  void closeSession();

  /** Retrieves an object from persistent store and return with type information
   *  The handle to the reflection class is necessary to later delete the object.
   *  The Guid of the transient class is assumed to be the classID of the token
   *
   * @param  token   [IN]  reference to the token for the object
   * @param  object  [IN]  pointer to memory for the object (created if 0)
   *
   * @return void*   The data.
   *
   * In case of failure zero is returned.
   */
  virtual void* readObject(const Token& token, void* object = 0);

  virtual FileDescriptor* connectForRead(const std::string& fileName);

  /**  registerForWrite registers an object for writing to the persistent medium
   *   higher level interactions with the framework are necessary.
   *
   * @param  place        [IN]  the placement hint
   * @param  object       [IN]  pointer to transient object which will be written
   * @param  type         [IN]  reflection class description with the layout of transient object
   *
   * @return Token*   the token address of the persistent object. I case of failure 0 is returned.
   */
  virtual Token* registerForWrite(const Placement& place, const void* object, const RootType& type);

  virtual FileDescriptor* connectForWrite(const std::string& fileName, int tech);

  /** Explicitly disconnects all the databases.
   *  If a transaction is active, then all the changes since the last commit are aborted.
   */
  virtual bool disconnectAll();

  /// Starts a new transaction. Returns the success of the operation
  virtual bool startTransaction(Io::IoFlag type = Io::READ);

  /// Commits the transaction.
  virtual bool commit();

  /// Commits and holds the transaction.
  virtual bool commitAndHold();

  /// Returns the transaction type
  virtual Io::IoFlag openMode() const { return m_transactionType; }

  /// Connects to a database.
  FileDescriptor* connect(int technology, Io::IoFlag transType, const std::string& fid, const std::string& pfn);

  /// Disconnects from a database.
  void disconnect(FileDescriptor* fdH, bool erase = true);

  /// Fetches the FID by trying to temporatily connect to a database.
  std::string fidForPfn(int technology, const std::string& pfn);

  std::unique_ptr<Token> getContToken(FileDescriptor& fd, const std::string& containerName, const unsigned long ientry) const;

  bool attributeOfType(int technology, const std::string& attributeName, void* data, const std::type_info& typeInfo,
                       const std::string& option);

  bool attributeOfType(FileDescriptor& fd, const std::string& attributeName, void* data, const std::type_info& typeInfo,
                       const std::string& option);

  bool attributeOfType(FileDescriptor& fd, const std::string& containerName, const std::string& attributeName,
                       void* data, const std::type_info& typeInfo, const std::string& option);

  bool setAttributeOfType(int technology, const std::string& attributeName, const void* data,
                          const std::type_info& typeInfo, const std::string& option);

  bool setAttributeOfType(FileDescriptor& fd, const std::string& attributeName, const void* data,
                          const std::type_info& typeInfo, const std::string& option);

  bool setAttributeOfType(FileDescriptor& fd, const std::string& containerName, const std::string& attributeName,
                          const void* data, const std::type_info& typeInfo, const std::string& option);

private:
  /// Registers a database
  void registerFileDescriptor(FileDescriptor* fdH, int technology, const std::string& lfn = "");

  /// Deregisters a database.
  void deregisterFileDescriptor(FileDescriptor* fdH);

  /// Looks up a database by its file id
  FileDescriptor* lookupByFID(const std::string& fid);

  /// Looks up a database by its physical file name
  FileDescriptor* lookupByPFN(const std::string& pfn);

  /// Looks up a database by its logical file name
  FileDescriptor* lookupByLFN(const std::string& lfn);

  /// Returns the storage tool for given a technology type.
  ToolHandle<IStorageTool>& storageTool(int technology);

private:
  Gaudi::IFileCatalog* m_catalog;
  int m_ageLimit;
  Io::IoFlag m_transactionType;
  std::map<int, ToolHandle<IStorageTool> > m_dbStorageMap;

  std::set<FileDescriptor*> m_files;
  std::map<std::string, FileDescriptor*> m_fidToFd;
  std::map<std::string, FileDescriptor*> m_pfnToFd;

  std::map<std::string, FileDescriptor*> m_lfnToFd;
  std::map<std::string, std::set<std::string> > m_fidToLfns;

  std::map<FileDescriptor*, int> m_dbToTech;
};

#endif
