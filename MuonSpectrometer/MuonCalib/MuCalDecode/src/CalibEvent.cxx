/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <cstring>
#include <ctime>
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>

#include<sys/time.h>

#include "MuCalDecode/CalibEvent.h"
#include "MuCalDecode/CalibUti.h"

using namespace LVL2_MUON_CALIBRATION;

CalibEvent::CalibEvent(float eta, float phi, float pt) : 
            m_eta(eta),m_phi(phi),m_pt(pt),
	    m_integrity(true), m_bufferOvf(false)
{}

CalibEvent::CalibEvent(uint16_t version, uint32_t run_number, uint32_t lvl1_id, 
           uint16_t l2pu_id, uint32_t trigger_mrod, uint32_t data_mrod[4], 
	   const std::string& name, float eta, float phi, float pt):
           m_version(version),m_run_number(run_number),m_lvl1_id(lvl1_id),
           m_l2pu_id(l2pu_id),m_mrod_trigger(trigger_mrod),
           m_eta(eta),m_phi(phi),m_pt(pt),
	   m_integrity(true),m_bufferOvf(false)

{
    m_timestamp  = TStoWords();
    IPfromChar(fill_ip().c_str(),m_ip_address);
     
    for (int i=0;i<4;++i) m_mrod_data[i] = data_mrod[i];
    name.copy(m_name, sizeof(m_name)-1);
}

CalibEvent::CalibEvent(const CalibEvent& event) :
    CalibData(event),
    m_version(event.m_version),
    m_run_number(event.m_run_number),
    m_lvl1_id(event.m_lvl1_id),
    m_timestamp(event.m_timestamp),
    m_ip_address(event.m_ip_address),
    m_l2pu_id(event.m_l2pu_id),
    m_mrod_trigger(event.m_mrod_trigger),
    m_eta(event.m_eta),
    m_phi(event.m_phi),
    m_pt(event.m_pt),
    m_mdt(event.m_mdt ? std::make_unique<MdtCalibFragment>(*event.m_mdt) : nullptr),
    m_rpc(event.m_rpc ? std::make_unique<RpcCalibFragment>(*event.m_rpc) : nullptr),
    m_tgc(event.m_tgc ? std::make_unique<TgcCalibFragment>(*event.m_tgc) : nullptr),
    m_csc(event.m_csc ? std::make_unique<CscCalibFragment>(*event.m_csc) : nullptr),
    m_integrity(event.m_integrity),
    m_bufferOvf(event.m_bufferOvf)
{
    std::memcpy(m_mrod_data, event.m_mrod_data, sizeof(m_mrod_data));
    std::memcpy(m_name, event.m_name, sizeof(m_name));
    m_name[sizeof(m_name)-1] = '\0';
}


void 
CalibEvent::operator<<(const MdtCalibFragment& fragment) {
    m_mdt = std::make_unique<MdtCalibFragment>(fragment);
}

void 
CalibEvent::operator<<(const RpcCalibFragment& fragment) {
    m_rpc = std::make_unique<RpcCalibFragment>(fragment);
}

void 
CalibEvent::operator<<(const TgcCalibFragment& fragment) {
    m_tgc = std::make_unique<TgcCalibFragment>(fragment);
}

void 
CalibEvent::operator<<(const CscCalibFragment& fragment) {
    m_csc = std::make_unique<CscCalibFragment>(fragment);
}


std::string 
CalibEvent::timestamp_str(void) const  {
    const time_t seconds = m_timestamp;
    char buf[26]{};   // size required by ctime_r
    if (ctime_r(&seconds, buf) == nullptr) return std::string();
    return std::string(buf);
}

std::string 
CalibEvent::ip_address_str(void) const {
    char IP[17]{};
    IPfromLong(m_ip_address, IP);
    return std::string(IP);
}

