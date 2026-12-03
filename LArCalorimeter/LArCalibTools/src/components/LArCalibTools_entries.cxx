#include "../LArAutoCorr2Ntuple.h"
#include "../LArAverages2Ntuple.h"
#include "../LArAccumulatedDigits2Ntuple.h"
#include "../LArDigits2Ntuple.h"
#include "../LArOFC2Ntuple.h"
#include "../LArShape2Ntuple.h"
#include "../LArPedestals2Ntuple.h"
#include "../LArRamps2Ntuple.h"
#include "../LArReadParamsFromFile.h"
#include "../LAruA2MeV2Ntuple.h"
#include "../LArCaliWaves2Ntuple.h"
#include "../LArPhysWaves2Ntuple.h"
#include "../LArWFParams2Ntuple.h"
#include "../LArParams2Ntuple.h"
#include "../LArPhysWaveFromTuple.h"
#include "../LArCaliWaveFromTuple.h"
#include "../LArPhysWaveFromStdNtuple.h"
#include "../LArPhysWaveFromAscii.h"
#include "../LArShapeFromStdNtuple.h"
#include "../LArAutoCorrFromStdNtuple.h"
#include "../LArParamsFromStdNtuple.h"
#include "../LArOFCBin_PhysCaliTdiffFromStdNtuple.h"
#include "../LArMphysOverMcalFromTuple.h"
#include "../LArMphysOverMcal2Ntuple.h"
#include "../LArHVScaleCorr2Ntuple.h"
#include "../LArBlockCorrections.h"
#include "../CaloCellGroup2Ntuple.h"
#include "../LArFEBTemp2Ntuple.h"
#include "../ForceLoadCondObj.h"
#include "../LArFebTimeOffset2Ntuple.h"
#include "../LArGainThresholds2Ntuple.h"
#include "../LArPhysCaliTDiffAlg.h"
#include "../LArOFCBinAlg.h"
#include "../LArDSPThresholds2Ntuple.h"
#include "../CaloCondBlob2Ntuple.h"
#include "../LArCompleteToFlat.h"
#include "../LArNoise2Ntuple.h"
#include "../LArfSampl2Ntuple.h"
#include "../LArFillDSPConfig.h"
#include "../LArMinBias2Ntuple.h"
#include "../LArDSPConfig2Ntuple.h"
//#include "../LArSFcalFromFcalFromStdNtuple.h"
#include "../LArPulseShape.h"
#include "../LArSC2Ntuple.h"
#include "../LArRinj2Ntuple.h"
#include "../LArOFCBin2Ntuple.h"
#include "../LArADC2MeV2Ntuple.h"
#include "../LArSC2NtupleEB.h"
 
using LArReadCaliPulseParams = LArReadParamsFromFile<LArCaliPulseParamsComplete> ;
using LArReadDetCellParams = LArReadParamsFromFile<LArDetCellParamsComplete> ;
using LArReadPhysCaliTdiff = LArReadParamsFromFile<LArPhysCaliTdiffComplete> ;
using LArReadTdrift = LArReadParamsFromFile<LArTdriftComplete> ;
using LArReadMphysOverMcal = LArReadParamsFromFile<LArMphysOverMcalComplete> ;
using LArReadRinj = LArReadParamsFromFile<LArRinjComplete> ;
using LArReadTshaper = LArReadParamsFromFile<LArTshaperComplete> ;
using LArReadEMEC_Cphi = LArReadParamsFromFile<LArEMEC_CphiComplete> ;
using LArReadEMEC_HValpha = LArReadParamsFromFile<LArEMEC_HValphaComplete> ;
using LArReadEMEC_HVbeta = LArReadParamsFromFile<LArEMEC_HVbetaComplete> ;
using LArReadCableLength = LArReadParamsFromFile<LArCableLengthComplete> ;
using LArReadCableAttenuation = LArReadParamsFromFile<LArCableAttenuationComplete> ;
//typedef LArReadParamsFromFile<LArCaliPulseParamsVsCalib>    LArReadCaliPulseParams_Calib ;

