/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MuCalDecode/CalibData.h"
#include "MuCalDecode/CalibUti.h"

#include <math.h>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <vector>

using namespace LVL2_MUON_CALIBRATION;

namespace {
    // SLB type code of a triplet-strip SLB, as in TgcRawData::SLB_TYPE_TRIPLET_STRIP
    constexpr unsigned SLB_TYPE_TRIPLET_STRIP = 3;
}

std::ostream& LVL2_MUON_CALIBRATION::operator<<(std::ostream& stream, const CalibData* data) {

    uint16_t size = data->size();
    std::vector<uint8_t> buff(size);
    
    uint16_t written = data->dumpWords(buff.data(),size);
    
    stream.write( reinterpret_cast<const char *>(buff.data()),written*sizeof(uint8_t) );
    
    return stream;
    
}



MdtCalibData::MdtCalibData(uint32_t word, uint16_t leadingCoarse, 
                           uint16_t leadingFine, uint16_t trailingCoarse, 
	                   uint16_t trailingFine, uint16_t width, float phi) {
    
    int StationName,StationEta,StationPhi,MultiLayer,Layer,Tube;
    WordIntoMdtId(word,StationName,StationEta,StationPhi,MultiLayer,Layer,Tube);     
   
    if (StationName>=0 && StationPhi!=0) {
        m_id             = word;
        m_leadingCoarse  = leadingCoarse;
        m_leadingFine    = leadingFine;
        m_trailingCoarse = trailingCoarse;
        m_trailingFine   = trailingFine;
        m_width          = width;
	m_phi            = phi;
        m_integrity      = true;
    }
}


MdtCalibData::MdtCalibData(DataBuffer& buffer) {

    if( ( m_integrity = checkIntegrity(buffer) ) ) {   
	uint32_t word{0};
	uint16_t phi{0};
	
	m_id = buffer.value();
	word = buffer.value(1*WRDSIZE);
	wordIntoBit16(word,m_leadingFine,m_leadingCoarse);
	word = buffer.value(2*WRDSIZE);
	wordIntoBit16(word,m_trailingFine,m_trailingCoarse);
	word = buffer.value(3*WRDSIZE);
	wordIntoBit16(word,phi,m_width);
	//word = wordFromLitEndChars(buffer+4*WRDSIZE);
	
	int16_t Phi = phi;
	m_phi = static_cast<float>(Phi)/10000.;
    }
}


bool MdtCalibData::checkIntegrity(DataBuffer& buffer) const {

    int StationName,StationEta,StationPhi,MultiLayer,Layer,Tube;
    uint32_t firstWord = buffer.value();
    WordIntoMdtId(firstWord,StationName,StationEta,StationPhi,MultiLayer,Layer,Tube);
    
    if (StationName==0 && StationEta==0 && StationPhi==0) return false;
    
    uint32_t word4 = buffer.value(3*WRDSIZE);
    uint16_t width{};
    uint16_t phi{};    
    wordIntoBit16(word4,phi,width);
    
    int16_t Phi = phi; 
    float TPhi = static_cast<float>(Phi)/10000.;
    
    if ( TPhi<-M_PI || TPhi>M_PI ) return false;
        
    return true;
}


void
MdtCalibData::getOfflineId(int& StationName, int& StationEta, int& StationPhi,
                           int& MultiLayer, int& Layer, int& Tube) const {
	
    WordIntoMdtId(m_id,StationName,StationEta,StationPhi,MultiLayer,Layer,Tube);
}

int MdtCalibData::dumpWords(uint8_t* buffer,uint16_t& length) const {

    if ( length<this->size() ) return 0;
    
    uint8_t* word1 = buffer;
    uint8_t* word2 = buffer + 1*WRDSIZE;
    uint8_t* word3 = buffer + 2*WRDSIZE;
    uint8_t* word4 = buffer + 3*WRDSIZE;
    
    int16_t phi = static_cast<int>(m_phi*10000.);
    
    charsFromLitEndWord(m_id,word1);
    charsFromLitEndWord(bit16IntoWord(m_leadingFine,m_leadingCoarse),word2); 
    charsFromLitEndWord(bit16IntoWord(m_trailingFine,m_trailingCoarse),word3); 
    charsFromLitEndWord(bit16IntoWord(phi,m_width),word4);
    
    length -= this->size();
    return this->size();
}


