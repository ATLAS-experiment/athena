/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "../MmByteStreamDecoderTool.h"
#include "../MmDigitToRdoAlg.h"
#include "../MmRdoToDigitAlg.h"
#include "../sTgcByteStreamDecoderTool.h"
#include "../sTgcDigitToRdoAlg.h"
#include "../sTgcRdoToDigitAlg.h"
#include "../NswRdoCompareAlg.h"
#include "../NswRdoRoundTripTestAlg.h"
#include "../NswRdoSeededDecodingTestAlg.h"
#include "../NswRdoTestDigitMakerAlg.h"

DECLARE_COMPONENT(MuonR4::MmDigitToRdoAlg)
DECLARE_COMPONENT(MuonR4::MmRdoToDigitAlg)
DECLARE_COMPONENT(MuonR4::sTgcDigitToRdoAlg)
DECLARE_COMPONENT(MuonR4::sTgcRdoToDigitAlg)
DECLARE_COMPONENT(MuonR4::NswRdoCompareAlg)
DECLARE_COMPONENT(MuonR4::NswRdoRoundTripTestAlg)
DECLARE_COMPONENT(MuonR4::NswRdoTestDigitMakerAlg)
DECLARE_COMPONENT(MuonR4::MmByteStreamDecoderTool)
DECLARE_COMPONENT(MuonR4::sTgcByteStreamDecoderTool)
DECLARE_COMPONENT(MuonR4::NswRdoSeededDecodingTestAlg)
