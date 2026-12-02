/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUCALDECODE_CALIBEVENT_H
#define MUCALDECODE_CALIBEVENT_H

#include "MuCalDecode/CalibFragment.h"
#include <list>
#include <memory>
#include <string>

namespace LVL2_MUON_CALIBRATION {

class CalibEvent : public CalibData {

    private:
    uint16_t m_version{0};
    uint32_t m_run_number{0};
    uint32_t m_lvl1_id{0};
    uint32_t m_timestamp{0};
    uint32_t m_ip_address{0};
    uint16_t m_l2pu_id{0};

    uint32_t m_mrod_trigger{0};
    uint32_t m_mrod_data[4]{};

    char m_name[100]{};


    float m_eta{0.f};
    float m_phi{0.f};
    float m_pt{0.f};

    std::unique_ptr<MdtCalibFragment> m_mdt;
    std::unique_ptr<RpcCalibFragment> m_rpc;
    std::unique_ptr<TgcCalibFragment> m_tgc;
    std::unique_ptr<CscCalibFragment> m_csc;

    bool m_integrity{false};
    bool m_bufferOvf{true};

    //various implementations of encoding/decoding methods
    uint16_t getVersion(DataBuffer&) const;
    bool checkIntegrity_v0(DataBuffer&) const;
    bool checkIntegrity_v1(DataBuffer&) const;
    void decode_v0(DataBuffer&);
    void decode_v1(DataBuffer&);
    int encode_v0(uint8_t*,uint16_t&) const;
    int encode_v1(uint8_t*,uint16_t&) const;


    public:
    CalibEvent() = default;
    CalibEvent(float,float,float);
    CalibEvent(uint16_t, uint32_t, uint32_t, uint16_t, uint32_t, uint32_t[4],
               const std::string&, float, float, float);
    CalibEvent(const CalibEvent&);
    CalibEvent& operator=(const CalibEvent&) = delete;
    CalibEvent(DataBuffer&);
    ~CalibEvent() = default;


    //access method
    uint16_t    version(void) const;
    uint32_t    run_number(void) const;
    uint32_t    lvl1_id(void) const;
    uint32_t    timestamp(void) const;
    std::string timestamp_str(void) const;
    uint16_t    l2pu_id(void) const;
    uint32_t    ip_address(void) const;
    std::string ip_address_str(void) const;
    uint32_t    mrod_trigger(void) const;
    uint32_t    mrod_data(int) const;

    uint8_t     name_size(void) const;

    std::string name() const;

    float eta() const;
    float phi() const;
    float pt () const;

    const MdtCalibFragment* mdt() const;
    const RpcCalibFragment* rpc() const;
    const TgcCalibFragment* tgc() const;
    const CscCalibFragment* csc() const;

    void operator<<(const MdtCalibFragment&);
    void operator<<(const RpcCalibFragment&);
    void operator<<(const TgcCalibFragment&);
    void operator<<(const CscCalibFragment&);


    // inherited methods
    bool checkIntegrity(DataBuffer&) const;
    bool checkIntegrity() const;
    bool checkOverflow() const;

    bool isValid() const;

    uint16_t size() const;
    uint16_t payload_size() const;
    int dumpWords(uint8_t*,uint16_t&) const;

    friend std::ostream  &operator<< (std::ostream& , const CalibEvent&);

};

std::ostream  &operator<< (std::ostream& , const CalibEvent&);


inline uint16_t CalibEvent::version(void) const      {return m_version;}
inline uint32_t CalibEvent::run_number(void) const   {return m_run_number;}
inline uint32_t CalibEvent::lvl1_id(void) const      {return m_lvl1_id;}
inline uint32_t CalibEvent::timestamp(void) const    {return m_timestamp;}
inline uint16_t CalibEvent::l2pu_id(void) const      {return m_l2pu_id;}
inline uint32_t CalibEvent::ip_address(void) const   {return m_ip_address;}
inline uint32_t CalibEvent::mrod_trigger(void) const {return m_mrod_trigger;}
inline uint32_t CalibEvent::mrod_data(int i) const   {
                         if(i<4&&i>=0) return m_mrod_data[i]; else return 0;}

inline bool     CalibEvent::checkIntegrity() const   { return m_integrity; }
inline bool     CalibEvent::checkOverflow()  const   { return m_bufferOvf; }

inline uint8_t CalibEvent::name_size(void) const {
    uint16_t size = std::string(m_name).length() + 1;
    return size + ((size%4)?(4-size%4):0);
}
inline std::string CalibEvent::name(void) const {return std::string(m_name);}

inline float CalibEvent::eta(void) const { return m_eta; }
inline float CalibEvent::phi(void) const { return m_phi; }
inline float CalibEvent::pt (void) const { return m_pt; }
inline const MdtCalibFragment* CalibEvent::mdt(void) const { return m_mdt.get(); }
inline const RpcCalibFragment* CalibEvent::rpc(void) const { return m_rpc.get(); }
inline const TgcCalibFragment* CalibEvent::tgc(void) const { return m_tgc.get(); }
inline const CscCalibFragment* CalibEvent::csc(void) const { return m_csc.get(); }

}  // end of LVL2_MUON_CALIBRATION namespace


#endif // MUCALDECODE_CALIBEVENT_H