std::ostream  &LVL2_MUON_CALIBRATION::operator<<(std::ostream& stream,const MdtCalibData& data) {

    if( !data.checkIntegrity() ) {
      stream << "..........  next " << data.size() 
             << " MdtCalibData bytes corrupted" << std::endl;
      return stream;
    }
    
    int StationName{};
    int StationEta{};
    int StationPhi{};
    int MultiLayer{};
    int Layer{};
    int Tube{};
    
    data.getOfflineId(StationName,StationEta,StationPhi,MultiLayer,Layer,Tube);
    
    uint16_t size = data.size();
    std::vector<uint8_t> buffer_vec(size);
    uint8_t* buffer = buffer_vec.data();
    
    data.dumpWords(buffer,size);
 

    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer));
    stream << "  Tube at Name/Eta/Phi/Mul/Lay/Tube = "
           << "/" << StationName << "/" << StationEta << "/" << StationPhi
           << "/" << MultiLayer  << "/" << Layer      << "/" << Tube
           << std::endl;
    
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+1*WRDSIZE));
    stream << "    Leading edge: coarse time=" << data.leadingCoarse() 
           << ",  fine time=" << data.leadingFine() << std::endl;
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+2*WRDSIZE));   
    stream << "    Trailing edge: coarse time=" << data.trailingCoarse() 
           << ",  fine time=" << data.trailingFine() << std::endl;
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+3*WRDSIZE));
    stream << "    Width =" << data.width() 
           << ",  Phi=" << data.phi() << std::endl;

    return stream;
}




RpcCalibData::RpcCalibData(uint16_t onlineId, uint16_t fel1Id, uint16_t febcId,
                           uint16_t crc): m_onlineId(onlineId),m_fel1Id(fel1Id),
		                          m_febcId(febcId),m_crc(crc),
                                          m_integrity(true) {

    if ( (m_onlineId&0xfff8) != 0x0) {m_onlineId = 0x0; m_integrity = false;}
    if ( (m_fel1Id&  0xfe00) != 0x0) {m_fel1Id = 0x0;   m_integrity = false;}
    if ( (m_febcId&  0xf000) != 0x0) {m_febcId = 0x0;   m_integrity = false;}
    if ( (m_crc&     0xff00) != 0x0) {m_crc = 0x0;      m_integrity = false;}
}

RpcCalibData::RpcCalibData(DataBuffer& buffer) {
    
    if( ( m_integrity = checkIntegrity(buffer) ) ) {   
	uint32_t word1 = buffer.value();
	uint32_t word2 = buffer.value(1*WRDSIZE);
	uint16_t data1{0};
	
	wordIntoBit16(word1,m_febcId,data1);
	m_onlineId = data1 >> 13;
	m_fel1Id   = data1 & 0x1ff;
	
	uint16_t num = hitNum();
	
	wordIntoBit16(word2,num,m_crc);
	
	for(uint16_t i=0;i<num/2+num%2;++i) {
	    uint32_t word = buffer.value((2+i)*WRDSIZE);
	    uint16_t hit1 = 0x0;
	    uint16_t hit2 = 0x0;
	    wordIntoBit16(word,hit2,hit1);
	    m_hits.push_back(hit1);
	    if(m_hits.size()<num) m_hits.push_back(hit2);
	}
    }
}

bool RpcCalibData::checkIntegrity(DataBuffer& buffer) const {

    uint32_t word2 = buffer.value(1*WRDSIZE);
    uint16_t crc{};
    uint16_t hitNum{};    
    wordIntoBit16(word2,hitNum,crc);
        
    for (uint16_t i=0;i<hitNum/2+hitNum%2;++i) {
        uint32_t word = buffer.value((2+i)*WRDSIZE);
	if(word==0x0) return false;
	
	uint16_t hit1 = 0x0;
	uint16_t hit2 = 0x0;
	wordIntoBit16(word,hit2,hit1);
	uint16_t test;
	test = (hit1 >> 5) & 0x7;
	if(test>7) return false;
	test = (hit2 >> 5) & 0x7;
	if(test>7) return false;
    }
        
    return true;
}

void
RpcCalibData::getHit(uint16_t bcid, uint16_t time, uint16_t ijk, uint16_t ch) {

    if (ijk==7) return;
    uint16_t data{};
    if( RpcHitIntoBit16(bcid,time,ijk,ch,0,0,data) ) m_hits.push_back(data);		     
}

