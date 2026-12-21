/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "FileCatalogUtils.h"
#include "SessionTool.h"

#include "PersistentDataModel/Placement.h"
#include "PersistentDataModel/Token.h"
#include "StorageSvc/DbContainer.h"
#include "StorageSvc/DbDatabase.h"
#include "StorageSvc/DbOption.h"
#include "StorageSvc/DbType.h"
#include "StorageSvc/FileDescriptor.h"
#include "StorageSvc/IStorageTool.h"

#include <exception>

SessionTool::SessionTool(const std::string& type, const std::string& name, const IInterface* parent)
    : AthAlgTool(type, name, parent), m_catalog(nullptr), m_ageLimit(-1), m_transactionType(Io::INVALID) {}

SessionTool::~SessionTool() {}

void SessionTool::setupFC(Gaudi::IFileCatalog& fileCatalog, int ageLimit) {
  m_catalog = &fileCatalog;
  m_ageLimit = ageLimit;
}

void SessionTool::setupTech(int technology) {
  DbType dbType(technology);
  int majorType = dbType.majorType();
  auto mapEntry = m_dbStorageMap.find(majorType);
  if (mapEntry != m_dbStorageMap.end()) {
    return;
  }
  ToolHandle<IStorageTool> storageTool =
      ToolHandle<IStorageTool>("DbStorageTool/StorageTool_" + dbType.storageName(), this);
  if (!storageTool.retrieve().isSuccess() ||
      !storageTool->startSession(openMode(), technology, m_ageLimit).isSuccess()) {
    throw std::runtime_error("PoolSvc could not initialize StorageTool " + storageTool.name());
  }
  m_dbStorageMap.insert(std::make_pair(majorType, storageTool));
}

StatusCode SessionTool::finalize() {
  closeSession();
  return AthAlgTool::finalize();
}

void SessionTool::closeSession() {
  disconnectAll();
  m_transactionType = Io::INVALID;
  m_dbStorageMap.clear();
}

void* SessionTool::readObject(const Token& token, void* object) {
  if (m_transactionType != Io::READ) {
    return 0;
  }
  FileDescriptor* fdH = connectForRead("FID:" + token.dbID().toString());
  if (!fdH) {
    return 0;
  }
  ToolHandle<IStorageTool>& storageTool = this->storageTool(token.technology());
  void* result(object);
  if (!storageTool->read(*fdH, token, &result).isSuccess()) {
    return nullptr;
  }
  return result;
}

FileDescriptor* SessionTool::connectForRead(const std::string& fileName) {
  FileDescriptor* fdH = 0;
  if (fileName.starts_with("LFN:")) {
    fdH = lookupByLFN(fileName.substr(4));
  } else if (fileName.starts_with("FID:")) {
    fdH = lookupByFID(fileName.substr(4));
    if (!fdH) {  // Connect new FID
      std::string pfn;
      std::string technology;
      FileCatalogUtils::getFirstPFN(*m_catalog, fileName.substr(4), pfn, technology);
      if (pfn.empty()) {
        return 0;
      }
      DbType dbType = DbType::getType(technology);
      fdH = connect(dbType.type(), openMode(), fileName.substr(4), pfn);
    }
  } else {
    const std::string pfn = fileName.starts_with("PFN:") ? fileName.substr(4) : fileName;
    fdH = lookupByPFN(pfn);
    if (!fdH) {  // Connect new PFN
      std::string fid;
      std::string technology;
      FileCatalogUtils::lookupFileByPFN(*m_catalog, pfn.substr(0, pfn.find('?')), fid, technology);
      if (fid.empty()) {  // Not in catalog, assume ROOT technology
        fid = fidForPfn(pool::ROOT_StorageType.type(), pfn);
        fdH = connect(pool::ROOT_StorageType.type(), openMode(), fid, pfn);
      } else {
        DbType dbType = DbType::getType(technology);
        fdH = connect(dbType.type(), openMode(), fid, pfn);
      }
    }
  }
  return fdH;
}