void 
CalibEvent::decode_v0(DataBuffer& buffer) {

    uint32_t word1 = buffer.value();
    uint16_t con,tag;
    wordIntoBit16(word1,con,tag);
	
    uint32_t word3 = buffer.value(2*WRDSIZE);
    uint16_t eta,phi;
    wordIntoBit16(word3,phi,eta);
    int32_t pt = buffer.value(3*WRDSIZE);
	
    int16_t Eta = eta;
    int16_t Phi = phi;
	
    m_eta = static_cast<float>(Eta)/10000.;
    m_phi = static_cast<float>(Phi)/10000.;
    m_pt  = static_cast<float>(pt)/1000.;
	
    uint16_t mdt_start = buffer.value(4*WRDSIZE)&0xffff;
    uint16_t rpc_start = buffer.value(5*WRDSIZE)&0xffff;
    uint16_t tgc_start = buffer.value(6*WRDSIZE)&0xffff;
    uint16_t csc_start = buffer.value(7*WRDSIZE)&0xffff;
    buffer.setmarker(mdt_start);
    if (con&0x0001) m_mdt = std::make_unique<MdtCalibFragment>(buffer);
    buffer.setmarker(rpc_start);
    if (con&0x0010) m_rpc = std::make_unique<RpcCalibFragment>(buffer);
    buffer.setmarker(tgc_start);
    if (con&0x0100) m_tgc = std::make_unique<TgcCalibFragment>(buffer);
    buffer.setmarker(csc_start);
    if (con&0x1000) m_csc = std::make_unique<CscCalibFragment>(buffer);
}


void 
CalibEvent::decode_v1(DataBuffer& buffer) {

    uint32_t word1 = buffer.value();
    uint16_t con,tag;
    wordIntoBit16(word1,con,tag);
    
    uint32_t word2 = buffer.value(1*WRDSIZE);
    uint16_t data_size;
    wordIntoBit16(word2,data_size,m_version);

    m_run_number = buffer.value(2*WRDSIZE);
    m_lvl1_id    = buffer.value(3*WRDSIZE);
    m_timestamp  = buffer.value(4*WRDSIZE);
    m_ip_address = buffer.value(5*WRDSIZE);

    uint32_t word7 = buffer.value(6*WRDSIZE);
    uint16_t trigger_mrod;
    wordIntoBit16(word7,trigger_mrod,m_l2pu_id);
    m_mrod_trigger = ((trigger_mrod&0xff00)<<8)|(trigger_mrod&0x00ff);
    
    uint32_t word8 = buffer.value(7*WRDSIZE);
    uint32_t word9 = buffer.value(8*WRDSIZE);
    uint16_t data_mrod[4];
    wordIntoBit16(word8,data_mrod[1],data_mrod[0]);
    wordIntoBit16(word9,data_mrod[3],data_mrod[2]);
    
    for(int i=0;i<4;++i) 
        m_mrod_data[i] = ((data_mrod[i]&0xff00)<<8)|(data_mrod[i]&0x00ff);
    
    uint32_t word10 = buffer.value(9*WRDSIZE);
    uint16_t eta,phi;
    wordIntoBit16(word10,phi,eta);
    int32_t pt = buffer.value(10*WRDSIZE);
	
    int16_t Eta = eta;
    int16_t Phi = phi;
	
    m_eta = static_cast<float>(Eta)/10000.;
    m_phi = static_cast<float>(Phi)/10000.;
    m_pt  = static_cast<float>(pt)/1000.;
	
    uint32_t word12 = buffer.value(11*WRDSIZE);
    uint32_t word13 = buffer.value(12*WRDSIZE);
    
    uint16_t rpc_start,mdt_start,tgc_start,csc_start;
    wordIntoBit16(word12,rpc_start,mdt_start);
    wordIntoBit16(word13,tgc_start,csc_start);
    
    //decode name
    std::memset(m_name,'\0',sizeof(m_name));
    uint8_t name_size = *buffer.ptr(EV1HDRSIZE);
    if (name_size > sizeof(m_name)) name_size = sizeof(m_name);
    if (name_size > 1) std::memcpy(m_name, buffer.ptr(EV1HDRSIZE)+1, name_size-1);

    buffer.setmarker(mdt_start);
    if (con&0x0001) m_mdt = std::make_unique<MdtCalibFragment>(buffer);
    buffer.setmarker(rpc_start);
    if (con&0x0010) m_rpc = std::make_unique<RpcCalibFragment>(buffer);
    buffer.setmarker(tgc_start);
    if (con&0x0100) m_tgc = std::make_unique<TgcCalibFragment>(buffer);
    buffer.setmarker(csc_start);
    if (con&0x1000) m_csc = std::make_unique<CscCalibFragment>(buffer);
}


CalibEvent::CalibEvent(DataBuffer& buffer)
{
    if( ( m_integrity = checkIntegrity(buffer) ) ) {
        
	uint16_t version = getVersion(buffer);

        switch (version) {
    
            case 0:  decode_v0(buffer);  break;
	    case 1:  decode_v1(buffer);  break;
	
	    default: break;
    
        }
    }
    
    m_bufferOvf = buffer.isOverflow();
}