void
RpcCalibData::getHit(uint16_t bcid, uint16_t time, uint16_t ijk, uint16_t ovl, uint16_t thr) {

    if (ijk < 7) return;
    uint16_t data{};
    if( RpcHitIntoBit16(bcid,time,ijk,0,ovl,thr,data) ) m_hits.push_back(data);		     
}

bool 
RpcCalibData::giveHit (uint16_t  num, uint16_t& bcid, uint16_t&time, 
                                      uint16_t& ijk, uint16_t& channel, 
				      uint16_t& ovl, uint16_t& th) const {
    if(num > hitNum()-1) return false;
    std::list<uint16_t>::const_iterator it = m_hits.begin();
    for(int i=0;i<num;++i) ++it;
    Bit16IntoRpcHit (*it,bcid,time,ijk,channel,ovl,th);
    return true;
}

int RpcCalibData::dumpWords(uint8_t* buffer, uint16_t& length) const {
    const auto nHits = m_hits.size();
    const auto nWords = 2 + nHits / 2 + nHits % 2;
    if (!buffer || nWords > length / WRDSIZE) {
        return 0;
    }
    const auto nBytes = static_cast<uint16_t>(nWords * WRDSIZE);
    const auto data1 = static_cast<uint16_t>((m_onlineId << 13) | m_fel1Id);
    charsFromLitEndWord(bit16IntoWord(m_febcId, data1), buffer);
    charsFromLitEndWord(bit16IntoWord(static_cast<uint16_t>(nHits), m_crc),
                        buffer + WRDSIZE);
    buffer += 2 * WRDSIZE;
    const auto end = m_hits.cend();
    for (auto hit = m_hits.cbegin(); hit != end; buffer += WRDSIZE) {
        const uint16_t first = *hit++;
        const uint16_t second = hit != end ? *hit++ : uint16_t{0};
        charsFromLitEndWord(bit16IntoWord(second, first), buffer);
    }
    length -= nBytes;
    return nBytes;
}

std::ostream  &LVL2_MUON_CALIBRATION::operator<<(std::ostream& stream,const RpcCalibData& data) {

    if ( !data.checkIntegrity() ) {
      stream << "..........  next " << data.size() 
             << " RpcCalibData bytes corrupted" << std::endl;
      return stream;
    }
    uint16_t size = data.size();
    std::vector<uint8_t> buffer_vec(size);
    uint8_t* buffer = buffer_vec.data();
    
    data.dumpWords(buffer,size);
 

    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer));
    stream << "  CMAID = " << data.onlineId() << ",  FEL1ID = " << std::hex
           << data.fel1Id() << ",  FEBCID = " << data.febcId() << std::dec
	   << std::endl;
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+1*WRDSIZE));
    stream << "  CRC = " << data.crc() << ",  HitNum = " << data.hitNum()
           << std::endl;
    
    uint8_t* dataword = buffer + 2*WRDSIZE;
    uint16_t hitNum   = data.hitNum();
    uint16_t datasize = hitNum/2 + hitNum%2;

    for(uint16_t i=0;i<datasize;++i) {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(dataword+i*WRDSIZE));
        
	uint16_t bcid  = 0x0;
	uint16_t time  = 0x0;
	uint16_t ijk   = 0x0;
	uint16_t strip = 0x0;
 	uint16_t ovl   = 0x0;
	uint16_t thr   = 0x0;
	
	if( data.giveHit(i*2,bcid,time,ijk,strip,ovl,thr) ) {
	    if(ijk!=7) stream << "    BC=" << bcid << ",TI=" << time 
	                      << ",ijk=" << ijk << ",CH=" << std::setw(2) 
			      << strip << "     | ";
            else       stream << "    BC=" << bcid << ",TI=" << time 
	                      << ",ijk=" << ijk << ",OV=" << ovl 
			      << ",TH=" << thr << " | ";
	} else {
	    stream << "                          | ";
	}
	
	if( data.giveHit(i*2+1,bcid,time,ijk,strip,ovl,thr) ) {
	    if(ijk!=7) stream << "BC=" << bcid << ",TI=" << time 
	                      << ",ijk=" << ijk
	                      << ",CH=" << std::setw(2) << strip;
            else       stream << "BC=" << bcid << ",TI=" << time 
	                      << ",ijk=" << ijk << ",OV=" << ovl 
			      << ",TH=" << thr;
	} 
	
	stream  << std::endl;
    }
    
    return stream;
}


