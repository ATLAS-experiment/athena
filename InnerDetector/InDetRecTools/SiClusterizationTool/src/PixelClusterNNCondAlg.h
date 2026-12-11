/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef SICLUSTERIZATIONTOOL_PIXELCLUSTERNNCONDALG_H
#define SICLUSTERIZATIONTOOL_PIXELCLUSTERNNCONDALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthOnnxInterfaces/IOnnxRuntimeSvc.h"
#include "GaudiKernel/ServiceHandle.h"
#include "SiClusterizationTool/PixelClusterNNCollection.h"
#include "StoreGate/WriteCondHandleKey.h"

namespace InDet {
class PixelClusterNNCondAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  StatusCode initialize() override;
  StatusCode execute(const EventContext& ctx) const override;
  bool isReEntrant() const override { return false; }

private:
  /// Returns nullptr after a FATAL message if the network cannot be used.
  std::unique_ptr<const IPixelClusterNN> load(IPixelClusterNN::Model model) const;

  ServiceHandle<AthOnnx::IOnnxRuntimeSvc> m_onnxSvc{
    this, "OnnxRuntimeSvc", "AthOnnx::OnnxRuntimeSvc", "ONNX Runtime environment"};
  SG::WriteCondHandleKey<PixelClusterNNCollection> m_writeKey{
    this, "WriteKey", "PixelClusterNN", "Pixel NN conditions"};
  Gaudi::Property<std::vector<std::string>> m_modelPaths{
    this, "ModelPaths", {
      "ITkPixelClusterization/nn-01-01-01/number.onnx",
      "ITkPixelClusterization/nn-01-01-01/pos1.onnx",
      "ITkPixelClusterization/nn-01-01-01/pos2.onnx",
      "ITkPixelClusterization/nn-01-01-01/pos3.onnx"},
    "ONNX files in IPixelClusterNN::models order"};
  Gaudi::Property<unsigned> m_version{
    this, "Version", static_cast<unsigned>(PixelClusterNN::Version::V1), "Expected model version (PixelClusterNN::Version)"};
};
}  // namespace InDet
#endif