uint16_t 
CalibEvent::getVersion(DataBuffer& buffer) const {

    uint32_t word2 = buffer.value(1*WRDSIZE);
    
    uint16_t  version,size;    
    wordIntoBit16(word2,size,version);
    
    return version;
}

bool
CalibEvent::checkIntegrity_v0(DataBuffer& buffer) const{

    if(buffer.size()<20) return false;

    uint32_t word1  = buffer.value();
    uint32_t word2  = buffer.value(1*WRDSIZE);
    uint32_t word5  = buffer.value(4*WRDSIZE);
    uint32_t word6  = buffer.value(5*WRDSIZE);
    uint32_t word7  = buffer.value(6*WRDSIZE);
    uint32_t word8  = buffer.value(7*WRDSIZE);
    uint32_t word9  = buffer.value(8*WRDSIZE);
    
    uint32_t tral1 = buffer.value(word9+EV0HDRSIZE);
    uint32_t tral2 = buffer.value(word2-1*WRDSIZE);
    
    if( tral1!=TRLTAG ) return false;

    uint16_t  tag,con;
    uint16_t  tag2,con2;    
    wordIntoBit16(word1,con,tag);
    wordIntoBit16(tral2,tag2,con2);
    if( tag!=tag2 || con!=con2 ) return false;
    
    uint16_t dtag,dnum;
    
    wordIntoBit16(buffer.value(word5),dnum,dtag);
    if(con&0x0001 && dtag!=MDTTAG) return false;
    
    wordIntoBit16(buffer.value(word6),dnum,dtag);
    if(con&0x0010 && dtag!=RPCTAG) return false;
    
    wordIntoBit16(buffer.value(word7),dnum,dtag);
    if(con&0x0100 && dtag!=TGCTAG) return false;
    
    wordIntoBit16(buffer.value(word8),dnum,dtag);
    if(con&0x1000 && dtag!=CSCTAG) return false;

    return true;
}


bool 
CalibEvent::checkIntegrity_v1(DataBuffer& buffer) const {

    uint32_t word1  = buffer.value();
    uint32_t word2  = buffer.value(1*WRDSIZE);
    uint32_t word12 = buffer.value(11*WRDSIZE);
    uint32_t word13 = buffer.value(12*WRDSIZE);
    uint32_t word14 = buffer.value(13*WRDSIZE);
      
    uint16_t full_size,version,mdt_start,rpc_start,tgc_start,csc_start;
    wordIntoBit16(word2, full_size,version);
    wordIntoBit16(word12,rpc_start,mdt_start);
    wordIntoBit16(word13,tgc_start,csc_start);
    
    if(full_size!=buffer.size()) return false;
    
    if(word14+EV1HDRSIZE+TRLSIZE!= full_size) return false;
    
    
    uint32_t tral1 = buffer.value(word14+EV1HDRSIZE);
    uint32_t tral2 = buffer.value(full_size-1*WRDSIZE);
    
    if( tral1!=TRLTAG ) return false;

    uint16_t  tag,con;
    uint16_t  tag2,con2;    
    wordIntoBit16(word1,con,tag);
    wordIntoBit16(tral2,tag2,con2);
    if( tag!=tag2 || con!=con2 ) return false;
    
    uint16_t dtag,dnum;
    
    wordIntoBit16(buffer.value(mdt_start),dnum,dtag);
    if(con&0x0001 && dtag!=MDTTAG) return false;
    
    wordIntoBit16(buffer.value(rpc_start),dnum,dtag);
    if(con&0x0010 && dtag!=RPCTAG) return false;
    
    wordIntoBit16(buffer.value(tgc_start),dnum,dtag);
    if(con&0x0100 && dtag!=TGCTAG) return false;
    
    wordIntoBit16(buffer.value(csc_start),dnum,dtag);
    if(con&0x1000 && dtag!=CSCTAG) return false;

    return true;
}



bool
CalibEvent::checkIntegrity(DataBuffer& buffer) const {
    
    uint16_t version = getVersion(buffer);
    
    switch (version) {
    
        case 0:  return checkIntegrity_v0(buffer);  break;
	case 1:  return checkIntegrity_v1(buffer);  break;
	
	default: return false; break;
    
    }
    
    return false;
}