TgcCalibData::TgcCalibData(DataBuffer& buffer) {

    if( ( m_integrity = checkIntegrity(buffer) ) ) 
    {   
        unsigned int iBs = 0;
        TGC_BYTESTREAM_FRAGMENTCOUNT counter;
        for (unsigned int iCnt = 0; iCnt < 7; iCnt++)
        {
            fromBS32(buffer.value(iBs*WRDSIZE), counter);
            if (counter.id == (m_counters[iCnt]).id)
            {
                (m_counters[iCnt]).count = counter.count;
                iBs++;
            }
        }
	     
	for (unsigned int iCnt = 0; iCnt < 7; iCnt++)
        {
            if (m_counters[iCnt].count == 0) continue;
	    uint32_t word = 0x0;
            switch ( (m_counters[iCnt]).id )
            {
                case 1: // Raw data format: ignore
                {
                    for (unsigned iFrag = 0; iFrag < m_counters[iCnt].count; iFrag++)
                    {
                        iBs++;
                    }
                    break;
                }

                case 2: // TgcRawData::TYPE_HIT
                {
                    for (unsigned iFrag = 0; iFrag < m_counters[iCnt].count; iFrag++)
                    {
                        fromBS32(buffer.value(WRDSIZE*iBs), word);
			m_readout_hit.push_back(word);
			iBs++;
                    }
                    break;
                }
                
		case 3: // TgcRawData::TYPE_TRACKLET
                {
		    TGC_BYTESTREAM_READOUTTRIPLETSTRIP rostrip;
                    for (unsigned iFrag = 0; iFrag < m_counters[iCnt].count; iFrag++)
                    {
                        fromBS32(buffer.value(iBs*WRDSIZE), rostrip);
			fromBS32(buffer.value(iBs*WRDSIZE), word);
                        if (rostrip.slbType == SLB_TYPE_TRIPLET_STRIP)
                        {
                            m_readout_triplet_strip.push_back(word);
                        }
                        else
                        {
                            m_readout_tracklet.push_back(word);
                        }
                        iBs++;
                    }
                    break;
                }
                
		case 8: // TgcRawData::TYPE_HIPT
                {
                    for (unsigned iFrag = 0; iFrag < m_counters[iCnt].count; iFrag++)
                    {
                        fromBS32(buffer.value(iBs*WRDSIZE), word);
			m_readout_hipt.push_back(word);
                        iBs++;
                    }
                    break;
                }
                
		case 9: // TgcRawData::TYPE_SL
                {
                    for (unsigned iFrag = 0; iFrag < m_counters[iCnt].count; iFrag++)
                    {
                        fromBS32(buffer.value(iBs*WRDSIZE), word);
			m_readout_sl.push_back(word);
		        iBs++;
                    }
                    break;
                }
                default:
		break;
            
            }
        }
    }
}

void 
TgcCalibData::getHit(const TGC_BYTESTREAM_READOUTHIT roh,
                     const TGC_BYTESTREAM_READOUTTRIPLETSTRIP tps,
		     const TGC_BYTESTREAM_READOUTTRACKLET rot,
		     const TGC_BYTESTREAM_HIPT hpt,
		     const TGC_BYTESTREAM_SL sl)
{
    *this << roh;
    *this << tps;
    *this << rot;
    *this << hpt;
    *this << sl;
}


TgcCalibData& 
TgcCalibData::operator<<(TGC_BYTESTREAM_READOUTHIT roh)
{
    uint32_t word = toBS32(roh);
    if (word != 0x0) 
    {
        (m_counters[1]).count++;
	m_readout_hit.push_back(word);
    }
    return *this;
}

TgcCalibData& 
TgcCalibData::operator<<(TGC_BYTESTREAM_READOUTTRIPLETSTRIP rot)
{
    uint32_t word = toBS32(rot);
    if (word != 0x0) 
    {
        (m_counters[2]).count++;
	m_readout_triplet_strip.push_back(word);
    }
    return *this;
}

