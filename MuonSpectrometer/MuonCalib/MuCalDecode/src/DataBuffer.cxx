/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MuCalDecode/DataBuffer.h"

DataBuffer::DataBuffer(DataBuffer::WordType type) : m_type(type)
{}

DataBuffer::DataBuffer(uint8_t* data, uint16_t size,
                       DataBuffer::WordType type) : m_type(type),
                                                    m_size(size),
                                                    m_data(data)
{}


DataBuffer
DataBuffer::operator+(uint16_t pos)
{
    uint16_t position = m_start+pos;
    if( position < m_size )
    {
        uint8_t* data = this->ptr(pos);
	uint16_t size = m_size - pos;
	return DataBuffer(data,size);
    }
    return DataBuffer();
}

uint8_t*
DataBuffer::ptr(uint16_t pos)
{
    uint16_t position = m_start+pos;
    if( position < m_size )
    {
        return  m_data+position;
    } else
    {
        m_overflow = true;
        return nullptr;
    }
}

std::ostream  &operator<< (std::ostream& stream, DataBuffer& buffer)
{
    stream << "DataBuffer of size " << buffer.size()
           << " contains the following words:" << std::endl;

    for (int i=0; i<buffer.size();i=i+4)
    {
        LVL2_MUON_CALIBRATION::printWord(stream,buffer.value(i));
	stream << std::endl;
    }

    return stream;
}