bool
CalibEvent::isValid() const {
    
    bool result = true;
    
    result &= m_integrity;
    
    if (m_mdt) result &= m_mdt->isValid();
    if (m_rpc) result &= m_rpc->isValid();
    if (m_tgc) result &= m_tgc->isValid();
    if (m_csc) result &= m_csc->isValid();
    
    return result & (!m_bufferOvf);
}

uint16_t CalibEvent::size(void) const {

    uint16_t size = 0x0;
    
    switch(m_version) {    
    
        case 0: size = EV0HDRSIZE+TRLSIZE; break;
	case 1: size = EV1HDRSIZE+TRLSIZE+name_size(); break;
    
        default:  break;
    }
    if (m_mdt) { size += m_mdt->size();}
    if (m_rpc) { size += m_rpc->size();}
    if (m_tgc) { size += m_tgc->size();}
    if (m_csc) { size += m_csc->size();}
    return size;
}

uint16_t CalibEvent::payload_size(void) const {

    uint16_t dummy_size = 0x0;
    
    switch(m_version) {    
    
        case 0: dummy_size = EV0HDRSIZE+TRLSIZE; break;
	case 1: dummy_size = EV1HDRSIZE+TRLSIZE+name_size(); break;
    
        default:  break;
    }
    
    return this->size() - dummy_size;
}


int 
CalibEvent::encode_v0(uint8_t* buffer,uint16_t& lenght) const {
    
    // set the tag and the event type
    uint16_t tag = EVTTAG;
    uint16_t con = 0x0;
    if (m_mdt) con |= 0x0001;
    if (m_rpc) con |= 0x0010;
    if (m_tgc) con |= 0x0100;
    if (m_csc) con |= 0x1000;
    
    
    // encode the eta phi and pt values
    int16_t eta = static_cast<int>(m_eta*10000.);
    int16_t phi = static_cast<int>(m_phi*10000.);
    int32_t pt  = static_cast<int>(m_pt*1000.);
    
    uint32_t mdtstart = 0x0;
    uint32_t rpcstart = 0x0;
    uint32_t tgcstart = 0x0;
    uint32_t cscstart = 0x0;
    
    // set the data size 
    uint32_t fragSize = 0x0;
    if (m_mdt) { mdtstart = EV0HDRSIZE+fragSize; fragSize += m_mdt->size();}
    if (m_rpc) { rpcstart = EV0HDRSIZE+fragSize; fragSize += m_rpc->size();}
    if (m_tgc) { tgcstart = EV0HDRSIZE+fragSize; fragSize += m_tgc->size();}
    if (m_csc) { cscstart = EV0HDRSIZE+fragSize; fragSize += m_csc->size();}

    uint8_t* word1 = buffer;
    uint8_t* word2 = buffer + 1*WRDSIZE;
    uint8_t* word3 = buffer + 2*WRDSIZE;
    uint8_t* word4 = buffer + 3*WRDSIZE;
    uint8_t* word5 = buffer + 4*WRDSIZE;
    uint8_t* word6 = buffer + 5*WRDSIZE;
    uint8_t* word7 = buffer + 6*WRDSIZE;
    uint8_t* word8 = buffer + 7*WRDSIZE;
    uint8_t* word9 = buffer + 8*WRDSIZE; 
   

    charsFromLitEndWord(bit16IntoWord(con,tag),word1);
    charsFromLitEndWord(this->size(),word2);
    charsFromLitEndWord(bit16IntoWord(phi,eta),word3);
    charsFromLitEndWord(pt,word4);
    charsFromLitEndWord(mdtstart,word5);
    charsFromLitEndWord(rpcstart,word6);
    charsFromLitEndWord(tgcstart,word7);
    charsFromLitEndWord(cscstart,word8);
    charsFromLitEndWord(fragSize,word9);
    
    lenght -= EV0HDRSIZE;
    
    if(m_mdt) {m_mdt->dumpWords(buffer+mdtstart,lenght);}
    if(m_rpc) {m_rpc->dumpWords(buffer+rpcstart,lenght);}
    if(m_tgc) {m_tgc->dumpWords(buffer+tgcstart,lenght);}
    if(m_csc) {m_csc->dumpWords(buffer+cscstart,lenght);}
    
    
    uint8_t* trailer = buffer+fragSize+EV0HDRSIZE;
    charsFromLitEndWord(TRLTAG,trailer);
    charsFromLitEndWord(bit16IntoWord(tag,con),trailer+1*WRDSIZE);
    
    lenght -= TRLSIZE;
    return this->size();
}