TgcCalibData& 
TgcCalibData::operator<<(TGC_BYTESTREAM_READOUTTRACKLET rot)
{    
    uint32_t word = toBS32(rot);
    if (word != 0x0) 
    {
        (m_counters[2]).count++;
	m_readout_tracklet.push_back(word);
    }
    return *this;
}

TgcCalibData& 
TgcCalibData::operator<<(TGC_BYTESTREAM_HIPT hpt)
{    
    uint32_t word = toBS32(hpt);
    if (word != 0x0) 
    {
        (m_counters[5]).count++;
	m_readout_hipt.push_back(word);
    }
    return *this;
}

TgcCalibData& 
TgcCalibData::operator<<(TGC_BYTESTREAM_SL sl)
{    
    uint32_t word = toBS32(sl);
    if (word != 0x0) 
    {
        (m_counters[6]).count++;
	m_readout_sl.push_back(word);
    }
    return *this;
}
    
    
    
std::list<TGC_BYTESTREAM_READOUTHIT> 
TgcCalibData::readoutHit (void) const 
{
    std::list<TGC_BYTESTREAM_READOUTHIT> roh_list;
    
    std::list<uint32_t>::const_iterator it;
    for(it=m_readout_hit.begin();it!=m_readout_hit.end();++it)
    {
        TGC_BYTESTREAM_READOUTHIT roh;
        fromBS32(*it,roh);
        roh_list.push_back(roh);
    }
    
    return roh_list;
}

std::list<TGC_BYTESTREAM_READOUTTRIPLETSTRIP> 
TgcCalibData::readoutTripletStrip() const
{
    std::list<TGC_BYTESTREAM_READOUTTRIPLETSTRIP> tp_list;
    
    std::list<uint32_t>::const_iterator it;
    for(it=m_readout_triplet_strip.begin();it!=m_readout_triplet_strip.end();++it)
    {
        TGC_BYTESTREAM_READOUTTRIPLETSTRIP tp;
        fromBS32(*it,tp);
        tp_list.push_back(tp);
    }
    
    return tp_list;
}

std::list<TGC_BYTESTREAM_READOUTTRACKLET> 
TgcCalibData::readoutTracklet() const
{
    std::list<TGC_BYTESTREAM_READOUTTRACKLET> trk_list;
    
    std::list<uint32_t>::const_iterator it;
    for(it=m_readout_tracklet.begin();it!=m_readout_tracklet.end();++it)
    {
        TGC_BYTESTREAM_READOUTTRACKLET trk;
        fromBS32(*it,trk);
        trk_list.push_back(trk);
    }
    
    return trk_list;
}
    
std::list<TGC_BYTESTREAM_HIPT>
TgcCalibData::readoutHipt() const
{
    std::list<TGC_BYTESTREAM_HIPT> hpt_list;
    
    std::list<uint32_t>::const_iterator it;
    for(it=m_readout_hipt.begin();it!=m_readout_hipt.end();++it)
    {
        TGC_BYTESTREAM_HIPT hpt;
        fromBS32(*it,hpt);
        hpt_list.push_back(hpt);
    }
    
    return hpt_list;
}

std::list<TGC_BYTESTREAM_SL>
TgcCalibData::readoutSL() const
{
    std::list<TGC_BYTESTREAM_SL> sl_list;
    
    std::list<uint32_t>::const_iterator it;
    for(it=m_readout_sl.begin();it!=m_readout_sl.end();++it)
    {
        TGC_BYTESTREAM_SL sl;
        fromBS32(*it,sl);
        sl_list.push_back(sl);
    }
    
    return sl_list;
}


bool TgcCalibData::checkIntegrity(DataBuffer& buffer) const
{
    unsigned int iBs = 0;
    
    TGC_BYTESTREAM_FRAGMENTCOUNT counters[7] = {
        {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 8}, {0, 9}
    };
    
    TGC_BYTESTREAM_FRAGMENTCOUNT counter;
    
    for (unsigned int iCnt = 0; iCnt < 7; iCnt++)
    {
        fromBS32(buffer.value(iBs*WRDSIZE), counter);
        if (counter.id == (counters[iCnt]).id)
        {
            (counters[iCnt]).count = counter.count;
            iBs++;
        }
    }
            
    return true;
}


