/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef STORAGESVC_FILEDESCRIPTOR_H
#define STORAGESVC_FILEDESCRIPTOR_H 1

#include "uuid/uuid.h"
#include "CxxUtils/MD5.h"
#include "PersistentDataModel/Guid.h"

#include <string>

 class DbDatabaseObj;

 // as from IFileCatalog
 typedef std::string FileID;

/** @class FileDescriptor FileDescriptor.h StorageSvc/FileDescriptor.h
    *
    * Description:
    *
    * Definition of a small class capable to encapsulate
    * a file in terms of file handle, of the generic Db data handle.
    *
    * @author  M.Frank
    */
class FileDescriptor   {
  private:
    /// File Identifier (UNIQUE)
    FileID            m_FID;
    /// Physical file name
    std::string       m_PFN;
    /// Handle to the Database object
    DbDatabaseObj*    m_dbHandle;

  public:
    /// Standard Constructor
    FileDescriptor() : m_dbHandle(0)             {                     }
    /// Constructor with initializing arguments
    FileDescriptor(const FileID& fid, const std::string& pfn)
      : m_FID(fid), m_PFN(pfn), m_dbHandle(0)    {
      if (!m_FID.empty() && !Guid::isGuid(m_FID)) {
         // MN: TODO: review this constructor usage 
         initFromFilename(m_FID);
      }
    }

    /// Generate new FID from the filename
    void initFromFilename(const std::string& filename) {
      m_PFN = filename;
      MD5 checkSum(filename);
        uuid_t checkSumUuid;
        checkSum.raw_digest(checkSumUuid);
        char text[37];
        uuid_unparse_upper(checkSumUuid, text);
        m_FID = text;
    }

     /// Access to physical file name (READ)
     const std::string& PFN()  const         { return m_PFN;       }
     /// Access to physical file name (WRITE)
     void setPFN(const std::string& val)     { m_PFN = val;        }

     /// Access to file identifier (READ)
     const FileID& FID()  const              { return m_FID;       }
     /// Access to file identifier (WRITE)
     void setFID(const FileID& val)          { m_FID = val;        }
    
     /// Access to file descriptor (READ)
     DbDatabaseObj* dbHandle()               { return m_dbHandle;  }
     const DbDatabaseObj* dbHandle()  const  { return m_dbHandle;  }
     /// Access to file descriptor (WRITE)
     void setDbHandle(DbDatabaseObj* val)    { m_dbHandle = val;   }
};

#endif
