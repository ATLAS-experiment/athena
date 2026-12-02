/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUCALDECODE_CALIBFRAGMENT_H
#define MUCALDECODE_CALIBFRAGMENT_H

#include <fstream>
#include <list>
#include "MuCalDecode/CalibData.h"


namespace LVL2_MUON_CALIBRATION {

class MdtCalibFragment : public CalibData {

    private:
    std::list<MdtCalibData> m_data;

    bool m_integrity{false};

    public:
    MdtCalibFragment() = default;
    MdtCalibFragment(DataBuffer&);


    // access methods
    const std::list<MdtCalibData>& data() const;
    MdtCalibFragment& operator<<(const MdtCalibData&);


    // inherited methods
    bool checkIntegrity(DataBuffer&) const;
    bool checkIntegrity() const;

    bool isValid() const;

    uint16_t size() const;
    int dumpWords(uint8_t*,uint16_t&) const;

    friend std::ostream  &operator<<(std::ostream& ,const MdtCalibFragment&);
};

std::ostream  &operator<<(std::ostream& ,const MdtCalibFragment&);

inline bool MdtCalibFragment::checkIntegrity() const { return m_integrity; }
inline const std::list<MdtCalibData>& MdtCalibFragment::data(void) const { return m_data; }
inline uint16_t MdtCalibFragment::size(void) const {
    uint16_t size = MDTHDRSIZE+TRLSIZE;
    MdtCalibData tmp;
    size += m_data.size() * tmp.size();
    return size;
}


class RpcCalibFragment : public CalibData {

    private:
    uint16_t m_subsystemId{0};
    uint16_t m_sectorId{0};
    uint16_t m_padId{0};
    uint16_t m_status{0};
    uint16_t m_error_code{0};

    std::list<RpcCalibData> m_data;

    bool m_integrity{false};

    public:
    RpcCalibFragment() = default;
    RpcCalibFragment(uint16_t subsystemId,uint16_t sectorId,uint16_t padId,
                     uint16_t status, uint16_t error_code);
    RpcCalibFragment(DataBuffer&);


    // access methods
    uint16_t subsystemId() const;
    uint16_t sectorId() const;
    uint16_t padId() const;
    uint16_t status() const;
    uint16_t error_code () const;
    const std::list<RpcCalibData>& data() const;

    RpcCalibFragment& operator<<(const RpcCalibData&);


    // inherited methods
    bool checkIntegrity(DataBuffer&) const;
    bool checkIntegrity() const;

    bool isValid() const;

    uint16_t size() const;
    int dumpWords(uint8_t*,uint16_t&) const;

    friend std::ostream  &operator<<(std::ostream& ,const RpcCalibFragment&);
};

std::ostream  &operator<<(std::ostream& ,const RpcCalibFragment&);

inline uint16_t RpcCalibFragment::subsystemId(void) const {return m_subsystemId;}
inline uint16_t RpcCalibFragment::sectorId(void) const {return m_sectorId;}
inline uint16_t RpcCalibFragment::padId(void) const {return m_padId;}
inline uint16_t RpcCalibFragment::status(void) const {return m_status;}
inline uint16_t RpcCalibFragment::error_code(void) const {return m_error_code;}
inline const std::list<RpcCalibData>& RpcCalibFragment::data(void) const { return m_data; }
inline bool     RpcCalibFragment::checkIntegrity() const { return m_integrity; }
inline bool     RpcCalibFragment::isValid() const { return m_integrity; }
inline uint16_t RpcCalibFragment::size(void) const {
    uint16_t size = RPCHDRSIZE+TRLSIZE;
    for (const RpcCalibData& matrix : m_data) size += matrix.size();
    return size;
}

class TgcCalibFragment : public CalibData {

    private:
    uint16_t m_systemId{0};
    uint16_t m_subsystemId{0};
    uint16_t m_rdoId{0};
    uint16_t m_RoInumber{0};

    std::list<TgcCalibData> m_data;

    bool m_integrity{false};

    public:
    TgcCalibFragment() = default;
    TgcCalibFragment(uint16_t systemId, uint16_t subsystemId, uint16_t rdoId,
                     uint16_t roiNumber);
    TgcCalibFragment(DataBuffer&);


    // access methods
    uint16_t systemId() const;
    uint16_t subsystemId() const;
    uint16_t rdoId() const;
    uint16_t roiNumber() const;

    const std::list<TgcCalibData>& data() const;

    TgcCalibFragment& operator<<(const TgcCalibData&);


    // inherited methods
    bool checkIntegrity(DataBuffer&) const;
    bool checkIntegrity() const;

    bool isValid() const;

    uint16_t size() const;
    int dumpWords(uint8_t*,uint16_t&) const;

    friend std::ostream  &operator<<(std::ostream& ,const TgcCalibFragment&);
};

std::ostream  &operator<<(std::ostream& ,const TgcCalibFragment&);

inline uint16_t TgcCalibFragment::systemId(void) const {return m_systemId;}
inline uint16_t TgcCalibFragment::subsystemId(void) const {return m_subsystemId;}
inline uint16_t TgcCalibFragment::rdoId(void) const {return m_rdoId;}
inline uint16_t TgcCalibFragment::roiNumber(void) const {return m_RoInumber;}
inline const std::list<TgcCalibData>& TgcCalibFragment::data(void) const { return m_data; }

inline bool TgcCalibFragment::checkIntegrity() const { return m_integrity; }
inline bool TgcCalibFragment::isValid() const { return m_integrity; }

inline uint16_t TgcCalibFragment::size(void) const {
    uint16_t size = TGCHDRSIZE+TRLSIZE;
    for (const TgcCalibData& rod : m_data) size += rod.size();
    return size;
}

class CscCalibFragment : public CalibData {

    private:

    std::list<CscCalibData> m_data;

    bool m_integrity{false};

    public:
    CscCalibFragment() = default;
    CscCalibFragment(DataBuffer&);


    // access methods
    const std::list<CscCalibData>& data() const;

    CscCalibFragment& operator<<(const CscCalibData&);


    // inherited methods
    bool checkIntegrity(DataBuffer&) const;
    bool checkIntegrity() const;

    bool isValid() const;

    uint16_t size() const;
    int dumpWords(uint8_t*,uint16_t&) const;

    friend std::ostream  &operator<<(std::ostream& ,const CscCalibFragment&);
};

std::ostream  &operator<<(std::ostream& ,const CscCalibFragment&);

inline const std::list<CscCalibData>& CscCalibFragment::data(void) const { return m_data; }

inline bool CscCalibFragment::checkIntegrity() const { return m_integrity; }

inline uint16_t CscCalibFragment::size(void) const {
    uint16_t size = CSCHDRSIZE+TRLSIZE;
    for (const CscCalibData& rod : m_data) size += rod.size();
    return size;
}
}  // end of namespace LVL2_MUON_CALIBRATION
#endif // MUCALDECODE_CALIBFRAGMENT_H