Token* SessionTool::registerForWrite(const Placement& place, const void* object, const RootType& type) {
  if (m_transactionType != Io::WRITE && m_transactionType != Io::APPEND) {
    return 0;
  }
  FileDescriptor* fdH = connectForWrite(place.fileName(), place.technology());
  if (!fdH) {
    return 0;
  }
  ToolHandle<IStorageTool>& storageTool = this->storageTool(place.technology());
  Token* token = nullptr;
  if (!storageTool->write(*fdH, place.containerName(), place.technology(), object, type, token).isSuccess()) {
    return nullptr;
  }
  return token;
}

FileDescriptor* SessionTool::connectForWrite(const std::string& fileName, int tech) {
  FileDescriptor* fdH = 0;
  if (fileName.starts_with("LFN:")) {
    fdH = lookupByLFN(fileName.substr(4));
  } else if (fileName.starts_with("FID:")) {
    fdH = lookupByFID(fileName.substr(4));
  } else {
    const std::string pfn = fileName.starts_with("PFN:") ? fileName.substr(4) : fileName;
    fdH = lookupByPFN(pfn);
    if (!fdH) {  // Connect new PFN
      std::string fid;
      std::string technology;
      const std::string& pfn = fileName.substr(0, fileName.find('?'));
      FileCatalogUtils::lookupFileByPFN(*m_catalog, pfn, fid, technology);
      if (fid.empty()) {
        DbType dbType(tech);
        DbType dbTypeMajor(dbType.majorType());
        FileCatalogUtils::registerPFN(*m_catalog, pfn, dbTypeMajor.storageName(), fid);
      }
      if (fid.empty()) {
        return 0;
      }
      fdH = connect(tech, openMode(), fid, fileName);
    }
  }
  return fdH;
}

bool SessionTool::disconnectAll() {
  bool ret = true;
  for (auto fdH : m_files) {
    disconnect(fdH, false);
  }
  m_files.clear();
  return ret;
}

bool SessionTool::startTransaction(Io::IoFlag type) {
  if (m_transactionType != Io::INVALID) return false;
  m_transactionType = type;
  return true;
}

bool SessionTool::commit() {
  if (m_transactionType != Io::INVALID) {
    bool OK = true;
    for (auto fdH : m_files) {
      int technology = m_dbToTech[fdH];
      ToolHandle<IStorageTool>& storageTool = this->storageTool(technology);
      bool bCommit = storageTool->endTransaction(*fdH, Transaction::TRANSACT_COMMIT).isSuccess() &&
                     storageTool->endTransaction(*fdH, Transaction::TRANSACT_FLUSH).isSuccess();
      if (!bCommit) {
        ATH_MSG_ERROR("Could not commit the transaction for the database with: FID = " << fdH->FID());
      }
      OK = OK && bCommit;
    }
    m_transactionType = Io::INVALID;
    return OK;
  }
  return false;
}

bool SessionTool::commitAndHold() {
  if (m_transactionType != Io::INVALID) {
    bool OK = true;
    for (auto fdH : m_files) {
      int technology = m_dbToTech[fdH];
      ToolHandle<IStorageTool>& storageTool = this->storageTool(technology);
      bool bCommit = storageTool->endTransaction(*fdH, Transaction::TRANSACT_COMMIT).isSuccess();
      if (!bCommit) {
        ATH_MSG_ERROR("Could not commit and hold the transaction for the database with: FID = " << fdH->FID());
      }
      OK = OK && bCommit;
    }
    return OK;
  }
  return false;
}

FileDescriptor* SessionTool::connect(int technology, Io::IoFlag mode, const std::string& fid, const std::string& pfn) {
  FileDescriptor* fdH = new FileDescriptor(fid, pfn);
  ToolHandle<IStorageTool>& storageTool = this->storageTool(technology);
  if (!storageTool->connect(mode, *fdH).isSuccess()) {
    return nullptr;
  }
  registerFileDescriptor(fdH, technology);
  return fdH;
}

