/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#include "LArNNRawChannelBuilder.h"
#include "LArRawChannelBuilderAlg.h"

#include "GaudiKernel/SystemOfUnits.h"
#include "LArRawEvent/LArRawChannelContainer.h"
#include "PathResolver/PathResolver.h"

#include "LArRawEvent/LArDigitContainer.h"
#include "LArIdentifier/LArOnlineID.h"
#include "CaloIdentifier/CaloCell_ID.h"
#include "LArCOOLConditions/LArDSPThresholdsFlat.h"
#include "LArElecCalib/LArProvenance.h"

#include <onnxruntime_cxx_api.h>
#include "CoraCool/CoraCoolDatabase.h"
#include "CoraCool/CoraCoolDatabaseSvcFactory.h"
#include "CoraCool/CoraCoolDatabaseSvc.h"
//
#include <array>
#include <cmath>
#include <map>
#include <vector>
#include <fstream>
#include <sstream>
#include <typeinfo>

using namespace cool;

StatusCode LArNNRawChannelBuilder::initialize() {
  ATH_CHECK(m_digitKey.initialize());
  ATH_CHECK(m_rawChannelKey.initialize());
  ATH_CHECK(m_pedestalKey.initialize());
  ATH_CHECK(m_adc2MeVKey.initialize());
  ATH_CHECK(m_cablingKey.initialize() );
  ATH_CHECK(m_ofcKey.initialize());	 
  ATH_CHECK(m_shapeKey.initialize());
  ATH_CHECK(m_run1DSPThresholdsKey.initialize(SG::AllowEmpty) );
  ATH_CHECK(m_run2DSPThresholdsKey.initialize(SG::AllowEmpty) );
  if (m_useDBFortQ) {
    if (m_run1DSPThresholdsKey.empty() && m_run2DSPThresholdsKey.empty()) {
      ATH_MSG_ERROR ("useDB requested but neither Run1DSPThresholdsKey nor Run2DSPThresholdsKey initialized.");
      return StatusCode::FAILURE;
    }
  }
  ATH_CHECK(m_nnClustersDb.initialize());

  ATH_CHECK(detStore()->retrieve(m_onlineId,"LArOnlineID"));
  ATH_CHECK(detStore()->retrieve(m_calocellID,"CaloCell_ID"));
  
  ATH_CHECK(m_onnxRuntimeSvc.retrieve());

  return StatusCode::SUCCESS;
}