DECLARE_COMPONENT( LArAutoCorr2Ntuple )
DECLARE_COMPONENT( LArAverages2Ntuple )
DECLARE_COMPONENT( LArAccumulatedDigits2Ntuple )
DECLARE_COMPONENT( LArDigits2Ntuple )
DECLARE_COMPONENT( LArOFC2Ntuple )
DECLARE_COMPONENT( LArShape2Ntuple )
DECLARE_COMPONENT( LArPedestals2Ntuple )
DECLARE_COMPONENT( LArRamps2Ntuple )
DECLARE_COMPONENT( LArReadCaliPulseParams ) 
//DECLARE_COMPONENT( LArReadCaliPulseParams_Calib ) 
DECLARE_COMPONENT( LArReadDetCellParams )
DECLARE_COMPONENT( LArReadPhysCaliTdiff )
DECLARE_COMPONENT( LArReadTdrift )
DECLARE_COMPONENT( LArReadMphysOverMcal )
DECLARE_COMPONENT( LArReadRinj )
DECLARE_COMPONENT( LArReadTshaper )
DECLARE_COMPONENT( LArReadEMEC_Cphi )
DECLARE_COMPONENT( LArReadEMEC_HValpha )
DECLARE_COMPONENT( LArReadEMEC_HVbeta )
DECLARE_COMPONENT( LArReadCableLength )
DECLARE_COMPONENT( LArReadCableAttenuation )
DECLARE_COMPONENT( LAruA2MeV2Ntuple )
DECLARE_COMPONENT( LArCaliWaves2Ntuple )
DECLARE_COMPONENT( LArPhysWaves2Ntuple )
DECLARE_COMPONENT( LArWFParams2Ntuple )
DECLARE_COMPONENT( LArParams2Ntuple )
DECLARE_COMPONENT( LArPhysWaveFromTuple )
DECLARE_COMPONENT( LArCaliWaveFromTuple )
DECLARE_COMPONENT( LArPhysWaveFromStdNtuple )
DECLARE_COMPONENT( LArPhysWaveFromAscii )
DECLARE_COMPONENT( LArShapeFromStdNtuple )
DECLARE_COMPONENT( LArAutoCorrFromStdNtuple )
DECLARE_COMPONENT( LArParamsFromStdNtuple )
DECLARE_COMPONENT( LArOFCBin_PhysCaliTdiffFromStdNtuple )
DECLARE_COMPONENT( LArMphysOverMcalFromTuple )
DECLARE_COMPONENT( LArMphysOverMcal2Ntuple )
DECLARE_COMPONENT( LArHVScaleCorr2Ntuple )
DECLARE_COMPONENT( LArBlockCorrections )
DECLARE_COMPONENT( CaloCellGroup2Ntuple )
DECLARE_COMPONENT( LArFEBTemp2Ntuple )
DECLARE_COMPONENT( ForceLoadCondObj )
DECLARE_COMPONENT( LArFebTimeOffset2Ntuple )
DECLARE_COMPONENT( LArGainThresholds2Ntuple )
DECLARE_COMPONENT( LArDSPThresholds2Ntuple )
DECLARE_COMPONENT( LArPhysCaliTDiffAlg )
DECLARE_COMPONENT( LArOFCBinAlg )
DECLARE_COMPONENT( CaloCondBlob2Ntuple )
DECLARE_COMPONENT( LArCompleteToFlat )
DECLARE_COMPONENT( LArNoise2Ntuple )
DECLARE_COMPONENT( LArfSampl2Ntuple )
DECLARE_COMPONENT( LArFillDSPConfig )
DECLARE_COMPONENT( LArDSPConfig2Ntuple )
DECLARE_COMPONENT( LArMinBias2Ntuple )
DECLARE_COMPONENT( LArPulseShape )
DECLARE_COMPONENT( LArSC2Ntuple )
DECLARE_COMPONENT( LArRinj2Ntuple )
DECLARE_COMPONENT( LArOFCBin2Ntuple )
DECLARE_COMPONENT( LArADC2MeV2Ntuple )
DECLARE_COMPONENT( LArSC2NtupleEB )
