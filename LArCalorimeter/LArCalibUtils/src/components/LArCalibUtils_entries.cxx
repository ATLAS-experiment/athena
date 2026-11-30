#include "../LArAutoCorrMaker.h"
#include "../LArAutoCorrExtrapolate.h"
#include "../LArAutoCorrDecoderTool.h"
#include "../LArCalibDigitMaker.h"
#include "../LArCaliWaveAverage.h"
#include "../LArCaliWaveBuilder.h"
#include "../LArCaliWaveBuilderXtalk.h"
#include "../LArCaliWaveSelector.h"
#include "../LArDeltaRespPredictor.h"
#include "../LArDeltaRespTool.h"
#include "../LArDigitOscillationCorrTool.h"
#include "../LArMasterWaveBuilder.h"
#include "../LArOFCAlg.h"
#include "../LArPedestalMaker.h"
#include "../LArPhysWaveShifter.h"
#include "../LArPhysWaveTool.h"
#include "../LArPhysWaveHECTool.h"
#include "../LArRampBuilder.h"
#include "../LArRTMParamExtractor.h"
#include "../LArStripsCrossTalkCorrector.h"
#include "../LArPhysWavePredictor.h"
#include "../LArWFParamTool.h"
#include "../LArDumpShapes.h"
#include "../LArRampCorr.h"
#include "../LArAccumulatedCalibDigitContSplitter.h"
#include "../LArOFPhaseFill.h"
#include "../LArOFPhasePicker.h"
#include "../LArHVCorrMaker.h"
#include "../LArCalibShortCorrector.h"
#include "../LArTimePhysPrediction.h"
#include "../LArPedestalAutoCorrBuilder.h"
#include "../LArRampAdHocPatchingAlg.h"
#include "../LArShapeCorrector.h"
#include "../LArAutoCorrAlgToDB.h"
#include "../LArDuplicateConstants.h"
#include "../LArCalibPatchingAlg.h"
#include "../LArCalibCopyAlg.h"
#include "../LArConditionsMergerAlg.h"
#include "../LArR4ElecCalibCalculator.h"


using LArRampPatcher = LArCalibPatchingAlg<LArRampComplete>;
using LArCaliWavePatcher = LArCalibPatchingAlg<LArCaliWaveContainer>;
using LArMphysOverMcalPatcher = LArCalibPatchingAlg<LArMphysOverMcalComplete>;
using LArACPatcher = LArCalibPatchingAlg<LArAutoCorrComplete>;

//typedef LArCalibCopyAlg<LArPedestalComplete> LArPedestalCopyAlg;
using LArPhysWaveCopyAlg = LArCalibCopyAlg<LArPhysWaveContainer>;
using LArDAC2uAMCCopyAlg = LArCalibCopyAlg<LArDAC2uAMC>;
using LArTdriftCompleteCopyAlg = LArCalibCopyAlg<LArTdriftComplete>;


DECLARE_COMPONENT( LArAutoCorrMaker )
DECLARE_COMPONENT( LArAutoCorrExtrapolate )
DECLARE_COMPONENT( LArCalibDigitMaker )
DECLARE_COMPONENT( LArCaliWaveAverage )
DECLARE_COMPONENT( LArCaliWaveBuilder )
DECLARE_COMPONENT( LArCaliWaveBuilderXtalk )
DECLARE_COMPONENT( LArCaliWaveSelector )
DECLARE_COMPONENT( LArDeltaRespPredictor )
DECLARE_COMPONENT( LArMasterWaveBuilder )
DECLARE_COMPONENT( LArOFCAlg )
DECLARE_COMPONENT( LArPedestalMaker )
DECLARE_COMPONENT( LArPedestalAutoCorrBuilder )
DECLARE_COMPONENT( LArPhysWaveShifter )
DECLARE_COMPONENT( LArRampBuilder )
DECLARE_COMPONENT( LArRTMParamExtractor )
DECLARE_COMPONENT( LArStripsCrossTalkCorrector )
DECLARE_COMPONENT( LArPhysWavePredictor )
DECLARE_COMPONENT( LArDumpShapes )
DECLARE_COMPONENT( LArRampCorr )
DECLARE_COMPONENT( LArAccumulatedCalibDigitContSplitter )
DECLARE_COMPONENT( LArRampPatcher )
DECLARE_COMPONENT( LArACPatcher )
DECLARE_COMPONENT( LArCaliWavePatcher )
DECLARE_COMPONENT( LArOFPhaseFill )
DECLARE_COMPONENT( LArOFPhasePicker )
DECLARE_COMPONENT( LArHVCorrMaker )
DECLARE_COMPONENT( LArCalibShortCorrector )
DECLARE_COMPONENT( LArTimePhysPrediction )
DECLARE_COMPONENT( LArRampAdHocPatchingAlg )
DECLARE_COMPONENT( LArPhysWaveCopyAlg )
DECLARE_COMPONENT( LArDAC2uAMCCopyAlg )
DECLARE_COMPONENT( LArTdriftCompleteCopyAlg )
DECLARE_COMPONENT( LArShapeCorrector )
DECLARE_COMPONENT( LArAutoCorrAlgToDB )
DECLARE_COMPONENT( LArDuplicateConstants )

DECLARE_COMPONENT( LArAutoCorrDecoderTool )
DECLARE_COMPONENT( LArDigitOscillationCorrTool )
DECLARE_COMPONENT( LArDeltaRespTool )
DECLARE_COMPONENT( LArPhysWaveTool )
DECLARE_COMPONENT( LArPhysWaveHECTool )
DECLARE_COMPONENT( LArWFParamTool )

DECLARE_COMPONENT( LArPedestalMerger )
DECLARE_COMPONENT( LArOFCMerger )
DECLARE_COMPONENT( LArAutoCorrMerger )
DECLARE_COMPONENT( LArMphysOverMcalMerger )
DECLARE_COMPONENT( LArShapeMerger )
DECLARE_COMPONENT( LArRampMerger )
DECLARE_COMPONENT( LArDetCellParamsMerger )
DECLARE_COMPONENT( LArCaliPulseParamsMerger )
DECLARE_COMPONENT( LArPhysWaveMerger )
DECLARE_COMPONENT( LArCaliWaveMerger )

DECLARE_COMPONENT( LArR4ElecCalibCalculator )