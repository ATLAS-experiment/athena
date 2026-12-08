/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArPhysWaveToShapeSC.h"
#include "LArCOOLConditions/LArShapeFlat.h"
#include "LArRawConditions/LArWaveHelper.h"

#include "LArIdentifier/LArOnline_SuperCellID.h"
#include "LArElecCalib/LArCalibErrorCode.h"

#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "CoralBase/Blob.h"

#include "AthenaKernel/errorcheck.h"

// FrameWork includes
#include "Gaudi/Property.h"



/////////////////////////////////////////////////////////////////// 
// Public methods: 
/////////////////////////////////////////////////////////////////// 

// Athena Algorithm's Hooks
////////////////////////////
StatusCode LArPhysWaveToShapeSC::initialize()
{

  ATH_CHECK(m_cablingKeySC.initialize());
  ATH_CHECK(m_waveKey.initialize());

  ATH_MSG_DEBUG ("Initializing " << name() << "...");



  return StatusCode::SUCCESS;
}


StatusCode LArPhysWaveToShapeSC::stop()
{  
  ATH_MSG_DEBUG ("Stopping " << name() << "...");

  ATH_CHECK( detStore()->retrieve(m_onlineSCID));

  const EventContext& ctx = Gaudi::Hive::currentContext();

  SG::ReadCondHandle<LArOnOffIdMapping> cablingHdlSC{m_cablingKeySC, ctx};
  const LArOnOffIdMapping* cablingSC{*cablingHdlSC};
  if(!cablingSC) {
      ATH_MSG_ERROR( "Do not have cabling mapping from key " << m_cablingKeySC.key() );
      return StatusCode::FAILURE;
  }

  SG::ReadCondHandle<LArPhysWaveContainer> waveHdl{m_waveKey, ctx};
  const LArPhysWaveContainer* wave{*waveHdl};
  if(!wave) {
      ATH_MSG_ERROR( "Do not have wave from key " << m_waveKey.key() );
      return StatusCode::FAILURE;
  }


  const unsigned hashMax=m_onlineSCID->channelHashMax();
  ATH_MSG_DEBUG("SuperCell online hash max: " << hashMax);

  //Set up AttributeListCollection 
  coral::AttributeListSpecification* spec = new coral::AttributeListSpecification();
  spec->extend("Shape", "blob");
  spec->extend("ShapeDer", "blob");
  spec->extend("TimeOffset","blob");
  spec->extend<unsigned>("nSamples");
  spec->extend<unsigned>("version");
  
  unsigned nSamples=32; //Assumption....

  const unsigned blobSize=hashMax*nSamples;
  ATH_MSG_DEBUG("Shape blob has size " << blobSize);
  
  coral::AttributeList attrList(*spec);   
  attrList["version"].setValue(0U);
  coral::Blob& shapeBlob=attrList["Shape"].data<coral::Blob>();
  coral::Blob& shapeDerBlob=attrList["ShapeDer"].data<coral::Blob>();
  coral::Blob& toBlob=attrList["TimeOffset"].data<coral::Blob>();

  spec->release();
  // cppcheck-suppress memleak
  spec = nullptr;

  attrList["nSamples"].setValue(nSamples);	
  shapeBlob.resize(blobSize*sizeof(float));
  shapeDerBlob.resize(blobSize*sizeof(float));
  toBlob.resize(hashMax*sizeof(float));
    
  float *pShape=static_cast<float*>(shapeBlob.startingAddress());
  float *pShapeDer=static_cast<float*>(shapeDerBlob.startingAddress());
  float *pTimeOffset=static_cast<float*>(toBlob.startingAddress());


  //Initialize blobs to ERRORCODE
  for (unsigned i=0;i<blobSize;++i) {
    pShape[i]=LArElecCalib::ERRORCODE;
    pShapeDer[i]=LArElecCalib::ERRORCODE;
  }
   
  LArWaveHelper larWaveHelper;

  //Initialize time-offset blob to 0.0
  for (unsigned i=0;i<hashMax;++i) {
    pTimeOffset[i]=0.0;

    const HWIdentifier scId=m_onlineSCID->channel_Id(i);
    //
    
    LArPhysWave cellWave=wave->get(scId,0);

    auto shape=cellWave.getWave();
    //will be used in next update:
    //auto dt=cellWave.getDt();
    //auto size=cellWave.getSize();
    //consistency check
    if (!shape.size()) {
      ATH_MSG_ERROR("Empty PhysWave for "<<scId.get_identifier32().get_compact() << " !");
      return StatusCode::FAILURE;
    }    
    // do checks, find peak, normalize, compute derivative, pick shape
    auto ipeak = larWaveHelper.getMax(cellWave);
    const double peak = cellWave.getSample( ipeak );
    LArWave cellWaveNorm = cellWave * (1./peak);
    LArWave derivedWave = larWaveHelper.derive_smooth(cellWave);
    for (unsigned isamp=0;isamp<nSamples;++isamp) {
      pShape[i*nSamples+isamp]=cellWaveNorm.getSample(isamp*25);
      pShapeDer[i*nSamples+isamp]=derivedWave.getSample(isamp*25);
      
    }
    
  }//end loop over super-cells
  
  //Add to collection
  CondAttrListCollection* coll=new CondAttrListCollection(true);
  CHECK(detStore()->record(coll,"/LAR/ElecCalibSC/Shape"));
  coll->add(0,attrList);

  LArShapeFlat* scShape=new LArShapeFlat(coll,m_onlineSCID);
  CHECK(detStore()->record(scShape,"ShapeSC"));

  return StatusCode::SUCCESS;
}