int 
CalibEvent::encode_v1(uint8_t* buffer,uint16_t& lenght) const {

    // set the tag and the event type
    uint16_t tag = EVTTAG;
    uint16_t con = 0x0;
    if (m_mdt) con |= 0x0001;
    if (m_rpc) con |= 0x0010;
    if (m_tgc) con |= 0x0100;
    if (m_csc) con |= 0x1000;


    //get name size
    uint8_t instance_name_size = name_size();


    //encode ROB IDs
    uint16_t trigger_mrod = (m_mrod_trigger>>8)|(m_mrod_trigger&0xff);
    uint16_t data_mrod[4];
    for(int i=0;i<4;++i) data_mrod[i]=(m_mrod_data[i]>>8)|(m_mrod_data[i]&0xff);


    // encode the eta phi and pt values
    int16_t eta = static_cast<int>(m_eta*10000.);
    int16_t phi = static_cast<int>(m_phi*10000.);
    int32_t pt  = static_cast<int>(m_pt*1000.);


    //reset counters for the data payloads
    uint16_t mdtstart = 0x0;
    uint16_t rpcstart = 0x0;
    uint16_t tgcstart = 0x0;
    uint16_t cscstart = 0x0;

    //set the counters for data payloads
    uint16_t fragSize = instance_name_size;
    if (m_mdt) { mdtstart = EV1HDRSIZE+fragSize; fragSize += m_mdt->size();}
    if (m_rpc) { rpcstart = EV1HDRSIZE+fragSize; fragSize += m_rpc->size();}
    if (m_tgc) { tgcstart = EV1HDRSIZE+fragSize; fragSize += m_tgc->size();}
    if (m_csc) { cscstart = EV1HDRSIZE+fragSize; fragSize += m_csc->size();}

    uint8_t* word1  = buffer;
    uint8_t* word2  = buffer +  1*WRDSIZE;
    uint8_t* word3  = buffer +  2*WRDSIZE;
    uint8_t* word4  = buffer +  3*WRDSIZE;
    uint8_t* word5  = buffer +  4*WRDSIZE;
    uint8_t* word6  = buffer +  5*WRDSIZE;
    uint8_t* word7  = buffer +  6*WRDSIZE;
    uint8_t* word8  = buffer +  7*WRDSIZE;
    uint8_t* word9  = buffer +  8*WRDSIZE;
    uint8_t* word10 = buffer +  9*WRDSIZE;
    uint8_t* word11 = buffer + 10*WRDSIZE;
    uint8_t* word12 = buffer + 11*WRDSIZE;
    uint8_t* word13 = buffer + 12*WRDSIZE;
    uint8_t* word14 = buffer + 13*WRDSIZE;


    charsFromLitEndWord(bit16IntoWord(con,tag),word1);
    charsFromLitEndWord(bit16IntoWord(this->size(),m_version),word2);
    charsFromLitEndWord(m_run_number,word3);
    charsFromLitEndWord(m_lvl1_id,word4);
    charsFromLitEndWord(m_timestamp,word5);
    charsFromLitEndWord(m_ip_address,word6);
    charsFromLitEndWord(bit16IntoWord(trigger_mrod,m_l2pu_id),word7);
    charsFromLitEndWord(bit16IntoWord(data_mrod[1],data_mrod[0]),word8);
    charsFromLitEndWord(bit16IntoWord(data_mrod[3],data_mrod[2]),word9);
    
    charsFromLitEndWord(bit16IntoWord(phi,eta),word10);
    charsFromLitEndWord(pt,word11);
    charsFromLitEndWord(bit16IntoWord(rpcstart,mdtstart),word12);
    charsFromLitEndWord(bit16IntoWord(tgcstart,cscstart),word13);
    charsFromLitEndWord(fragSize,word14);
    
    //encode name
    uint8_t* word15 = buffer + 14*WRDSIZE;
    copyChars(&instance_name_size,word15,1);
    std::memcpy(word15+1,m_name,instance_name_size-1);
    
    
    lenght -= EV1HDRSIZE + instance_name_size;
    
    if(m_mdt) {m_mdt->dumpWords(buffer+mdtstart,lenght);}
    if(m_rpc) {m_rpc->dumpWords(buffer+rpcstart,lenght);}
    if(m_tgc) {m_tgc->dumpWords(buffer+tgcstart,lenght);}
    if(m_csc) {m_csc->dumpWords(buffer+cscstart,lenght);}
    
    
    uint8_t* trailer = buffer+fragSize+EV1HDRSIZE;
    charsFromLitEndWord(TRLTAG,trailer);
    charsFromLitEndWord(bit16IntoWord(tag,con),trailer+1*WRDSIZE);
    
    lenght -= TRLSIZE;
    return this->size();
}



