/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUONCSC_CNVTOOLS_CSCRDOCONTRAWEVENTTOOL_H
#define MUONCSC_CNVTOOLS_CSCRDOCONTRAWEVENTTOOL_H



#include "AthenaBaseComps/AthAlgTool.h"
#include "ByteStreamCnvSvcBase/IByteStreamCnvSvc.h"
#include "ByteStreamCnvSvcBase/FullEventAssembler.h"
#include "ByteStreamData/RawEvent.h"
#include "CSC_Hid2RESrcID.h"
#include "CSCcabling/CSCcablingSvc.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonCSC_CnvTools/ICSC_RDOtoByteStreamTool.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include <string>


namespace Muon {
    /*
      An AlgTool to provide conversion between CSC RDO <---> ByteStream,
      and fill it in RawEvent.

      @author Ketevi A. Assamagan BNL December 27 2003
    */
    class CscRdoContByteStreamTool : public extends<AthAlgTool, ICSC_RDOtoByteStreamTool> {
    public:
        /** constructor
         */
        using base_class::base_class;

        virtual ~CscRdoContByteStreamTool() = default;

        virtual StatusCode initialize() override;

        /** to read the cosmic data */
        virtual bool isCosmic() const override { return m_isCosmic; }

        /** for the old cosmic data before the ROB id=ROD id fix */
        virtual bool isOldCosmic() const override { return m_isOldCosmic; }

        virtual StatusCode convert(const CscRawDataContainer* cont, MsgStream& log) const override;

    private:
        CSC_Hid2RESrcID m_hid2re;
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

        ServiceHandle<IByteStreamCnvSvc> m_byteStreamCnvSvc{this, "ByteStreamCnvSvc", "ByteStreamCnvSvc"};

        ServiceHandle<CSCcablingSvc> m_cabling{this, "CablingSvc", "CSCcablingSvc"};

        Gaudi::Property<uint16_t> m_rodVersion{this, "RODVersion", 0x0200};
        Gaudi::Property<bool> m_isCosmic{this, "IsCosmicData", false};
        Gaudi::Property<bool> m_isOldCosmic{this, "IsOldCosmicData", false};
    };
}  // namespace Muon

#endif
