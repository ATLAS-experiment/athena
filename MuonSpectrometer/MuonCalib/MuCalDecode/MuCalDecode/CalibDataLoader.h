/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUCALDECODE_CALIBDATALOADER_H
#define MUCALDECODE_CALIBDATALOADER_H

#include "MuCalDecode/DataBuffer.h"
#include <memory>
#include <string>
#include <vector>
#include <iostream>
#include <exception>
#include <sstream>

#include "EventStorage/loadfRead.h"
#include "EventStorage/DataReader.h"

#define DEFAULT_BUFFER_SIZE 500000

namespace LVL2_MUON_CALIBRATION {


class BufferException : public std::exception { 

  public:
  
  BufferException(uint32_t datasize, uint32_t buffersize)
  {
    std::ostringstream msg;
    msg << "CalibDataLoader: buffer length exception!" << std::endl
        << " Read event of size " << datasize 
        << " bytes while internal buffer is of size " << buffersize
        << " bytes" << std::endl 
        << " Increase MAX_BUFFER_SIZE and recompile!" << std::endl;
    m_msg = msg.str();
  }
  
  virtual const char* what() const noexcept override { return m_msg.c_str(); }

  private:
  std::string m_msg;

};

class ReadDataException : public std::exception { 

  public:
  
  ReadDataException(uint32_t datasize)
  {
    std::ostringstream msg;
    msg << "CalibDataLoader::read_data() .. buffer read exception!" << std::endl
        << " Read " << datasize 
        << " bytes which are not multiple of 32-bit words" << std::endl 
        << " Still 16-bit mismatch in the file? " << std::endl;
    m_msg = msg.str();
  }
  
  virtual const char* what() const noexcept override { return m_msg.c_str(); }

  private:
  std::string m_msg;
};




class CalibDataLoader {

    public:
    CalibDataLoader();
    
    CalibDataLoader(std::string filename, 
                    bool debug = false,
		    uint32_t events = 0xffffffff,
		    uint32_t toSkip = 0x0,
		    uint32_t size = DEFAULT_BUFFER_SIZE, 
		    DataBuffer::WordType type = DataBuffer::LITTLE_ENDIAN_WORD);
    
    CalibDataLoader(const CalibDataLoader&) = delete;
    CalibDataLoader& operator=(const CalibDataLoader&) = delete;
    
    ~CalibDataLoader();
 
    bool next(DataBuffer&);
    
    const std::string& filename(void) const;
    uint32_t    events_read(void) const;
    uint32_t    events_processed(void) const; 
    uint32_t    events_corrupted(void) const;
    uint32_t    tot_bytes_read(void) const;
    uint32_t    tot_bytes_processed(void) const;

    private:
    std::unique_ptr<fRead> m_file;
    std::string          m_filename;
    bool                 m_debug{false};
    DataBuffer::WordType m_type{DataBuffer::LITTLE_ENDIAN_WORD};

    uint32_t             m_buffer_length{0};
    uint32_t             m_start_of_current_event{0};
    uint32_t             m_end_of_current_event{0};
    
    uint32_t             m_tot_bytes_read{0};
    uint32_t             m_tot_bytes_processed{0};

    uint32_t             m_max_event_to_process{0xffffffff};
    uint32_t             m_events_to_skip{0};
    uint32_t             m_events_read{0};
    uint32_t             m_events_processed{0};
    uint32_t             m_events_corrupted{0};
    uint32_t             m_bytes_skipped{0};
    
    bool                 m_bad_event_flag{false};
    
    // must stay declared before the buffers, which are sized from it
    uint32_t             m_buffer_size{DEFAULT_BUFFER_SIZE};
    std::vector<uint8_t> m_buffer = std::vector<uint8_t>(m_buffer_size, 0);
    std::vector<uint8_t> m_skipped = std::vector<uint8_t>(m_buffer_size, 0);
    
    
    
    
    std::unique_ptr<fRead> connect_file(const std::string&);
    uint32_t       read_next_data(uint32_t);
    uint32_t       find_next(void);
    uint32_t       read_data(char*,uint32_t);
};

inline const std::string& CalibDataLoader::filename() const         {return m_filename;}
inline uint32_t    CalibDataLoader::events_read() const      {return m_events_read;}
inline uint32_t    CalibDataLoader::events_corrupted() const {return m_events_corrupted;}
inline uint32_t    CalibDataLoader::events_processed() const {return m_events_processed;}
inline uint32_t    CalibDataLoader::tot_bytes_read() const   {return m_tot_bytes_read;}
inline uint32_t    CalibDataLoader::tot_bytes_processed() const{return m_tot_bytes_processed;}
}

std::ostream& operator<<(std::ostream&, const LVL2_MUON_CALIBRATION::CalibDataLoader&);
#endif // MUCALDECODE_CALIBDATALOADER_H