StatusCode LArNNRawChannelBuilder::execute(const EventContext& ctx) const {
  Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
  Ort::SessionOptions session_options;
  session_options.SetIntraOpNumThreads(1);

  std::vector<int> hashIdToCluster;
  std::vector<std::shared_ptr<Ort::Session>> clusterToOnnx;

  const CondAttrListCollection *catr{nullptr};
  ATH_CHECK(SG::get(catr, m_nnClustersDb, ctx));

  if(!catr){
    ATH_MSG_ERROR("CondAttrListCollection can't be opened");
    return StatusCode::FAILURE;
  }

  CondAttrListCollection::const_iterator chanIt=catr->begin();
  const coral::Blob& bls = chanIt->second["clusters"].data<coral::Blob>();
  const unsigned char* blobData = static_cast<const unsigned char*>(bls.startingAddress());

  // Reading BLOB part by part
  int blob_ctr = 0;
  // Nb of IDs encoded as 3 bytes
  int nHash = static_cast<unsigned char>(blobData[blob_ctr]) << 16 |
                static_cast<unsigned char>(blobData[blob_ctr+1]) << 8 |
                static_cast<unsigned char>(blobData[blob_ctr+2]);
  blob_ctr += 3;
  hashIdToCluster.resize(nHash,-1);

  // Nb of clusters encoded as 2 bytes
  int nCluster = static_cast<unsigned char>(blobData[blob_ctr]) << 8 | 
                    static_cast<unsigned char>(blobData[blob_ctr+1]);
  blob_ctr += 2;
  clusterToOnnx.resize(nCluster,nullptr);

  // Reading clusters for each ID
  for(int i=0; i<nHash;i++){
    int cluster;
    cluster = static_cast<unsigned char>(blobData[blob_ctr]) << 8 | 
                static_cast<unsigned char>(blobData[blob_ctr+1]);
    blob_ctr += 2;
    hashIdToCluster[i] = cluster;
  }

  // Creating ONNX model instances
  for(int i=0; i<nCluster; i++){
    // Size of the instance written in the BLOB
    int nnInstanceSize = static_cast<unsigned char>(blobData[blob_ctr]) << 16 |
                    static_cast<unsigned char>(blobData[blob_ctr+1]) << 8 |
                    static_cast<unsigned char>(blobData[blob_ctr+2]);
    blob_ctr += 3;
    std::vector<char> nnInstanceContent(blobData + blob_ctr, blobData + blob_ctr + nnInstanceSize);
    blob_ctr += nnInstanceSize;
    // One session per model
    clusterToOnnx[i] = std::make_shared<Ort::Session>(m_onnxRuntimeSvc->env(), nnInstanceContent.data(), nnInstanceContent.size(), session_options);
  }
  //Get event inputs from read handles:
  SG::ReadHandle<LArDigitContainer>inputContainer(m_digitKey, ctx);
  ATH_CHECK(inputContainer.isValid());
  //Write output via write handle
  auto outputContainerLRPtr = std::make_unique<LArRawChannelContainer>();
  //Get Conditions input
  SG::ReadCondHandle<ILArPedestal>pedHdl(m_pedestalKey, ctx);
  ATH_CHECK(pedHdl.isValid());
  const ILArPedestal* peds = *pedHdl;
   const LArADC2MeV* adc2MeVs{nullptr};
   ATH_CHECK(SG::get(adc2MeVs, m_adc2MeVKey, ctx));
  SG::ReadCondHandle<LArOnOffIdMapping>cabling(m_cablingKey, ctx);
  ATH_CHECK(cabling.isValid());

  // Same instance of input tensors are used
  std::vector<Ort::Value> input_tensors;
  // inputSamples variable memory is being used for the input tensors --> modify inputSamples to modify what's inside the inout tensors
  std::vector<std::vector<float>> inputSamples(24, std::vector<float>(1, 0.0f));
  // Same shapes should be provided for every neural networks
  std::vector<std::vector<int64_t>> inputShape;
  // Same input and output names sould be provided for every neural networks
  std::vector<Ort::AllocatedStringPtr> input_name_storage;
  std::vector<const char*> input_names;
  const char* output_names[] = {"energy_MeV"};
  std::array<float, 5> calibration{};
  constexpr std::array<int64_t, 1> calibrationShape{5};
  size_t calibrationIndex = 0;
  // Indices are sorted differently with the ORT, so it's needed to keep in memory to go faster than reading for each cell
  std::vector<int> indicesOrder(24,-1);
  // Boolean for the first iteration
  int firstIter = 1;
  //Loop over digits:
  for (const LArDigit* digit : *inputContainer) {
    const HWIdentifier id = digit->hardwareID();
    Identifier idCell;
    try {
        idCell = (*cabling)->cnvToIdentifier(id);
    } catch ( LArID_Exception & except ) {
        ATH_MSG_DEBUG( "A Cabling exception was caught for channel 0x!" 
                    << MSG::hex << id.get_compact() << MSG::dec  );
        continue ;
    }
    const IdentifierHash oflHash=m_calocellID->calo_cell_hash(idCell);
    const bool connected = (*cabling)->isOnlineConnected(id);

    ATH_MSG_VERBOSE("Working on channel " << m_onlineId->channel_name(id));
    const std::vector<short>& samples = digit->samples();
    const int gain = digit->gain();
    const float pedestal_value = peds->pedestal(id, gain);
    const int clusterFromHash = hashIdToCluster[oflHash];
    if (clusterFromHash<0){
      ATH_MSG_ERROR("LArNNRawChannelBuilder::execute: clusterFromHash returned"<<clusterFromHash);
      return StatusCode::FAILURE;
    
    }
    if(firstIter==1){
      const size_t nnNumInputs = clusterToOnnx[clusterFromHash]->GetInputCount();
      inputShape.resize(nnNumInputs);
      indicesOrder.resize(nnNumInputs);
      inputSamples.resize(nnNumInputs, std::vector<float>(1, 0.0f));
      input_names.resize(nnNumInputs);
      calibrationIndex = nnNumInputs;
      for(size_t i = 0; i < nnNumInputs; i++){
        auto nnVariableNameStrPtr = clusterToOnnx[clusterFromHash]->GetInputNameAllocated(i, Ort::AllocatorWithDefaultOptions());
        const char* nnVariableName = nnVariableNameStrPtr.get();
        input_names[i] = nnVariableName;
        input_name_storage.push_back(std::move(nnVariableNameStrPtr));
        if (std::strcmp(nnVariableName, "calibration") == 0) {
          calibrationIndex = i;
          input_tensors.push_back(Ort::Value::CreateTensor<float>(memory_info, calibration.data(), calibration.size(), calibrationShape.data(), calibrationShape.size()));
          continue;
        }
        auto type_info = clusterToOnnx[clusterFromHash]->GetInputTypeInfo(i);
        auto tensor_info = type_info.GetTensorTypeAndShapeInfo();
        if(std::strlen(nnVariableName) <= 7){
          ATH_MSG_ERROR("Input name must starts with \"sample_\", then \"m\" (< 0) or \"p\" (>= 0) and end with an index (example : sample_m2)");
          return StatusCode::FAILURE;
        }
        if(!(std::strncmp(nnVariableName, "sample_", 7) == 0)){
          ATH_MSG_ERROR("Input name must starts with \"sample_\", then \"m\" (< 0) or \"p\" (>= 0) and end with an index (example : sample_m2)");
          return StatusCode::FAILURE;
        }
        char index_sign = nnVariableName[7];
        int index = std::atoi(nnVariableName + 8);
        if(index_sign == 'm'){
          index*=-1;
        }
        else if(index_sign != 'p'){
          ATH_MSG_ERROR("Wrong sign used, you have to use \"m\" (< 0) or \"p\" (>= 0)");
          return StatusCode::FAILURE;
        }
        indicesOrder[i] = index;
        for(auto el : tensor_info.GetShape()){
          inputShape[i].push_back((int) abs(el));
        }
        input_tensors.push_back(Ort::Value::CreateTensor<float>(memory_info, inputSamples[i].data(), inputSamples[i].size(), inputShape[i].data(), inputShape[i].size()));
      }
      if (calibrationIndex == nnNumInputs) {
        ATH_MSG_ERROR("ONNX model is missing the calibration input");
        return StatusCode::FAILURE;
      }
    }

    firstIter = 0;
    for(size_t i = 0; i < input_names.size(); i++){
      if (i == calibrationIndex) continue;
      inputSamples[i][0] = samples[indicesOrder[i]+m_firstSample];
    }
    //The following autos will resolve either into vectors or vector-proxies
    const auto& adc2mev = adc2MeVs->ADC2MEV(id, gain);
    // load HG adc2mev for calibration
    const auto& adc2mev_HG = adc2MeVs->ADC2MEV(id, CaloGain::LARHIGHGAIN);

    if (pedestal_value == ILArPedestal::ERRORCODE) [[unlikely]] {
      if (!connected) continue;       //No conditions for disconencted channel, who cares?
      ATH_MSG_ERROR("No valid pedestal for connected channel " << m_onlineId->channel_name(id)
                                                               << " gain " << gain);
      return StatusCode::FAILURE;
    }

    if (adc2mev.size() < 2 || adc2mev_HG.size() < 2) [[unlikely]] {
      if (!connected) continue;       //No conditions for disconencted channel, who cares?
      ATH_MSG_ERROR("No valid ADC2MeV for connected channel " << m_onlineId->channel_name(id)
                                                              << " gain " << gain);
      return StatusCode::FAILURE;
    }

    calibration = {pedestal_value, adc2mev[0], adc2mev[1], adc2mev_HG[0], adc2mev_HG[1]};

    bool saturated = false;
    // Check saturation on samples used by the NN
    for (size_t i = 0; i < input_names.size(); i++) {
      if (i == calibrationIndex) continue;
      int index = indicesOrder[i]+m_firstSample;
      if (samples[index] == m_maxADC || samples[index] == 0) saturated = true;
    }

    const auto outputs = clusterToOnnx[clusterFromHash]->Run(
      Ort::RunOptions{nullptr}, input_names.data(), input_tensors.data(), input_tensors.size(), output_names, 1);
    const float E = outputs.front().GetTensorData<float>()[0];

    uint16_t iquaShort = 0;
    float tau = 0;


    uint16_t prov = LArProv::PEAKNN | LArProv::RAMPDB | LArProv::PEDDB;
    if (saturated) prov |= LArProv::SATURATED;


    outputContainerLRPtr->emplace_back(id, static_cast<int>(std::floor(E+0.5)),
                                        static_cast<int>(std::floor(tau+0.5)),
                                        iquaShort, prov, (CaloGain::CaloGain)gain);
    
  }

  SG::WriteHandle<LArRawChannelContainer>outputContainer(m_rawChannelKey, ctx);
  
  ATH_CHECK(outputContainer.record(std::move(outputContainerLRPtr) ) );
  
  return StatusCode::SUCCESS;
}