int TgcCalibData::dumpWords(uint8_t* buffer,uint16_t& lenght) const 
{
    if ( lenght<this->size() ) return 0;
    unsigned int iBs = 0;
    
    for (unsigned int iCnt = 0; iCnt < 7; iCnt++)
    {
        if ((m_counters[iCnt]).count > 0)
        {
	    charsFromLitEndWord(toBS32(m_counters[iCnt]),buffer+iBs*WRDSIZE);
	    iBs++; lenght -= WRDSIZE;
        }
    }

    // Cross check for wrong buffer size
    unsigned int act_size = (m_readout_hit.size() + m_readout_triplet_strip.size() + 
		 m_readout_tracklet.size() + m_readout_hipt.size() + m_readout_sl.size()) * WRDSIZE;
    if (static_cast<unsigned int> (lenght)<act_size)
      return 0;

    std::list<uint32_t>::const_iterator roh;
    for(roh=m_readout_hit.begin();roh!=m_readout_hit.end();++roh) 
    {
        charsFromLitEndWord(*roh,buffer+iBs*WRDSIZE);
        iBs++;
    }
    std::list<uint32_t>::const_iterator tps;
    for(tps=m_readout_triplet_strip.begin();tps!=m_readout_triplet_strip.end();++tps) 
    {
        charsFromLitEndWord(*tps,buffer+iBs*WRDSIZE);
        iBs++;
    }
    std::list<uint32_t>::const_iterator rot;
    for(rot=m_readout_tracklet.begin();rot!=m_readout_tracklet.end();++rot) 
    {
        charsFromLitEndWord(*rot,buffer+iBs*WRDSIZE);
        iBs++;
    }
    std::list<uint32_t>::const_iterator hpt;
    for(hpt=m_readout_hipt.begin();hpt!=m_readout_hipt.end();++hpt) 
    {
        charsFromLitEndWord(*hpt,buffer+iBs*WRDSIZE);
        iBs++;
    }
    std::list<uint32_t>::const_iterator sl;
    for(sl=m_readout_sl.begin();sl!=m_readout_sl.end();++sl) 
    {
        charsFromLitEndWord(*sl,buffer+iBs*WRDSIZE);
        iBs++;
    }
    
    lenght -= act_size;
    return this->size();
}

std::ostream  &LVL2_MUON_CALIBRATION::operator<<(std::ostream& stream,const TgcCalibData& data) {

    if ( !data.checkIntegrity() ) {
      stream << "..........  next " << data.size() 
             << " TgcCalibData bytes corrupted" << std::endl;
      return stream;
    }

    uint16_t size = data.size();
    if (size==0) return stream;
    
    std::vector<uint8_t> buffer_vec(size);
    uint8_t* buffer = buffer_vec.data();
    if (data.dumpWords(buffer,size) == 0) return stream;
    
    unsigned int iBs = 0;
    TGC_BYTESTREAM_FRAGMENTCOUNT counter;
    std::vector<TGC_BYTESTREAM_FRAGMENTCOUNT> data_counters;

    data_counters.insert(data_counters.end(),data.counters().begin(),data.counters().end());
    
    for (unsigned int iCnt = 0; iCnt < 7; iCnt++)
    {
	uint32_t counter_word = wordFromLitEndChars(buffer+iBs*WRDSIZE);
        fromBS32(counter_word, counter);
        if (counter.id == (data_counters[iCnt]).id)
        {
	    std::ostringstream tag;
	    switch ((data_counters[iCnt]).id)
	    {
	        case 2 : tag << " READOUT_HIT words"; break;
	        case 3 : tag << " TRACKLET words"; break;
	        case 8 : tag << " HIPT words"; break;
	        case 9 : tag << " SL words"; break;
	    }
	    
	    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE));
            stream << "  " << (data_counters[iCnt]).count << tag.str() << std::endl;
            iBs++;
        }
    }
    
    
    std::list<uint32_t>::const_iterator roh;
    for(roh=data.readout_hit().begin();roh!=data.readout_hit().end();++roh) 
    {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE));
        stream << "  READOUT HIT" << std::endl;
	TGC_BYTESTREAM_READOUTHIT ROH;
	fromBS32(wordFromLitEndChars(buffer+iBs*WRDSIZE), ROH);
	iBs++;
    }
    std::list<uint32_t>::const_iterator tps;
    for(tps=data.readout_triplet_strip().begin();tps!=data.readout_triplet_strip().end();++tps) 
    {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE));
        stream << "  READOUT TRIPLET STRIP" << std::endl;
	iBs++;
    }
    std::list<uint32_t>::const_iterator rot;
    for(rot=data.readout_tracklet().begin();rot!=data.readout_tracklet().end();++rot) 
    {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE));
        stream << "  READOUT TRACKLET" << std::endl;
	iBs++;
    }
    std::list<uint32_t>::const_iterator hpt;
    for(hpt=data.readout_hipt().begin();hpt!=data.readout_hipt().end();++hpt) 
    {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE));
        stream << "  READOUT HIPT" << std::endl;
	iBs++;
    }
    std::list<uint32_t>::const_iterator sl;
    for(sl=data.readout_sl().begin();sl!=data.readout_sl().end();++sl) 
    {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE));
        stream << "  READOUT SL" << std::endl;
	iBs++;
    }
    
    return stream;
}