void SessionTool::disconnect(FileDescriptor* fdH, bool erase) {
  int technology = m_dbToTech[fdH];
  DbType dbType(technology);
  int majorType = dbType.majorType();
  auto mapEntry = m_dbStorageMap.find(majorType);
  if (mapEntry != m_dbStorageMap.end()) {
    mapEntry->second->disconnect(*fdH).ignore();
  }
  deregisterFileDescriptor(fdH);
  if (erase) m_files.erase(fdH);
  delete fdH;
  return;
}

std::string SessionTool::fidForPfn(int technology, const std::string& pfn) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool(technology);
  std::string fid = "";
  FileDescriptor fd(pfn, pfn);
  // this is only a temporary FID so use a special pattern to make that clear
  fd.setFID(fd.FID().substr(0, 24) + "0FF0FF0FF0FF");
  if (storageTool->connect(Io::READ, fd).isSuccess()) {
    DbDatabase dbH(fd.dbHandle());
    if (!dbH.param("FID", fid).isSuccess()) fid = "";
    storageTool->disconnect(fd).ignore();
  }
  return fid;
}

std::unique_ptr<Token> SessionTool::getContToken(FileDescriptor& fd, const std::string& containerName, const unsigned long ientry) const {
  DbDatabase dbH(fd.dbHandle());
  std::unique_ptr<Token> token = std::make_unique<Token>(dbH.cntToken(containerName));
  if (!token || token->technology() == 0) {
    return 0;
  }
  DbContainer contH(token->technology());
  if (!contH.open(dbH, token->contID(), 0, token->technology(), Io::READ).isSuccess()) {
    return 0;
  }
  if (ientry >= contH.size()) {
    return 0;
  }
  token->oid().second = ientry;
  return token;
}

bool SessionTool::attributeOfType(int technology, const std::string& attributeName, void* data,
                                  const std::type_info& typeInfo, const std::string& option) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool(technology);
  DbOption domainOption(attributeName, option);
  if (!storageTool->getDomainOption(domainOption).isSuccess()) return false;
  return domainOption.i_getValue(typeInfo, data).isSuccess();
}

bool SessionTool::attributeOfType(FileDescriptor& fd, const std::string& attributeName, void* data,
                                  const std::type_info& typeInfo, const std::string& option) {
  DbOption databaseOption(attributeName, option);
  DbDatabase dbH(fd.dbHandle());
  if (!dbH.getOption(databaseOption).isSuccess()) return false;
  return databaseOption.i_getValue(typeInfo, data).isSuccess();
}

bool SessionTool::attributeOfType(FileDescriptor& fd, const std::string& containerName,
                                  const std::string& attributeName, void* data, const std::type_info& typeInfo,
                                  const std::string& option) {
  if (!fd.dbHandle()) return false;
  DbDatabase dbH(fd.dbHandle());
  DbContainer cntH(dbH.find(containerName));
  if (!cntH.isValid() && !cntH.open(dbH, containerName, 0, dbH.type(), Io::READ).isSuccess()) {
    return false;
  }
  DbOption containerOption(attributeName, option);
  if (!cntH.getOption(containerOption).isSuccess()) return false;
  return containerOption.i_getValue(typeInfo, data).isSuccess();
}

bool SessionTool::setAttributeOfType(int technology, const std::string& attributeName, const void* data,
                                     const std::type_info& typeInfo, const std::string& option) {
  ToolHandle<IStorageTool>& storageTool = this->storageTool(technology);
  DbOption domainOption(attributeName, option);
  if (!domainOption.i_setValue(typeInfo, const_cast<void*>(data)).isSuccess()) return false;
  return storageTool->setDomainOption(domainOption).isSuccess();
}

