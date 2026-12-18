/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef VP1TRACKINGGEOMETRYSYSTEM_H
#define VP1TRACKINGGEOMETRYSYSTEM_H

/////////////////////////////////////////////////////////////////////////
//                                                                     //
//  Header file for class VP1TrackingGeometrySystem                    //
//                                                                     //
//  Author: Andreas Salzburger <Andreas.Salzburger@cern.ch> (primary)  //
//          Thomas Kittelmann <Thomas.Kittelmann@cern.ch>              //
//                                                                     //
//  Initial version: June 2007                                         //
//                                                                     //
/////////////////////////////////////////////////////////////////////////

#include "VP1Base/IVP13DSystemSimple.h"
#include "VP1Base/VP1ExtraSepLayerHelper.h"

#include <string>

class StoreGateSvc;
class SoSeparator;
class QWidget;

namespace Trk {
  class TrackingVolume;
  class Layer;
  class Surface;
}

class VP1TrackingGeometrySystem : public IVP13DSystemSimple {

  Q_OBJECT

public:
  VP1TrackingGeometrySystem();
  virtual ~VP1TrackingGeometrySystem();
  void buildPermanentSceneGraph(StoreGateSvc* detstore, SoSeparator *root) override;
  void buildEventSceneGraph(StoreGateSvc*, SoSeparator *) override {};
  QWidget * buildController() override;
  void userPickedNode(SoNode*, SoPath*) override;
  void systemuncreate() override;

private Q_SLOTS:
  void changeTopLevelView();
  void retrieveTrackingGeometry();
  void saveRetrievalReport();
  
private:
  void processTrkVolume(const Trk::TrackingVolume*);
  void processMsVolume(const Trk::TrackingVolume*,VP1ExtraSepLayerHelper*,VP1ExtraSepLayerHelper*);
  void processTrkLayer(const Trk::Layer*,VP1ExtraSepLayerHelper*, unsigned int colorCode);
  void processTrkSurface(const Trk::Surface*, VP1ExtraSepLayerHelper*, unsigned int colorCode);
  void processMsLayDense(const Trk::TrackingVolume* tvol, VP1ExtraSepLayerHelper* sepHelper,VP1ExtraSepLayerHelper* layHelper, int color);
  
  QByteArray saveState() override;
  void restoreFromState(QByteArray ba) override;
    
  struct Imp;
  Imp* m_d;
};

#endif