CscCalibData::CscCalibData(DataBuffer& data) {

   if( (m_integrity = checkIntegrity(data)) ) {
       uint32_t rod_payload_bytes = data.value();
       for(uint32_t i=0;i<rod_payload_bytes;i+=4) {
           *this << data.value(i+1*WRDSIZE);
       }
   }
}

CscCalibData& CscCalibData::operator<<(const uint32_t data_word) {
    m_rod_words.push_back(data_word);
    return *this;
}

bool
CscCalibData::checkIntegrity(DataBuffer& buffer) const {
    
    uint32_t rod_payload_bytes = buffer.value();
    uint32_t trailer      = buffer.value(rod_payload_bytes+  WRDSIZE);
    uint32_t word_counter = buffer.value(rod_payload_bytes+2*WRDSIZE);
    
    if(trailer != TRLTAG   || 
       rod_payload_bytes%4 || 
       rod_payload_bytes/4!= word_counter ) return false;
    
    return true;
}

int 
CscCalibData::dumpWords(uint8_t* buffer, uint16_t& lenght) const {
    
    if ( lenght<this->size() ) return 0;
    
    uint32_t payload_bytes = m_rod_words.size()*WRDSIZE;
    uint32_t payload_count = m_rod_words.size();
    
    charsFromLitEndWord(payload_bytes,buffer);
    
    unsigned int iBs = 0;
    std::list<uint32_t>::const_iterator rod;
    for (rod=m_rod_words.begin();rod!=m_rod_words.end();++rod)
    {    
        charsFromLitEndWord(*rod,buffer+iBs*WRDSIZE+WRDSIZE);
        iBs++;
    }
    
    charsFromLitEndWord(TRLTAG,buffer+iBs*WRDSIZE+WRDSIZE);
    charsFromLitEndWord(payload_count,buffer+(iBs+1)*WRDSIZE+WRDSIZE);
    
    lenght -= this->size();
    return this->size();
}

std::ostream  &LVL2_MUON_CALIBRATION::operator<<(std::ostream& stream,const CscCalibData& data) {

    if ( !data.checkIntegrity() ) {
      stream << "..........  next " << data.size() 
             << " CscCalibData bytes corrupted" << std::endl;
      return stream;
    }

    uint16_t size = data.size();
    if (size==0) return stream;
    
    std::vector<uint8_t> buffer_vec(size);
    uint8_t* buffer = buffer_vec.data();
    data.dumpWords(buffer,size);
        
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer));
    stream << "  CSC ROD data fragment size in bytes = " 
           << data.rod_words().size()*4 << std::endl;
    
    unsigned int iBs = 0;
    std::list<uint32_t>::const_iterator rod;
    for(rod=data.rod_words().begin();rod!=data.rod_words().end();++rod) 
    {
        LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE + WRDSIZE));
        stream << "  CSC ROD DATA WORD" << std::endl;
	iBs++;
    }
    
        
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+iBs*WRDSIZE+WRDSIZE));
    stream << "  Trailer tag" << std::endl;
    
    LVL2_MUON_CALIBRATION::printWord(stream,wordFromLitEndChars(buffer+(iBs+1)*WRDSIZE+WRDSIZE));
    stream << "  End of the CSC ROD data fragment, number of ROD fragment words = " 
           << data.rod_words().size() << std::endl;
    
    return stream;
}