bool SessionTool::setAttributeOfType(FileDescriptor& fd, const std::string& attributeName, const void* data,
                                     const std::type_info& typeInfo, const std::string& option) {
  DbOption databaseOption(attributeName, option);
  if (!databaseOption.i_setValue(typeInfo, const_cast<void*>(data)).isSuccess()) return false;
  DbDatabase dbH(fd.dbHandle());
  return dbH.setOption(databaseOption).isSuccess();
}

bool SessionTool::setAttributeOfType(FileDescriptor& fd, const std::string& containerName,
                                     const std::string& attributeName, const void* data, const std::type_info& typeInfo,
                                     const std::string& option) {
  if (!fd.dbHandle()) return false;
  DbOption containerOption(attributeName, option);
  if (!containerOption.i_setValue(typeInfo, const_cast<void*>(data)).isSuccess()) return false;
  DbDatabase dbH(fd.dbHandle());
  DbContainer cntH(dbH.find(containerName));
  if (!cntH.isValid() && !cntH.open(dbH, containerName, 0, dbH.type(), Io::READ).isSuccess()) {
    return false;
  }
  return cntH.setOption(containerOption).isSuccess();
}

void SessionTool::registerFileDescriptor(FileDescriptor* fdH, int technology, const std::string& lfn) {
  std::set<FileDescriptor*>::iterator iFileDescriptor = m_files.find(fdH);
  if (iFileDescriptor == m_files.end()) {
    iFileDescriptor = m_files.insert(fdH).first;
    m_dbToTech.insert(std::make_pair(fdH, technology));
    m_fidToFd.insert(std::make_pair(fdH->FID(), fdH));
    m_pfnToFd.insert(std::make_pair(fdH->PFN(), fdH));
    m_fidToLfns.insert(std::make_pair(fdH->FID(), std::set<std::string>()));
  }
  if (!lfn.empty()) {
    m_fidToLfns.find(fdH->FID())->second.insert(lfn);
    m_lfnToFd.insert(std::make_pair(lfn, *iFileDescriptor));
  }
}

void SessionTool::deregisterFileDescriptor(FileDescriptor* fdH) {
  m_dbToTech.erase(fdH);
  m_fidToFd.erase(fdH->FID());
  m_pfnToFd.erase(fdH->PFN());
  std::map<std::string, std::set<std::string> >::iterator iLfnSet = m_fidToLfns.find(fdH->FID());
  if (iLfnSet != m_fidToLfns.end()) {
    for (std::set<std::string>::iterator iLfn = iLfnSet->second.begin(); iLfn != iLfnSet->second.end(); ++iLfn) {
      m_lfnToFd.erase(*iLfn);
    }
    m_fidToLfns.erase(iLfnSet);
  }
}

FileDescriptor* SessionTool::lookupByFID(const std::string& fid) {
  std::map<std::string, FileDescriptor*>::iterator ifd = m_fidToFd.find(fid);
  return ifd == m_fidToFd.end() ? 0 : ifd->second;
}

FileDescriptor* SessionTool::lookupByPFN(const std::string& pfn) {
  std::map<std::string, FileDescriptor*>::iterator ifd = m_pfnToFd.find(pfn);
  return ifd == m_pfnToFd.end() ? 0 : ifd->second;
}

FileDescriptor* SessionTool::lookupByLFN(const std::string& lfn) {
  std::map<std::string, FileDescriptor*>::iterator ifd = m_lfnToFd.find(lfn);
  return ifd == m_lfnToFd.end() ? 0 : ifd->second;
}

ToolHandle<IStorageTool>& SessionTool::storageTool(int technology) {
  DbType dbType(technology);
  int majorType = dbType.majorType();
  auto mapEntry = m_dbStorageMap.find(majorType);
  if (mapEntry == m_dbStorageMap.end()) {
    throw std::runtime_error("PoolSvc could not find StorageTool ");
  }
  return (mapEntry->second);
}