int 
CalibEvent::dumpWords(uint8_t* buffer,uint16_t& lenght) const {

    if( this->size() > lenght ) return 0;

    switch(m_version)
    {
      case 0:
	return encode_v0 (buffer,lenght);
	break;
      case 1:
	return encode_v1 (buffer,lenght);
	break;
      default:
	return 0;
	break;   
    }
    
    return 0;
}




std::ostream  &LVL2_MUON_CALIBRATION::operator<< (std::ostream& stream, 
                                            const CalibEvent& data) {

    if ( !data.checkIntegrity() ) {
      stream << "..........  next " << data.size() 
             << " CalibEvent bytes corrupted" << std::endl;
      return stream;
    }
    
    uint16_t size = data.size();
    std::vector<uint8_t> buffer_vec(size);
    uint8_t* buffer = buffer_vec.data();
    
    data.dumpWords(buffer,size);
    

    // print the very early header section
    uint32_t word1 = wordFromLitEndChars(buffer);
    uint32_t word2 = wordFromLitEndChars(buffer+1*WRDSIZE);

    uint16_t  tag,con;
    wordIntoBit16(word1,con,tag);
    
    std::ostringstream tmp;
    if ( con&0x0001 ) { tmp << " mdt"; }
    if ( con&0x0010 ) { tmp << " rpc"; }
    if ( con&0x0100 ) { tmp << " tgc"; }
    if ( con&0x1000 ) { tmp << " csc"; }

    uint16_t version,data_size;
    wordIntoBit16(word2,data_size,version);

    LVL2_MUON_CALIBRATION::printWord(stream,word1);
    stream << "CALIBRATION EVENT DATA,  containing" << tmp.str() << std::endl;
    LVL2_MUON_CALIBRATION::printWord(stream,word2);   
    stream << "version=" << version << ", total size in bytes=" << data_size
           << std::endl;
   
    uint8_t* trailer      = nullptr;
    uint8_t* lastword     = buffer+data_size-1*WRDSIZE;
    
    if (data.version()==1) {
        uint32_t run_number    = wordFromLitEndChars(buffer+2*WRDSIZE);
        uint32_t lvl1_id       = wordFromLitEndChars(buffer+3*WRDSIZE);
        uint32_t timestamp     = wordFromLitEndChars(buffer+4*WRDSIZE);
	uint32_t ip_address    = wordFromLitEndChars(buffer+5*WRDSIZE);
        uint32_t l2puid_tmrod  = wordFromLitEndChars(buffer+6*WRDSIZE);
	uint32_t data_mrod1    = wordFromLitEndChars(buffer+7*WRDSIZE);
        uint32_t data_mrod2    = wordFromLitEndChars(buffer+8*WRDSIZE);
        uint32_t eta_phi_data  = wordFromLitEndChars(buffer+9*WRDSIZE);
        uint32_t pt_data       = wordFromLitEndChars(buffer+10*WRDSIZE);
	uint32_t rpc_mdt_start = wordFromLitEndChars(buffer+11*WRDSIZE);
        uint32_t tgc_csc_start = wordFromLitEndChars(buffer+12*WRDSIZE);
        uint32_t payload_size  = wordFromLitEndChars(buffer+13*WRDSIZE);
	
	trailer       = buffer+payload_size+EV1HDRSIZE;
        
	uint16_t rpc_start,mdt_start,tgc_start,csc_start;
	wordIntoBit16(rpc_mdt_start,rpc_start,mdt_start);
	wordIntoBit16(tgc_csc_start,tgc_start,csc_start);
	
	
        LVL2_MUON_CALIBRATION::printWord(stream,run_number);
        stream << "Run number=" << data.run_number() << std::endl;
	LVL2_MUON_CALIBRATION::printWord(stream,lvl1_id);
        stream << "LVL1 ID=" << data.lvl1_id() << std::endl;
	LVL2_MUON_CALIBRATION::printWord(stream,timestamp);
        stream << data.timestamp_str();
	LVL2_MUON_CALIBRATION::printWord(stream,ip_address);
        stream << "IP=" << data.ip_address_str() << std::endl;
	
	LVL2_MUON_CALIBRATION::printWord(stream,l2puid_tmrod);
        stream << "L2PUID=" << data.l2pu_id() << ",  trigger ROD=" << std::hex 
	       << std::setiosflags(std::ios::showbase) 
	       << data.mrod_trigger() << std::dec << std::noshowbase << std::endl;
	
	LVL2_MUON_CALIBRATION::printWord(stream,data_mrod1);
	stream << "data MROD1=" << std::hex 
	       << std::setiosflags(std::ios::showbase)
	       << data.mrod_data(0) << ",  data MROD2=" << data.mrod_data(1) 
	       << std::dec << std::noshowbase << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,data_mrod2);
	stream << "data MROD3=" << std::hex 
	       << std::setiosflags(std::ios::showbase)
	       << data.mrod_data(2) << ",  data MROD4=" << data.mrod_data(3) 
	       << std::dec << std::noshowbase << std::endl;
        
	LVL2_MUON_CALIBRATION::printWord(stream,eta_phi_data);
        stream << "eta=" << data.eta() << ",  phi=" << data.phi() << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,pt_data);
        stream << "pt=" << data.pt() << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,rpc_mdt_start);
        stream << "mdt data at byte " << mdt_start 
	       << ",  rpc data at byte " << rpc_start << std::endl;
	LVL2_MUON_CALIBRATION::printWord(stream,tgc_csc_start);
        stream << "csc data at byte " << csc_start 
	       << ",  tgc data at byte " << tgc_start << std::endl;
        
	LVL2_MUON_CALIBRATION::printWord(stream,payload_size);
        stream << "data size in bytes=" << payload_size << " bytes" 
	       << std::endl;
        
	uint8_t name_size = *(buffer+EV1HDRSIZE);
	for(int i=0;i<name_size/4;++i) {
	    uint32_t word = wordFromLitEndChars(buffer+(14+i)*WRDSIZE);
	    LVL2_MUON_CALIBRATION::printWord(stream,word);
	    if (i<(name_size/4-1)) stream << std::endl;
        }
	stream << "instance name=" << data.name() << std::endl;
    }
    
    
    
    if (data.version()==0) {
	uint32_t eta_phi_data = wordFromLitEndChars(buffer+2*WRDSIZE);
	uint32_t pt_data      = wordFromLitEndChars(buffer+3*WRDSIZE);
	uint32_t payload_size = wordFromLitEndChars(buffer+8*WRDSIZE);
	
	uint32_t word5 = wordFromLitEndChars(buffer+4*WRDSIZE);
	uint32_t word6 = wordFromLitEndChars(buffer+5*WRDSIZE);
        uint32_t word7 = wordFromLitEndChars(buffer+6*WRDSIZE);
        uint32_t word8 = wordFromLitEndChars(buffer+7*WRDSIZE);
	
	trailer      = buffer+payload_size+EV0HDRSIZE;
	
	LVL2_MUON_CALIBRATION::printWord(stream,eta_phi_data);
        stream << "eta=" << data.eta() << ",  phi=" << data.phi() << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,pt_data);
        stream << "pt=" << data.pt() << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,word5);
        stream << "mdt data at byte " << word5 << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,word6);
        stream << "rpc data at byte " << word6 << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,word7);
        stream << "tgc data at byte " << word7 << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,word8);
        stream << "csc data at byte " << word8 << std::endl;
        LVL2_MUON_CALIBRATION::printWord(stream,payload_size);
        stream << "data size in bytes=" << payload_size << " bytes" << std::endl;
    }
 
   
    const MdtCalibFragment* mdt = data.mdt();
    const RpcCalibFragment* rpc = data.rpc();
    const TgcCalibFragment* tgc = data.tgc();
    const CscCalibFragment* csc = data.csc();
    if(mdt) stream << *mdt;
    if(rpc) stream << *rpc;
    if(tgc) stream << *tgc;
    if(csc) stream << *csc;
    
    //coverity[FORWARD_NULL:FALSE]
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(trailer));
    stream << "Trailer tag" << std::endl;
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(lastword));
    stream << "END OF CALIB DATA EVENT,  containing " << tmp.str() << std::endl;
    
    return stream;
}
