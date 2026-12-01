/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef VP1PREPRAWDATASYSTEM_H
#define VP1PREPRAWDATASYSTEM_H

// GeoModel
#include "GeoPrimitives/GeoPrimitives.h"
//
#include "GeoModelKernel/GeoVPhysVol.h"

#include "VP1Base/IVP13DSystemSimple.h"
#include "VP1Utils/InDetProjFlags.h"
#include <vector>
#include <QList>
#include <QString>

class SoMaterial;
namespace Trk
{
  class Track;
  class Segment;
  class PrepRawData;
}

class VP1PrepRawDataSystem : public IVP13DSystemSimple {

  Q_OBJECT

public:
  struct VisiblePRDCollection {
    QString key;
    std::vector<const Trk::PrepRawData*> prds;
  };

  VP1PrepRawDataSystem();
  virtual ~VP1PrepRawDataSystem();
  void buildEventSceneGraph(StoreGateSvc* sg, SoSeparator *root);
  void buildPermanentSceneGraph(StoreGateSvc* detstore, SoSeparator *root);//For TRT Projection surfaces
  void systemcreate(StoreGateSvc* detstore);
  void systemerase();
  void systemuncreate();

  void userPickedNode(SoNode* pickedNode, SoPath * pickedPath);
  void userSelectedSingleNode(SoCooperativeSelection*, SoNode* , SoPath*);//SINGLE
  void userDeselectedSingleNode(SoCooperativeSelection*, SoNode* , SoPath*);//SINGLE
  void userChangedSelection(SoCooperativeSelection*, const QSet<SoNode*>&, QSet<SoPath*>);//TOGGLE/SHIFT
  void userClickedOnBgd();

  virtual void deselectAll(SoCooperativeSelection* exception_sel = 0);

  virtual QWidget * buildController();

  /// Snapshot the PRDs currently displayed after all VP1 collection and
  /// object-level cuts. Pointers are non-owning and event-scoped.
  std::vector<VisiblePRDCollection> visiblePRDCollections() const;

  /// Current visible event payload, ready to pass to a network transport.
  QByteArray visiblePRDJSON() const;

  /// Run, event, and timestamp metadata for the event currently loaded by VP1.
  QByteArray eventMetadataJSON() const;

  /// StoreGate keys and current state of all PRD collections in this event.
  QByteArray availablePRDCollectionsJSON() const;

  /// Resolve a frontend hit identity against the current visible event.
  QByteArray prdDetailsJSON(const QString& runNumber,
                            const QString& eventNumber,
                            const QString& collectionKey,
                            const QString& hitId) const;

  QByteArray saveState();
  void restoreFromState(QByteArray);

public Q_SLOTS:
  void visibleTracksChanged(const std::vector< std::pair<const Trk::Track*, const SoMaterial*> >&);
  void visibleSegmentsChanged(const std::vector< std::pair<const Trk::Segment*, const SoMaterial*> >&);
  void appropriateMDTProjectionsChanged(int);//0: No projections, 1: Project to end of tubes, 2: Project to end of chamber volume.
  void setApplicableIDProjections( InDetProjFlags::InDetProjPartsFlags pixel,
				   InDetProjFlags::InDetProjPartsFlags sct,
				   InDetProjFlags::InDetProjPartsFlags trt );
  void muonChambersWithTracksChanged(const std::set<GeoPVConstLink>&);
  void sendEventMetadataJSON();
  void sendAvailablePRDCollectionsJSON();
  void setPRDCollectionEnabled(const QString& collectionKey, bool enabled);
  void sendVisiblePRDJSON();
  void sendPRDDetailsJSON(const QString& runNumber,
                          const QString& eventNumber,
                          const QString& collectionKey,
                          const QString& hitId);

signals:
  void touchedMuonChambersChanged(const std::set<GeoPVConstLink>&);//Fixme: Remember to emit in e.g. systemerase (is that automatic?)
  void prdInMuonChamberSelected(const GeoPVConstLink& chamberPV);
  void usedIDProjectionsChanged( InDetProjFlags::DetTypeFlags );
  void selectedPRDsChanged(const QList<const Trk::PrepRawData*>&);
  /// Connect a WebSocket or other transport to this signal.
  void jsonMessageReady(const QByteArray& message);

private Q_SLOTS:
  void scheduleVisiblePRDJSONPrint();
  void printVisiblePRDJSON();
  void emitTouchedMuonChambersChanged(const std::set<GeoPVConstLink>&);//for TouchedMuonChamberHelper
  void emitUsedIDProjectionsChanged(InDetProjFlags::DetTypeFlags);//for controller
  void selectionModeChanged();
  void selectionVisualsChanged();
  void clearSelection();
  void updateSelectionVisualsAndPossiblyEmitPRDList();
private:
  class Imp;
  Imp * m_d;
};

#endif
