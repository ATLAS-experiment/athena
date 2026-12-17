/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/////////////////////////////////////////////////////////////////////////
//                                                                     //
//  Implementation of class VP1TrackingGeometrySystem                  //
//                                                                     //
//  Author: Andreas Salzburger <Andreas.Salzburger@cern.ch> (primary)  //
//          Thomas Kittelmann <Thomas.Kittelmann@cern.ch>              //
//                                                                     //
//  Initial version: June 2007                                         //
//                                                                     //
/////////////////////////////////////////////////////////////////////////

#include "VP1TrackingGeometrySystems/VP1TrackingGeometrySystem.h"
#include "VP1TrackingGeometrySystems/TrackingVolumeToSoNode.h"
#include "VP1Utils/SurfaceToSoNode.h"
#include "VP1TrackingGeometrySystems/ColorCodeConverter.h"
#include "TrackingGeometryDisc.h"
#include "TrackingGeometryCategories.h"
#include "TrackingGeometryReport.h"
#include "TrackingGeometrySelection.h"
#include <QVBoxLayout>
#include <QGroupBox>
#include <QPlainTextEdit>
#include <QDialog>
#include <Inventor/nodes/SoShape.h>
#include <Inventor/actions/SoSearchAction.h>
#include <QDateTime>
#include <QFileDialog>
#include <QSaveFile>
#include <QMessageBox>
#include <sstream>
#include <QLabel>
#include <QStringList>
#include <QSignalBlocker>
#include <array>
#include "ui_trackinggeometrycontrollerform.h"

#include "VP1Utils/VP1JobConfigInfo.h"
#include "VP1Base/VP1CameraHelper.h"
#include "VP1Base/VP1MaterialButton.h"
#include <Inventor/actions/SoGetBoundingBoxAction.h>

#include <Inventor/SbPlane.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSwitch.h>
#include <Inventor/nodes/SoClipPlane.h>

#include "TrkGeometry/TrackingGeometry.h"
#include "TrkGeometry/TrackingVolume.h"
#include "TrkGeometry/Layer.h"
#include "TrkDetDescrUtils/BinnedArray.h"
#include "StoreGate/StoreGateSvc.h"
#include "StoreGate/ReadCondHandle.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "GaudiKernel/ServiceHandle.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"

#include <exception>

#include <vector>
#include <map>
#include <string>

// Qt
#include <QInputDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QString>
#include <QBuffer>
#include <QProgressDialog>
#include <QElapsedTimer>
#include <QApplication>
#include <QEventLoop>
#include <QEvent>
#include <QScopedValueRollback>

struct VP1TrackingGeometrySystem::Imp
{
  VP1TrackingGeometry::SelectionRegistry selection;
  QDialog* detailsWindow = nullptr;
  QCheckBox* showDetailsWindow = nullptr;
  QCheckBox* zoomOnPick = nullptr;
  QCheckBox* printOnPick = nullptr;
  QPlainTextEdit* selectedDetails = nullptr;
  QPushButton* hideSelected = nullptr;
  QPushButton* restoreHidden = nullptr;
  SoSwitch* selectedObject = nullptr;

  QString rendererNames(SoNode* node) const {
    SoSearchAction search;
    search.setType(SoShape::getClassTypeId());
    search.setInterest(SoSearchAction::ALL);
    search.setSearchingAll(true);
    search.apply(node);
    QStringList names;
    for (int i=0; i<search.getPaths().getLength(); ++i) {
      const QString name = search.getPaths()[i]->getTail()->getTypeId().getName().getString();
      if (!names.contains(name)) names << name;
    }
    return names.join(", ");
  }
  SoNode* inspectVolume(SoNode* node, const Trk::TrackingVolume* volume) {
    if (!node) return nullptr;
    std::ostringstream text;
    text << "Tracking volume: " << volume->volumeName() << "\nBounds: " << volume->volumeBounds()
         << "\nGlobal centre [mm]: " << volume->center().transpose()
         << "\nGlobal transform (translation in mm):\n" << volume->transform().matrix()
         << "\nGeometry signature: " << static_cast<int>(volume->geometrySignature())
         << "\nBuilder colour code: " << volume->colorCode();
    return selection.add(node, QString::fromStdString(text.str()));
  }
  SoNode* inspectSurface(SoNode* node, const Trk::Surface& surface, const Trk::Layer* layer = nullptr) {
    if (!node) return nullptr;
    std::ostringstream text;
    if (layer) text << "Tracking layer: type " << layer->layerType()
                    << ", index " << layer->layerIndex().value()
                    << "\nLayer thickness [mm]: " << layer->thickness() << '\n';
    else text << "Tracking surface\n";
    surface.dump(text);
    text << "\nGlobal transform (translation in mm):\n" << surface.transform().matrix();
    return selection.add(node, QString::fromStdString(text.str()));
  }
  bool retrieveSuccess = false;
  std::array<unsigned int, 3> frameCounts{};
  unsigned int frameFallbackColours = 0;
  unsigned int shieldingEnvelopes = 0;
  unsigned int shieldingLayersOrDenseVolumes = 0;
  bool cscConfigured = false;
  bool mmConfigured = false;
  bool stgcConfigured = false;
  bool foundMM = false;
  bool foundSTGC = false;
  bool nswConfigured() const { return mmConfigured || stgcConfigured; }
  bool foundNSW() const { return foundMM || foundSTGC; }
  QLabel* cscLabel = nullptr;
  QLabel* mmLabel = nullptr;
  QLabel* stgcLabel = nullptr;
  bool showNSW() const { return VP1TrackingGeometry::useNSW(nswConfigured(), foundNSW()); }
  void updateSmallWheelControls() {
    const bool nsw = showNSW();
    for (QWidget* control : {static_cast<QWidget*>(cscLabel),
         static_cast<QWidget*>(checkBox_msCSvol), static_cast<QWidget*>(checkBox_msCSlay)})
      control->setVisible(!nsw);
    for (QWidget* control : {static_cast<QWidget*>(mmLabel), static_cast<QWidget*>(stgcLabel),
         static_cast<QWidget*>(checkBox_msMMvol), static_cast<QWidget*>(checkBox_msMMlay),
         static_cast<QWidget*>(checkBox_msSTGCvol), static_cast<QWidget*>(checkBox_msSTGClay)})
      control->setVisible(nsw);
  }
  QLabel* availabilityLabel = nullptr;
  QWidget* idPage = nullptr;
  QWidget* muonPage = nullptr;
  std::array<QCheckBox*, VP1TrackingGeometry::CaloCategoryCount> caloControls{};
  std::array<SoSwitch*, VP1TrackingGeometry::CaloCategoryCount> caloSwitches{};
  std::array<VP1ExtraSepLayerHelper*, VP1TrackingGeometry::CaloCategoryCount> caloHelpers{};
  std::array<unsigned int, VP1TrackingGeometry::CaloCategoryCount> caloCounts{};
  std::array<unsigned int, 3> passiveCounts{};
  VP1ExtraSepLayerHelper* passiveHelper(const Trk::Layer& layer,
                                       bool unclassifiedVolume = false) const {
    switch (VP1TrackingGeometry::passiveLayerRegion(layer, unclassifiedVolume)) {
      case VP1TrackingGeometry::PassiveRegion::Barrel: return sephelper_passiveLayBarrel;
      case VP1TrackingGeometry::PassiveRegion::EndcapA: return sephelper_passiveLayECA;
      case VP1TrackingGeometry::PassiveRegion::EndcapC: return sephelper_passiveLayECC;
      default: return nullptr;
    }
  }

  bool idConfigured() const {
    return VP1JobConfigInfo::hasPixelGeometry() || VP1JobConfigInfo::hasSCTGeometry()
      || VP1JobConfigInfo::hasTRTGeometry() || VP1JobConfigInfo::hasITkGeometry();
  }
  bool configuredFor(QCheckBox* control) const {
    for (int i=0; i<VP1TrackingGeometry::CaloCategoryCount; ++i) {
      if (control != caloControls[i]) continue;
      if (i <= VP1TrackingGeometry::FCAL) return VP1JobConfigInfo::hasLArGeometry();
      if (i <= VP1TrackingGeometry::TileExtended) return VP1JobConfigInfo::hasTileGeometry();
      return VP1JobConfigInfo::hasLArGeometry() || VP1JobConfigInfo::hasTileGeometry();
    }
    if (muonPage->isAncestorOf(control)) return VP1JobConfigInfo::hasMuonGeometry();
    if (idPage->isAncestorOf(control)) {
      const QString name = control->objectName();
      if (name.contains("Pixel")) return VP1JobConfigInfo::hasPixelGeometry() || VP1JobConfigInfo::hasITkGeometry();
      if (name.contains("Sct")) return VP1JobConfigInfo::hasSCTGeometry() || VP1JobConfigInfo::hasITkGeometry();
      if (name.contains("Trt")) return VP1JobConfigInfo::hasTRTGeometry();
      return idConfigured();
    }
    return true;
  }
  QString selectionName(QCheckBox* control) const {
    QString label = control->text().remove('&').trimmed();
    if (label.isEmpty()) label = control->accessibleName();
    if (label.isEmpty()) label = control->objectName();
    if (idPage->isAncestorOf(control)) {
      const QString name = control->objectName();
      if (name.contains("Surfaces")) label += " surfaces";
      else if (name.contains("Layers")) label += " layers";
      label.prepend("Inner Detector: ");
    }
    return label;
  }
  QString configurationNotice() const {
    QStringList absent;
    if (!idConfigured()) absent << "Inner Detector";
    else {
      if (!VP1JobConfigInfo::hasPixelGeometry() && !VP1JobConfigInfo::hasITkGeometry()) absent << "Pixel";
      if (!VP1JobConfigInfo::hasSCTGeometry() && !VP1JobConfigInfo::hasITkGeometry()) absent << "SCT/Strip";
      if (!VP1JobConfigInfo::hasTRTGeometry()) absent << "TRT";
    }
    if (!VP1JobConfigInfo::hasLArGeometry()) absent << "LAr calorimeters";
    if (!VP1JobConfigInfo::hasTileGeometry()) absent << "Tile calorimeter";
    if (!VP1JobConfigInfo::hasMuonGeometry()) absent << "Muon Spectrometer";
    return absent.isEmpty() ? QString() : "Not configured in this job: " + absent.join(", ") +
      ". Corresponding categories remain disabled unless geometry is found during Retrieve.";
  }
  QString updateAvailability() {
    updateSmallWheelControls();
    QStringList missing;
    bool anyGeometry = false;
    for (const auto& entry : checkBoxSwitchMap) {
      auto* control = qobject_cast<QCheckBox*>(entry.first);
      if (!control || control == checkBox_ClipPlane) continue;
      const bool found = VP1TrackingGeometry::hasDisplayableShape(entry.second.first);
      auto state = VP1TrackingGeometry::availability(configuredFor(control), found);
      if (control == checkBox_msCSvol || control == checkBox_msCSlay)
        state = VP1TrackingGeometry::smallWheelAvailability(false, cscConfigured,
          nswConfigured(), foundNSW(), found);
      else if (control == checkBox_msMMvol || control == checkBox_msMMlay)
        state = VP1TrackingGeometry::availability(mmConfigured || foundMM, found);
      else if (control == checkBox_msSTGCvol || control == checkBox_msSTGClay)
        state = VP1TrackingGeometry::availability(stgcConfigured || foundSTGC, found);
      const bool available = state == VP1TrackingGeometry::Availability::Available;
      anyGeometry |= available;
      control->setEnabled(available);
      if (!available) {
        const QSignalBlocker blocked(control);
        control->setChecked(false);
        const QString reason = state == VP1TrackingGeometry::Availability::NotConfigured
          ? "Not configured in this job."
          : "Detector geometry is present in this job, but this VP1 category has no displayable objects. "
            "The tracking geometry may not contain corresponding objects, or VP1 may not classify or render them. "
            "Please contact the VP1 developers at hn-atlas-vp1-help@cern.ch.";
        control->setToolTip(reason);
        if (state == VP1TrackingGeometry::Availability::NoObjects)
          missing << selectionName(control);
      }
    }
    checkBox_ClipPlane->setEnabled(anyGeometry);
    checkBox_outlines->setEnabled(anyGeometry);
    checkBox_customOutline->setEnabled(anyGeometry);
    checkBox_cylinderLighting->setEnabled(anyGeometry);
    checkBox_thickness->setEnabled(anyGeometry);
    QStringList notices;
    const QString config = configurationNotice();
    if (!config.isEmpty()) notices << config;
    if (!missing.isEmpty()) {
      missing.sort();
      notices << QString("Empty VP1 categories with detector geometry present (%1)\n"
                         "• %2\nPlease contact the VP1 developers at hn-atlas-vp1-help@cern.ch.")
                   .arg(missing.size()).arg(missing.join("\n• "));
    }
    const QString notice = notices.join("\n\n");
    availabilityLabel->setText(notice.isEmpty()
      ? "Tracking geometry loaded. Available categories are enabled." : notice);
    availabilityLabel->setToolTip(notice);
    availabilityLabel->setStyleSheet(notice.isEmpty() ? QString() :
      "QLabel { background-color: #fff0c2; color: #332600; padding: 6px; border: 1px solid #bd8c00; }");
    return notice;
  }
  std::vector<QCheckBox*> geometryCheckBoxes;
  bool initialGeometryViewSet = false;

  // for signal handling
  bool senderMapFilled = false;
  std::map<QObject*,std::pair<SoSwitch*,bool> >   checkBoxSwitchMap;
  std::vector<VP1ExtraSepLayerHelper*>            sepHelperContainer;

  // Tracking volumes 
  SoSwitch* volswitch = nullptr;
  VP1ExtraSepLayerHelper * sephelper_vol = nullptr;
  
  // Beam pipe
  SoSwitch* beamPipeSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_beamPipe = nullptr;
  
  // Pixel section
  SoSwitch* pixSurfBarrelSwitch = nullptr;
  SoSwitch* pixSurfECASwitch = nullptr;
  SoSwitch* pixSurfECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_pixSurfBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_pixSurfECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_pixSurfECC = nullptr;               

  SoSwitch* pixLayBarrelSwitch = nullptr;
  SoSwitch* pixLayECASwitch = nullptr;
  SoSwitch* pixLayECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_pixLayBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_pixLayECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_pixLayECC = nullptr;               
  
  // SCT section
  SoSwitch* sctSurfBarrelSwitch = nullptr;
  SoSwitch* sctSurfECASwitch = nullptr;
  SoSwitch* sctSurfECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_sctSurfBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_sctSurfECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_sctSurfECC = nullptr;               

  SoSwitch* sctLayBarrelSwitch = nullptr;
  SoSwitch* sctLayECASwitch = nullptr;
  SoSwitch* sctLayECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_sctLayBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_sctLayECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_sctLayECC = nullptr;               

  // TRT section
  SoSwitch* trtSurfBarrelSwitch = nullptr;
  SoSwitch* trtSurfECASwitch = nullptr;
  SoSwitch* trtSurfECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_trtSurfBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_trtSurfECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_trtSurfECC = nullptr;               

  SoSwitch* trtLayBarrelSwitch = nullptr;
  SoSwitch* trtLayECASwitch = nullptr;
  SoSwitch* trtLayECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_trtLayBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_trtLayECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_trtLayECC = nullptr;    
  
  // Passive layers           
  SoSwitch* passiveLayBarrelSwitch = nullptr;
  SoSwitch* passiveLayECASwitch = nullptr;
  SoSwitch* passiveLayECCSwitch = nullptr;
  VP1ExtraSepLayerHelper* sephelper_passiveLayBarrel = nullptr;
  VP1ExtraSepLayerHelper* sephelper_passiveLayECA = nullptr;
  VP1ExtraSepLayerHelper* sephelper_passiveLayECC = nullptr;    

  
  SoSwitch* clipswitch = nullptr;
  SoSFPlane clipPlaneEquation;
  SoSwitch* msBswitch = nullptr;
  SoSwitch* msIswitch = nullptr;
  SoSwitch* msOswitch = nullptr;
  SoSwitch* msBIswitch = nullptr;
  SoSwitch* msBMswitch = nullptr;
  SoSwitch* msBOswitch = nullptr;
  SoSwitch* msEIswitch = nullptr;
  SoSwitch* msEMswitch = nullptr;
  SoSwitch* msEOswitch = nullptr;
  SoSwitch* msCSswitch = nullptr;
  SoSwitch* msMMswitch = nullptr;
  SoSwitch* msSTGCswitch = nullptr;
  SoSwitch* msTGswitch = nullptr;
  SoSwitch* msBIlayswitch = nullptr;
  SoSwitch* msBMlayswitch = nullptr;
  SoSwitch* msBOlayswitch = nullptr;
  SoSwitch* msEIlayswitch = nullptr;
  SoSwitch* msEMlayswitch = nullptr;
  SoSwitch* msEOlayswitch = nullptr;
  SoSwitch* msCSlayswitch = nullptr;
  SoSwitch* msMMlayswitch = nullptr;
  SoSwitch* msSTGClayswitch = nullptr;
  SoSwitch* msTGlayswitch = nullptr;
  SoSwitch* msBTenvswitch = nullptr;
  SoSwitch* msETenvswitch = nullptr;
  SoSwitch* msShenvswitch = nullptr;
  SoSwitch* msFeenvswitch = nullptr;
  SoSwitch* msRaenvswitch = nullptr;
  SoSwitch* msOtherEnvswitch = nullptr;
  SoSwitch* msBTdlswitch = nullptr;
  SoSwitch* msETdlswitch = nullptr;
  SoSwitch* msShdlswitch = nullptr;
  SoSwitch* msFedlswitch = nullptr;
  SoSwitch* msRadlswitch = nullptr;
  SoSwitch* msOtherDLswitch = nullptr;


  VP1ExtraSepLayerHelper * sephelper_msB = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msI = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msO = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBI = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBM = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBO = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msEI = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msEM = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msEO = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msCS = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msMM = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msSTGC = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msTG = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBIlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBMlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBOlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msEIlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msEMlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msEOlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msCSlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msMMlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msSTGClay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msTGlay = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBTenv = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msETenv = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msShenv = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msFeenv = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msRaenv = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msOtherEnv = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msBTdl = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msETdl = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msShdl = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msFedl = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msRadl = nullptr;
  VP1ExtraSepLayerHelper * sephelper_msOtherDL = nullptr;

  TrackingVolumeToSoNode* trackvol2sonode = nullptr;
  SurfaceToSoNode*        surface2sonode = nullptr;

  // widgets for the sidepane
  QLineEdit*   lineEdit_TrackingGeometryName = nullptr;
  
  QPushButton* pushButton_Retrieve = nullptr;
  QCheckBox*   checkBox_TrackingVolumes = nullptr;

  QCheckBox*   checkBox_pixSurfBarrel = nullptr;
  QCheckBox*   checkBox_pixSurfECA = nullptr;
  QCheckBox*   checkBox_pixSurfECC = nullptr;               
  QCheckBox*   checkBox_sctSurfBarrel = nullptr;
  QCheckBox*   checkBox_sctSurfECA = nullptr;
  QCheckBox*   checkBox_sctSurfECC = nullptr;
  QCheckBox*   checkBox_trtSurfBarrel = nullptr;
  QCheckBox*   checkBox_trtSurfECA = nullptr;
  QCheckBox*   checkBox_trtSurfECC = nullptr;
               
  QCheckBox*   checkBox_beamPipe = nullptr;
  QCheckBox*   checkBox_pixLayBarrel = nullptr;
  QCheckBox*   checkBox_pixLayECA = nullptr;
  QCheckBox*   checkBox_pixLayECC = nullptr;               
  QCheckBox*   checkBox_sctLayBarrel = nullptr;
  QCheckBox*   checkBox_sctLayECA = nullptr;
  QCheckBox*   checkBox_sctLayECC = nullptr;
  QCheckBox*   checkBox_trtLayBarrel = nullptr;
  QCheckBox*   checkBox_trtLayECA = nullptr;
  QCheckBox*   checkBox_trtLayECC = nullptr;
  QCheckBox*   checkBox_passiveLayBarrel = nullptr;
  QCheckBox*   checkBox_passiveLayECA = nullptr;
  QCheckBox*   checkBox_passiveLayECC = nullptr;

  std::vector<std::string>      surfacesNames;
  
  QCheckBox*   checkBox_ClipPlane = nullptr;
  QCheckBox*   checkBox_MuonStaticFrameB = nullptr;
  QCheckBox*   checkBox_MuonStaticFrameI = nullptr;
  QCheckBox*   checkBox_MuonStaticFrameO = nullptr;
  QCheckBox*   checkBox_msBIvol = nullptr;
  QCheckBox*   checkBox_msBIlay = nullptr;
  QCheckBox*   checkBox_msBMvol = nullptr;
  QCheckBox*   checkBox_msBMlay = nullptr;
  QCheckBox*   checkBox_msBOvol = nullptr;
  QCheckBox*   checkBox_msBOlay = nullptr;
  QCheckBox*   checkBox_msEIvol = nullptr;
  QCheckBox*   checkBox_msEIlay = nullptr;
  QCheckBox*   checkBox_msEMvol = nullptr;
  QCheckBox*   checkBox_msEMlay = nullptr;
  QCheckBox*   checkBox_msEOvol = nullptr;
  QCheckBox*   checkBox_msEOlay = nullptr;
  QCheckBox*   checkBox_msCSvol = nullptr;
  QCheckBox*   checkBox_msMMvol = nullptr;
  QCheckBox*   checkBox_msSTGCvol = nullptr;
  QCheckBox*   checkBox_msCSlay = nullptr;
  QCheckBox*   checkBox_msMMlay = nullptr;
  QCheckBox*   checkBox_msSTGClay = nullptr;
  QCheckBox*   checkBox_msTGvol = nullptr;
  QCheckBox*   checkBox_msTGlay = nullptr;
  QCheckBox*   checkBox_msBTenv = nullptr;
  QCheckBox*   checkBox_msETenv = nullptr;
  QCheckBox*   checkBox_msShenv = nullptr;
  QCheckBox*   checkBox_msFeenv = nullptr;
  QCheckBox*   checkBox_msRaenv = nullptr;
  QCheckBox*   checkBox_msOtherEnv = nullptr;
  QCheckBox*   checkBox_msBTdl = nullptr;
  QCheckBox*   checkBox_msETdl = nullptr;
  QCheckBox*   checkBox_msShdl = nullptr;
  QCheckBox*   checkBox_msFedl = nullptr;
  QCheckBox*   checkBox_msRadl = nullptr;
  QCheckBox*   checkBox_msOtherDL = nullptr;

  // variables keeping some defaults
  QString initialTrackingGeometryName;

  // global stuff
  SoSeparator*  root = nullptr;

  QCheckBox* checkBox_customOutline = nullptr;
  VP1MaterialButton* customOutlineButton = nullptr;
  VP1TrackingGeometry::OutlineColourOverride outlineOverride;
  QCheckBox* checkBox_cylinderLighting = nullptr;
  SoSFEnum cylinderLighting;
  QCheckBox* checkBox_thickness = nullptr;
  SoSFInt32 thicknessVisibility;
  SoSFInt32 referenceVisibility;
  QCheckBox* checkBox_outlines = nullptr;
  SoSFInt32 outlineVisibility;

  QProgressDialog* loadingDialog = nullptr;
  QElapsedTimer loadingUpdateTimer;
  QString loadingStage;
  VP1TrackingGeometry::RetrievalVolumeReport volumeReport;
  QString retrievalReport;
  QStringList reportDiagnostics;
  QPushButton* saveReportButton = nullptr;
  void recordVolume(const Trk::TrackingVolume* volume, bool detachedMuon = false) {
    if (!volume || volumeReport.visited.count(volume)) return;
    const std::string& name = volume->volumeName();
    QString subsystem = "Other / containers";
    if (VP1TrackingGeometry::caloCategory(name, volume->geometrySignature() == Trk::Calo) >= 0)
      subsystem = "Calorimeter";
    else if (detachedMuon || VP1TrackingGeometry::isMuonFrameVolume(name, volume->geometrySignature()))
      subsystem = "Muon Spectrometer";
    else if (VP1TrackingGeometry::isInnerDetectorVolume(name, volume->geometrySignature()))
      subsystem = "Inner Detector";
    std::ostringstream bounds;
    bounds << volume->volumeBounds();
    const auto& centre = volume->center();
    volumeReport.record(volume, subsystem,
      QString("%1 | centre=(%2, %3, %4) mm | %5 | colourCode=%6")
        .arg(QString::fromStdString(name)).arg(centre.x(),0,'g',12)
        .arg(centre.y(),0,'g',12).arg(centre.z(),0,'g',12)
        .arg(QString::fromStdString(bounds.str())).arg(volume->colorCode()));
  }
  unsigned int loadingVolumes = 0;
  unsigned int loadingLayers = 0;
  unsigned int loadingSurfaces = 0;

  void updateLoadingProgress(const QString& stage = QString())
  {
    if (!loadingDialog) return;
    if (!stage.isEmpty()) loadingStage = stage;
    else if (loadingUpdateTimer.isValid() && loadingUpdateTimer.elapsed() < 100) return;
    loadingUpdateTimer.restart();
    loadingDialog->setLabelText(loadingStage +
      QString("\nProcessed: %1 volumes, %2 layers, %3 surfaces")
        .arg(loadingVolumes).arg(loadingLayers).arg(loadingSurfaces) +
      "\n\nUnique volumes by subsystem:\n" + volumeReport.summary());
    // Keep the busy indicator painting while scene construction runs on the
    // GUI thread. Ignore input so the partially built scene cannot be edited.
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
  }

  SoNode* layerNode(const Trk::Layer* layer, unsigned int colorCode)
  {
    const Trk::Surface& surface = layer->surfaceRepresentation();
    SoNode* node = VP1TrackingGeometry::trackingSurface(
      surface, &outlineVisibility,
      colorCodeConverter.getMaterialFromColorCode(colorCode)->diffuseColor[0], &cylinderLighting, &outlineOverride);
    if (!node) node = surface2sonode->translateSurface(surface);
    if (!node) return nullptr;
    if (SoSeparator* extent = VP1TrackingGeometry::thicknessEnvelope(
          surface, layer->thickness(), &thicknessVisibility, &outlineVisibility,
          colorCodeConverter.getMaterialFromColorCode(colorCode)->diffuseColor[0], &outlineOverride)) {
      auto* combined = new SoSeparator;
      auto* reference = new SoSwitch;
      reference->whichChild.connectFrom(&referenceVisibility);
      reference->addChild(node);
      combined->addChild(reference);
      combined->addChild(extent);
      return inspectSurface(combined, surface, layer);
    }
    return inspectSurface(node, surface, layer);
  }

  ColorCodeConverter colorCodeConverter;
};

//_____________________________________________________________________________________
VP1TrackingGeometrySystem::VP1TrackingGeometrySystem()
  : IVP13DSystemSimple("TrkGeo",
		       "This system displays the tracking geometry.",
		       "Andreas.Salzburger@cern.ch"),
    m_d( new Imp)
{
  m_d->retrieveSuccess = false;
  m_d->outlineVisibility = SO_SWITCH_ALL;
  m_d->thicknessVisibility = SO_SWITCH_NONE;
  m_d->referenceVisibility = SO_SWITCH_ALL;
  m_d->cylinderLighting = SoLightModel::BASE_COLOR;
  m_d->senderMapFilled = false;
  m_d->volswitch = nullptr;
  
  // beam pipe
  m_d->beamPipeSwitch = nullptr;
  m_d->sephelper_beamPipe = nullptr;
  
  // Pixel section
  m_d->pixSurfBarrelSwitch = nullptr;
  m_d->pixSurfECASwitch  = nullptr;
  m_d->pixSurfECCSwitch  = nullptr;
  m_d->sephelper_pixSurfBarrel = nullptr;
  m_d->sephelper_pixSurfECA  = nullptr;
  m_d->sephelper_pixSurfECC  = nullptr;               

  m_d->pixLayBarrelSwitch = nullptr;
  m_d->pixLayECASwitch  = nullptr;
  m_d->pixLayECCSwitch  = nullptr;
  m_d->sephelper_pixLayBarrel = nullptr;
  m_d->sephelper_pixLayECA  = nullptr;
  m_d->sephelper_pixLayECC  = nullptr;            
  
  // SCT section
  m_d->sctSurfBarrelSwitch = nullptr;
  m_d->sctSurfECASwitch  = nullptr;
  m_d->sctSurfECCSwitch  = nullptr;
  m_d->sephelper_sctSurfBarrel = nullptr;
  m_d->sephelper_sctSurfECA  = nullptr;
  m_d->sephelper_sctSurfECC  = nullptr;           

  m_d->sctLayBarrelSwitch = nullptr;
  m_d->sctLayECASwitch  = nullptr;
  m_d->sctLayECCSwitch  = nullptr;
  m_d->sephelper_sctLayBarrel = nullptr;
  m_d->sephelper_sctLayECA  = nullptr;
  m_d->sephelper_sctLayECC  = nullptr;              

  // TRT section
  m_d->trtSurfBarrelSwitch = nullptr;
  m_d->trtSurfECASwitch  = nullptr;
  m_d->trtSurfECCSwitch  = nullptr;
  m_d->sephelper_trtSurfBarrel = nullptr;
  m_d->sephelper_trtSurfECA  = nullptr;
  m_d->sephelper_trtSurfECC  = nullptr;           

  m_d->trtLayBarrelSwitch = nullptr;
  m_d->trtLayECASwitch  = nullptr;
  m_d->trtLayECCSwitch  = nullptr;
  m_d->sephelper_trtLayBarrel = nullptr;
  m_d->sephelper_trtLayECA  = nullptr;
  m_d->sephelper_trtLayECC  = nullptr;

  // passive layers
  m_d->passiveLayBarrelSwitch = nullptr;
  m_d->passiveLayECASwitch  = nullptr;
  m_d->passiveLayECCSwitch  = nullptr;
  m_d->sephelper_passiveLayBarrel = nullptr;
  m_d->sephelper_passiveLayECA  = nullptr;
  m_d->sephelper_passiveLayECC  = nullptr;

  m_d->clipswitch = nullptr;
  m_d->msBswitch = nullptr;
  m_d->msIswitch = nullptr;
  m_d->msOswitch = nullptr;
  m_d->msBIswitch = nullptr;
  m_d->msBMswitch = nullptr;
  m_d->msBOswitch = nullptr;
  m_d->msEIswitch = nullptr;
  m_d->msEMswitch = nullptr;
  m_d->msEOswitch = nullptr;
  m_d->msCSswitch = nullptr;
  m_d->msMMswitch = nullptr;
  m_d->msSTGCswitch = nullptr;
  m_d->msTGswitch = nullptr;
  m_d->msBIlayswitch = nullptr;
  m_d->msBMlayswitch = nullptr;
  m_d->msBOlayswitch = nullptr;
  m_d->msEIlayswitch = nullptr;
  m_d->msEMlayswitch = nullptr;
  m_d->msEOlayswitch = nullptr;
  m_d->msCSlayswitch = nullptr;
  m_d->msMMlayswitch = nullptr;
  m_d->msSTGClayswitch = nullptr;
  m_d->msTGlayswitch = nullptr;
  m_d->msBTenvswitch = nullptr;
  m_d->msETenvswitch = nullptr;
  m_d->msShenvswitch = nullptr;
  m_d->msFeenvswitch = nullptr;
  m_d->msRaenvswitch = nullptr;
  m_d->msOtherEnvswitch = nullptr;
  m_d->msBTdlswitch = nullptr;
  m_d->msETdlswitch = nullptr;
  m_d->msShdlswitch = nullptr;
  m_d->msFedlswitch = nullptr;
  m_d->msRadlswitch = nullptr;
  m_d->msOtherDLswitch = nullptr;

  m_d->sephelper_vol = nullptr;
  m_d->sephelper_msB = nullptr;
  m_d->sephelper_msI = nullptr;
  m_d->sephelper_msO = nullptr;
  m_d->sephelper_msBI = nullptr;
  m_d->sephelper_msBM = nullptr;
  m_d->sephelper_msBO = nullptr;
  m_d->sephelper_msEI = nullptr;
  m_d->sephelper_msEM = nullptr;
  m_d->sephelper_msEO = nullptr;
  m_d->sephelper_msCS = nullptr;
  m_d->sephelper_msMM = nullptr;
  m_d->sephelper_msSTGC = nullptr;
  m_d->sephelper_msTG = nullptr;
  m_d->sephelper_msBIlay = nullptr;
  m_d->sephelper_msBMlay = nullptr;
  m_d->sephelper_msBOlay = nullptr;
  m_d->sephelper_msEIlay = nullptr;
  m_d->sephelper_msEMlay = nullptr;
  m_d->sephelper_msEOlay = nullptr;
  m_d->sephelper_msCSlay = nullptr;
  m_d->sephelper_msMMlay = nullptr;
  m_d->sephelper_msSTGClay = nullptr;
  m_d->sephelper_msTGlay = nullptr;
  m_d->sephelper_msBTenv = nullptr;
  m_d->sephelper_msETenv = nullptr;
  m_d->sephelper_msShenv = nullptr;
  m_d->sephelper_msFeenv = nullptr;
  m_d->sephelper_msRaenv = nullptr;
  m_d->sephelper_msOtherEnv = nullptr;
  m_d->sephelper_msBTdl = nullptr;
  m_d->sephelper_msETdl = nullptr;
  m_d->sephelper_msShdl = nullptr;
  m_d->sephelper_msFedl = nullptr;
  m_d->sephelper_msRadl = nullptr;
  m_d->sephelper_msOtherDL = nullptr;

  m_d->trackvol2sonode = nullptr;
  m_d->surface2sonode = nullptr;

  m_d->lineEdit_TrackingGeometryName = nullptr;
  m_d->pushButton_Retrieve = nullptr;
  
  m_d->checkBox_pixSurfBarrel     = nullptr;
  m_d->checkBox_pixSurfECA        = nullptr;
  m_d->checkBox_pixSurfECC        = nullptr; 
  m_d->checkBox_sctSurfBarrel     = nullptr;
  m_d->checkBox_sctSurfECA        = nullptr;
  m_d->checkBox_sctSurfECC        = nullptr;
  m_d->checkBox_trtSurfBarrel     = nullptr;
  m_d->checkBox_trtSurfECA        = nullptr;
  m_d->checkBox_trtSurfECC        = nullptr;
  
  m_d->checkBox_beamPipe          = nullptr;    
  m_d->checkBox_pixLayBarrel      = nullptr;
  m_d->checkBox_pixLayECA         = nullptr;
  m_d->checkBox_pixLayECC         = nullptr;  
  m_d->checkBox_sctLayBarrel      = nullptr;
  m_d->checkBox_sctLayECA         = nullptr;
  m_d->checkBox_sctLayECC         = nullptr;
  m_d->checkBox_trtLayBarrel      = nullptr;
  m_d->checkBox_trtLayECA         = nullptr;
  m_d->checkBox_trtLayECC         = nullptr;
  m_d->checkBox_passiveLayBarrel  = nullptr;
  m_d->checkBox_passiveLayECA     = nullptr;
  m_d->checkBox_passiveLayECC     = nullptr;
  
  m_d->checkBox_TrackingVolumes = nullptr;
  m_d->checkBox_ClipPlane = nullptr;
  m_d->checkBox_MuonStaticFrameB = nullptr;
  m_d->checkBox_MuonStaticFrameI = nullptr;
  m_d->checkBox_MuonStaticFrameO = nullptr;
  m_d->checkBox_msBIvol = nullptr;
  m_d->checkBox_msBMvol = nullptr;
  m_d->checkBox_msBOvol = nullptr;
  m_d->checkBox_msEIvol = nullptr;
  m_d->checkBox_msEMvol = nullptr;
  m_d->checkBox_msEOvol = nullptr;
  m_d->checkBox_msCSvol = nullptr;
  m_d->checkBox_msMMvol = nullptr;
  m_d->checkBox_msSTGCvol = nullptr;
  m_d->checkBox_msTGvol = nullptr;
  m_d->checkBox_msBIlay = nullptr;
  m_d->checkBox_msBMlay = nullptr;
  m_d->checkBox_msBOlay = nullptr;
  m_d->checkBox_msEIlay = nullptr;
  m_d->checkBox_msEMlay = nullptr;
  m_d->checkBox_msEOlay = nullptr;
  m_d->checkBox_msCSlay = nullptr;
  m_d->checkBox_msMMlay = nullptr;
  m_d->checkBox_msSTGClay = nullptr;
  m_d->checkBox_msTGlay = nullptr;
  m_d->checkBox_msBTenv = nullptr;
  m_d->checkBox_msETenv = nullptr;
  m_d->checkBox_msShenv = nullptr;
  m_d->checkBox_msFeenv = nullptr;
  m_d->checkBox_msRaenv = nullptr;
  m_d->checkBox_msOtherEnv = nullptr;
  m_d->checkBox_msBTdl = nullptr;
  m_d->checkBox_msETdl = nullptr;
  m_d->checkBox_msShdl = nullptr;
  m_d->checkBox_msFedl = nullptr;
  m_d->checkBox_msRadl = nullptr;
  m_d->checkBox_msOtherDL = nullptr;

  m_d->initialTrackingGeometryName    = "AtlasTrackingGeometry";

  m_d->root = nullptr;
}

//_____________________________________________________________________________________
VP1TrackingGeometrySystem::~VP1TrackingGeometrySystem()
{
    
  std::vector<VP1ExtraSepLayerHelper*>::iterator sepHelperIter    =  m_d->sepHelperContainer.begin();    
  std::vector<VP1ExtraSepLayerHelper*>::iterator sepHelperIterEnd =  m_d->sepHelperContainer.end();    
  for ( ; sepHelperIter != sepHelperIterEnd; ++sepHelperIter){   
      if ((*sepHelperIter)) {
          SoSeparator * sep = (*sepHelperIter)->topSeparator();
          delete (*sepHelperIter);
          sep->unref();
      } 
  }

  delete m_d->trackvol2sonode;
  delete m_d->surface2sonode;
  delete m_d;
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::buildPermanentSceneGraph(StoreGateSvc*, SoSeparator *root)
{
  m_d->root = root;
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::systemuncreate()
{
  deselectAll();
  m_d->selectedObject = nullptr;
  m_d->selection.clear();
  m_d->root = nullptr;
}

void VP1TrackingGeometrySystem::userPickedNode(SoNode*, SoPath* path)
{
  const auto object = m_d->selection.find(path);
  if (!object.node) return;
  QStringList categories;
  for (int i=0; i<path->getLength(); ++i) {
    for (const auto& entry : m_d->checkBoxSwitchMap) {
      if (entry.second.first != path->getNode(i)) continue;
      auto* control = qobject_cast<QCheckBox*>(entry.first);
      if (control && control != m_d->checkBox_ClipPlane)
        categories << m_d->selectionName(control);
    }
  }
  const QString details = "Collection: " + categories.join(" / ") + "\n" + object.details +
    "\nRenderer(s), including alternative representations: " + m_d->rendererNames(object.node);
  m_d->selectedObject = object.node;
  m_d->selectedDetails->setPlainText(details);
  m_d->hideSelected->setEnabled(true);
  if (m_d->printOnPick->isChecked()) {
    message("================================================================");
    message("Selected tracking-geometry object");
    message("----------------------------------------------------------------");
    for (const QString& line : details.split('\n')) message(line);
    message("================================================================");
  }
  // Select the instance wrapper, including its fill, border and thickness view.
  path->truncate(object.pathIndex+1);
  if (m_d->zoomOnPick->isChecked() && m_d->root)
    for (SoCamera* camera : getCameraList())
      VP1CameraHelper::animatedZoomToSubTree(camera, m_d->root, object.node, 0.0);
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::retrieveTrackingGeometry()
{
  if (m_d->loadingDialog) return;
  if( m_d->retrieveSuccess)
  {
    message( "TrackingGeometry has already been successfully retrieved");
    return;
  }

  VP1JobConfigInfo::ensureInit(this);
  if (!(VP1JobConfigInfo::hasMuonGeometry()
	||VP1JobConfigInfo::hasLArGeometry()
	||VP1JobConfigInfo::hasTileGeometry()
	||VP1JobConfigInfo::hasPixelGeometry()
	||VP1JobConfigInfo::hasSCTGeometry()
	||VP1JobConfigInfo::hasITkGeometry()
	||VP1JobConfigInfo::hasTRTGeometry()))
  {
    message("Error: Geometry not configured!");
    return;
  }

  if (!m_d->lineEdit_TrackingGeometryName) {
    message("Error: retrieveTrackingGeometry() invoked before controller built!");
    return;
  }

  const QString geometryKey = m_d->lineEdit_TrackingGeometryName->text().trimmed();
  if (geometryKey.isEmpty()) {
    message("Error: Enter a tracking geometry conditions key (normally AtlasTrackingGeometry).");
    return;
  }

  QProgressDialog loading("Loading tracking geometry...", QString(), 0, 0,
                          m_d->lineEdit_TrackingGeometryName->window());
  loading.setWindowTitle("Loading tracking geometry");
  loading.setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint);
  loading.setWindowModality(Qt::ApplicationModal);
  loading.setCancelButton(nullptr);
  loading.setMinimumDuration(0);
  loading.setAutoClose(false);
  loading.setAutoReset(false);
  QScopedValueRollback<QProgressDialog*> loadingGuard(m_d->loadingDialog, &loading);
  m_d->loadingVolumes = m_d->loadingLayers = m_d->loadingSurfaces = 0;
  m_d->volumeReport = {};
  m_d->reportDiagnostics.clear();
  m_d->foundMM = m_d->foundSTGC = false;
  m_d->frameCounts = {};
  m_d->frameFallbackColours = 0;
  m_d->shieldingEnvelopes = m_d->shieldingLayersOrDenseVolumes = 0;
  m_d->retrievalReport.clear();
  m_d->saveReportButton->setEnabled(false);
  loading.show();
  message("Loading tracking geometry. Building the display scene may take a moment.");
  m_d->updateLoadingProgress("Reading tracking geometry...");

  message("Trying to retrieve TrackingGeometry '" + geometryKey + "' from ConditionStore");
  const Trk::TrackingGeometry* trackingGeometry = nullptr;
  try {
    SG::ReadCondHandleKey<Trk::TrackingGeometry> key{geometryKey.toStdString()};
    if (key.initialize().isFailure()) {
      message("Error: Could not initialize tracking geometry conditions key '" + geometryKey + "'.");
      return;
    }
    SG::ReadCondHandle<Trk::TrackingGeometry> geometry{key, Gaudi::Hive::currentContext()};
    if (geometry.isValid()) trackingGeometry = *geometry;
  } catch (const std::exception& error) {
    message("Error reading tracking geometry conditions: " + QString::fromStdString(error.what()));
    return;
  }
  if (!trackingGeometry) {
    message("Error: TrackingGeometry '" + geometryKey + "' is unavailable for the current event. "
            "Configure TrackingGeometryCondAlgCfg and process an event before retrieving geometry.");
    return;
  }
  message("Successfully retrieved TrackingGeometry '" + geometryKey + "' from ConditionStore");

  /*-----------------------------------------------------------------------
   *  Setup scene if retrieval was successful
   *-----------------------------------------------------------------------*/
  m_d->lineEdit_TrackingGeometryName->setReadOnly( true);
  m_d->pushButton_Retrieve->setEnabled( false);

  m_d->updateLoadingProgress("Preparing display groups...");

  // Pixel section
  m_d->beamPipeSwitch          = new SoSwitch(); 
  m_d->pixSurfBarrelSwitch     = new SoSwitch(); 
  m_d->pixSurfECASwitch        = new SoSwitch(); 
  m_d->pixSurfECCSwitch        = new SoSwitch(); 
  m_d->pixLayBarrelSwitch      = new SoSwitch(); 
  m_d->pixLayECASwitch         = new SoSwitch(); 
  m_d->pixLayECCSwitch         = new SoSwitch(); 
  m_d->sctSurfBarrelSwitch     = new SoSwitch(); 
  m_d->sctSurfECASwitch        = new SoSwitch(); 
  m_d->sctSurfECCSwitch        = new SoSwitch(); 
  m_d->sctLayBarrelSwitch      = new SoSwitch(); 
  m_d->sctLayECASwitch         = new SoSwitch(); 
  m_d->sctLayECCSwitch         = new SoSwitch(); 
  m_d->trtSurfBarrelSwitch     = new SoSwitch(); 
  m_d->trtSurfECASwitch        = new SoSwitch(); 
  m_d->trtSurfECCSwitch        = new SoSwitch(); 
  m_d->trtLayBarrelSwitch      = new SoSwitch(); 
  m_d->trtLayECASwitch         = new SoSwitch(); 
  m_d->trtLayECCSwitch         = new SoSwitch(); 
  m_d->passiveLayBarrelSwitch  = new SoSwitch(); 
  m_d->passiveLayECASwitch     = new SoSwitch(); 
  m_d->passiveLayECCSwitch     = new SoSwitch(); 

  m_d->beamPipeSwitch->whichChild = SO_SWITCH_NONE;
  m_d->pixSurfBarrelSwitch->whichChild = SO_SWITCH_NONE;
  m_d->pixSurfECASwitch->whichChild = SO_SWITCH_NONE;
  m_d->pixSurfECCSwitch->whichChild = SO_SWITCH_NONE; 
  m_d->pixLayBarrelSwitch->whichChild = SO_SWITCH_NONE;  
  m_d->pixLayECASwitch->whichChild = SO_SWITCH_NONE;
  m_d->pixLayECCSwitch->whichChild = SO_SWITCH_NONE; 
  m_d->sctSurfBarrelSwitch->whichChild = SO_SWITCH_NONE;
  m_d->sctSurfECASwitch->whichChild = SO_SWITCH_NONE;
  m_d->sctSurfECCSwitch->whichChild = SO_SWITCH_NONE; 
  m_d->sctLayBarrelSwitch->whichChild = SO_SWITCH_NONE;
  m_d->sctLayECASwitch->whichChild = SO_SWITCH_NONE;
  m_d->sctLayECCSwitch->whichChild = SO_SWITCH_NONE; 
  m_d->trtSurfBarrelSwitch->whichChild = SO_SWITCH_NONE;
  m_d->trtSurfECASwitch->whichChild = SO_SWITCH_NONE;
  m_d->trtSurfECCSwitch->whichChild = SO_SWITCH_NONE; 
  m_d->trtLayBarrelSwitch->whichChild = SO_SWITCH_NONE;
  m_d->trtLayECASwitch->whichChild  = SO_SWITCH_NONE;
  m_d->trtLayECCSwitch->whichChild  = SO_SWITCH_NONE; 
  m_d->passiveLayBarrelSwitch->whichChild = SO_SWITCH_NONE;
  m_d->passiveLayECASwitch->whichChild  = SO_SWITCH_NONE;
  m_d->passiveLayECCSwitch->whichChild  = SO_SWITCH_NONE;

  SoSeparator* sep_beamPipe = new SoSeparator();  sep_beamPipe->ref();
  SoSeparator* sep_pixSurfBarrel = new SoSeparator();  sep_pixSurfBarrel->ref();
  SoSeparator* sep_pixSurfECA  = new SoSeparator();  sep_pixSurfECA->ref(); 
  SoSeparator* sep_pixSurfECC  = new SoSeparator();  sep_pixSurfECC->ref();              
  SoSeparator* sep_pixLayBarrel  = new SoSeparator();  sep_pixLayBarrel->ref(); 
  SoSeparator* sep_pixLayECA   = new SoSeparator();  sep_pixLayECA->ref();  
  SoSeparator* sep_pixLayECC   = new SoSeparator();  sep_pixLayECC->ref();            
  SoSeparator* sep_sctSurfBarrel = new SoSeparator();  sep_sctSurfBarrel->ref();
  SoSeparator* sep_sctSurfECA  = new SoSeparator();  sep_sctSurfECA->ref(); 
  SoSeparator* sep_sctSurfECC  = new SoSeparator();  sep_sctSurfECC->ref();          
  SoSeparator* sep_sctLayBarrel  = new SoSeparator();  sep_sctLayBarrel->ref(); 
  SoSeparator* sep_sctLayECA        = new SoSeparator();  sep_sctLayECA->ref();  
  SoSeparator* sep_sctLayECC        = new SoSeparator();  sep_sctLayECC->ref();              
  SoSeparator* sep_trtSurfBarrel    = new SoSeparator();  sep_trtSurfBarrel->ref();
  SoSeparator* sep_trtSurfECA       = new SoSeparator();  sep_trtSurfECA->ref(); 
  SoSeparator* sep_trtSurfECC       = new SoSeparator();  sep_trtSurfECC->ref();          
  SoSeparator* sep_trtLayBarrel     = new SoSeparator();  sep_trtLayBarrel->ref(); 
  SoSeparator* sep_trtLayECA        = new SoSeparator();  sep_trtLayECA->ref();  
  SoSeparator* sep_trtLayECC        = new SoSeparator();  sep_trtLayECC->ref(); 
  SoSeparator* sep_passiveLayBarrel = new SoSeparator();  sep_passiveLayBarrel->ref(); 
  SoSeparator* sep_passiveLayECA    = new SoSeparator();  sep_passiveLayECA->ref();  
  SoSeparator* sep_passiveLayECC    = new SoSeparator();  sep_passiveLayECC->ref(); 
   
  m_d->sephelper_beamPipe      = new VP1ExtraSepLayerHelper(sep_beamPipe);
  m_d->sephelper_pixSurfBarrel = new VP1ExtraSepLayerHelper(sep_pixSurfBarrel);
  m_d->sephelper_pixSurfECA  = new VP1ExtraSepLayerHelper(sep_pixSurfECA);
  m_d->sephelper_pixSurfECC  = new VP1ExtraSepLayerHelper(sep_pixSurfECC);               
  m_d->sephelper_pixLayBarrel  = new VP1ExtraSepLayerHelper(sep_pixLayBarrel);
  m_d->sephelper_pixLayECA   = new VP1ExtraSepLayerHelper(sep_pixLayECA);
  m_d->sephelper_pixLayECC   = new VP1ExtraSepLayerHelper(sep_pixLayECC);            
  m_d->sephelper_sctSurfBarrel = new VP1ExtraSepLayerHelper(sep_sctSurfBarrel);
  m_d->sephelper_sctSurfECA  = new VP1ExtraSepLayerHelper(sep_sctSurfECA);
  m_d->sephelper_sctSurfECC  = new VP1ExtraSepLayerHelper(sep_sctSurfECC);           
  m_d->sephelper_sctLayBarrel  = new VP1ExtraSepLayerHelper(sep_sctLayBarrel);
  m_d->sephelper_sctLayECA   = new VP1ExtraSepLayerHelper(sep_sctLayECA);
  m_d->sephelper_sctLayECC   = new VP1ExtraSepLayerHelper(sep_sctLayECC);              
  m_d->sephelper_trtSurfBarrel = new VP1ExtraSepLayerHelper(sep_trtSurfBarrel);
  m_d->sephelper_trtSurfECA  = new VP1ExtraSepLayerHelper(sep_trtSurfECA);
  m_d->sephelper_trtSurfECC  = new VP1ExtraSepLayerHelper(sep_trtSurfECC);           
  m_d->sephelper_trtLayBarrel  = new VP1ExtraSepLayerHelper(sep_trtLayBarrel);
  m_d->sephelper_trtLayECA   = new VP1ExtraSepLayerHelper(sep_trtLayECA);
  m_d->sephelper_trtLayECC   = new VP1ExtraSepLayerHelper(sep_trtLayECC);
  m_d->sephelper_passiveLayBarrel  = new VP1ExtraSepLayerHelper(sep_passiveLayBarrel);
  m_d->sephelper_passiveLayECA   = new VP1ExtraSepLayerHelper(sep_passiveLayECA );
  m_d->sephelper_passiveLayECC   = new VP1ExtraSepLayerHelper(sep_passiveLayECC );  
  
  m_d->volswitch = new SoSwitch();
  m_d->clipswitch = new SoSwitch();
  m_d->msBswitch = new SoSwitch();
  m_d->msIswitch = new SoSwitch();
  m_d->msOswitch = new SoSwitch();
  m_d->msBIswitch = new SoSwitch();
  m_d->msBMswitch = new SoSwitch();
  m_d->msBOswitch = new SoSwitch();
  m_d->msEIswitch = new SoSwitch();
  m_d->msEMswitch = new SoSwitch();
  m_d->msEOswitch = new SoSwitch();
  m_d->msCSswitch = new SoSwitch();
  m_d->msMMswitch = new SoSwitch();
  m_d->msSTGCswitch = new SoSwitch();
  m_d->msTGswitch = new SoSwitch();
  m_d->msBIlayswitch = new SoSwitch();
  m_d->msBMlayswitch = new SoSwitch();
  m_d->msBOlayswitch = new SoSwitch();
  m_d->msEIlayswitch = new SoSwitch();
  m_d->msEMlayswitch = new SoSwitch();
  m_d->msEOlayswitch = new SoSwitch();
  m_d->msCSlayswitch = new SoSwitch();
  m_d->msMMlayswitch = new SoSwitch();
  m_d->msSTGClayswitch = new SoSwitch();
  m_d->msTGlayswitch = new SoSwitch();
  m_d->msBTenvswitch = new SoSwitch();
  m_d->msETenvswitch = new SoSwitch();
  m_d->msShenvswitch = new SoSwitch();
  m_d->msFeenvswitch = new SoSwitch();
  m_d->msRaenvswitch = new SoSwitch();
  m_d->msOtherEnvswitch = new SoSwitch();
  m_d->msBTdlswitch = new SoSwitch();
  m_d->msETdlswitch = new SoSwitch();
  m_d->msShdlswitch = new SoSwitch();
  m_d->msFedlswitch = new SoSwitch();
  m_d->msRadlswitch = new SoSwitch();
  m_d->msOtherDLswitch = new SoSwitch();

  m_d->volswitch->whichChild = SO_SWITCH_NONE;
  m_d->clipswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBswitch->whichChild = SO_SWITCH_NONE;
  m_d->msIswitch->whichChild = SO_SWITCH_NONE;
  m_d->msOswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBIswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBMswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBOswitch->whichChild = SO_SWITCH_NONE;
  m_d->msEIswitch->whichChild = SO_SWITCH_NONE;
  m_d->msEMswitch->whichChild = SO_SWITCH_NONE;
  m_d->msEOswitch->whichChild = SO_SWITCH_NONE;
  m_d->msCSswitch->whichChild = SO_SWITCH_NONE;
  m_d->msMMswitch->whichChild = SO_SWITCH_NONE;
  m_d->msSTGCswitch->whichChild = SO_SWITCH_NONE;
  m_d->msTGswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBIlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBMlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBOlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msEIlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msEMlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msEOlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msCSlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msMMlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msSTGClayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msTGlayswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBTenvswitch->whichChild = SO_SWITCH_NONE;
  m_d->msETenvswitch->whichChild = SO_SWITCH_NONE;
  m_d->msShenvswitch->whichChild = SO_SWITCH_NONE;
  m_d->msFeenvswitch->whichChild = SO_SWITCH_NONE;
  m_d->msRaenvswitch->whichChild = SO_SWITCH_NONE;
  m_d->msOtherEnvswitch->whichChild = SO_SWITCH_NONE;
  m_d->msBTdlswitch->whichChild = SO_SWITCH_NONE;
  m_d->msETdlswitch->whichChild = SO_SWITCH_NONE;
  m_d->msShdlswitch->whichChild = SO_SWITCH_NONE;
  m_d->msFedlswitch->whichChild = SO_SWITCH_NONE;
  m_d->msRadlswitch->whichChild = SO_SWITCH_NONE;
  m_d->msOtherDLswitch->whichChild = SO_SWITCH_NONE;

  SoSeparator * sep_vol = new SoSeparator; sep_vol->ref();
  SoSeparator * sep_msB = new SoSeparator; sep_msB->ref();
  SoSeparator * sep_msI = new SoSeparator; sep_msI->ref();
  SoSeparator * sep_msO = new SoSeparator; sep_msO->ref();
  SoSeparator * sep_msBI = new SoSeparator; sep_msBI->ref();
  SoSeparator * sep_msBM = new SoSeparator; sep_msBM->ref();
  SoSeparator * sep_msBO = new SoSeparator; sep_msBO->ref();
  SoSeparator * sep_msEI = new SoSeparator; sep_msEI->ref();
  SoSeparator * sep_msEM = new SoSeparator; sep_msEM->ref();
  SoSeparator * sep_msEO = new SoSeparator; sep_msEO->ref();
  SoSeparator * sep_msCS = new SoSeparator; sep_msCS->ref();
  SoSeparator * sep_msMM = new SoSeparator; sep_msMM->ref();
  SoSeparator * sep_msSTGC = new SoSeparator; sep_msSTGC->ref();
  SoSeparator * sep_msTG = new SoSeparator; sep_msTG->ref();
  SoSeparator * sep_msBIlay = new SoSeparator; sep_msBIlay->ref();
  SoSeparator * sep_msBMlay = new SoSeparator; sep_msBMlay->ref();
  SoSeparator * sep_msBOlay = new SoSeparator; sep_msBOlay->ref();
  SoSeparator * sep_msEIlay = new SoSeparator; sep_msEIlay->ref();
  SoSeparator * sep_msEMlay = new SoSeparator; sep_msEMlay->ref();
  SoSeparator * sep_msEOlay = new SoSeparator; sep_msEOlay->ref();
  SoSeparator * sep_msCSlay = new SoSeparator; sep_msCSlay->ref();
  SoSeparator * sep_msMMlay = new SoSeparator; sep_msMMlay->ref();
  SoSeparator * sep_msSTGClay = new SoSeparator; sep_msSTGClay->ref();
  SoSeparator * sep_msTGlay = new SoSeparator; sep_msTGlay->ref();
  SoSeparator * sep_msBTenv = new SoSeparator; sep_msBTenv->ref();
  SoSeparator * sep_msETenv = new SoSeparator; sep_msETenv->ref();
  SoSeparator * sep_msShenv = new SoSeparator; sep_msShenv->ref();
  SoSeparator * sep_msFeenv = new SoSeparator; sep_msFeenv->ref();
  SoSeparator * sep_msRaenv = new SoSeparator; sep_msRaenv->ref();
  SoSeparator * sep_msOtherEnv = new SoSeparator; sep_msOtherEnv->ref();
  SoSeparator * sep_msBTdl = new SoSeparator; sep_msBTdl->ref();
  SoSeparator * sep_msETdl = new SoSeparator; sep_msETdl->ref();
  SoSeparator * sep_msShdl = new SoSeparator; sep_msShdl->ref();
  SoSeparator * sep_msFedl = new SoSeparator; sep_msFedl->ref();
  SoSeparator * sep_msRadl = new SoSeparator; sep_msRadl->ref();
  SoSeparator * sep_msOtherDL = new SoSeparator; sep_msOtherDL->ref();

  m_d->sephelper_vol = new VP1ExtraSepLayerHelper(sep_vol);
  m_d->sephelper_msB = new VP1ExtraSepLayerHelper(sep_msB);
  m_d->sephelper_msI = new VP1ExtraSepLayerHelper(sep_msI);
  m_d->sephelper_msO = new VP1ExtraSepLayerHelper(sep_msO);
  m_d->sephelper_msBI = new VP1ExtraSepLayerHelper(sep_msBI);
  m_d->sephelper_msBM = new VP1ExtraSepLayerHelper(sep_msBM);
  m_d->sephelper_msBO = new VP1ExtraSepLayerHelper(sep_msBO);
  m_d->sephelper_msEI = new VP1ExtraSepLayerHelper(sep_msEI);
  m_d->sephelper_msEM = new VP1ExtraSepLayerHelper(sep_msEM);
  m_d->sephelper_msEO = new VP1ExtraSepLayerHelper(sep_msEO);
  m_d->sephelper_msCS = new VP1ExtraSepLayerHelper(sep_msCS);
  m_d->sephelper_msMM = new VP1ExtraSepLayerHelper(sep_msMM);
  m_d->sephelper_msSTGC = new VP1ExtraSepLayerHelper(sep_msSTGC);
  m_d->sephelper_msTG = new VP1ExtraSepLayerHelper(sep_msTG);
  m_d->sephelper_msBIlay = new VP1ExtraSepLayerHelper(sep_msBIlay);
  m_d->sephelper_msBMlay = new VP1ExtraSepLayerHelper(sep_msBMlay);
  m_d->sephelper_msBOlay = new VP1ExtraSepLayerHelper(sep_msBOlay);
  m_d->sephelper_msEIlay = new VP1ExtraSepLayerHelper(sep_msEIlay);
  m_d->sephelper_msEMlay = new VP1ExtraSepLayerHelper(sep_msEMlay);
  m_d->sephelper_msEOlay = new VP1ExtraSepLayerHelper(sep_msEOlay);
  m_d->sephelper_msCSlay = new VP1ExtraSepLayerHelper(sep_msCSlay);
  m_d->sephelper_msMMlay = new VP1ExtraSepLayerHelper(sep_msMMlay);
  m_d->sephelper_msSTGClay = new VP1ExtraSepLayerHelper(sep_msSTGClay);
  m_d->sephelper_msTGlay = new VP1ExtraSepLayerHelper(sep_msTGlay);
  m_d->sephelper_msBTenv = new VP1ExtraSepLayerHelper(sep_msBTenv);
  m_d->sephelper_msETenv = new VP1ExtraSepLayerHelper(sep_msETenv);
  m_d->sephelper_msShenv = new VP1ExtraSepLayerHelper(sep_msShenv);
  m_d->sephelper_msFeenv = new VP1ExtraSepLayerHelper(sep_msFeenv);
  m_d->sephelper_msRaenv = new VP1ExtraSepLayerHelper(sep_msRaenv);
  m_d->sephelper_msOtherEnv = new VP1ExtraSepLayerHelper(sep_msOtherEnv);
  m_d->sephelper_msBTdl = new VP1ExtraSepLayerHelper(sep_msBTdl);
  m_d->sephelper_msETdl = new VP1ExtraSepLayerHelper(sep_msETdl);
  m_d->sephelper_msShdl = new VP1ExtraSepLayerHelper(sep_msShdl);
  m_d->sephelper_msFedl = new VP1ExtraSepLayerHelper(sep_msFedl);
  m_d->sephelper_msRadl = new VP1ExtraSepLayerHelper(sep_msRadl);
  m_d->sephelper_msOtherDL = new VP1ExtraSepLayerHelper(sep_msOtherDL);
  
  m_d->sepHelperContainer.reserve(100);
  m_d->sepHelperContainer.push_back(m_d->sephelper_vol);
  m_d->sepHelperContainer.push_back(m_d->sephelper_beamPipe);
  m_d->sepHelperContainer.push_back(m_d->sephelper_pixSurfBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_pixSurfECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_pixSurfECC);               
  m_d->sepHelperContainer.push_back(m_d->sephelper_pixLayBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_pixLayECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_pixLayECC);               
  m_d->sepHelperContainer.push_back(m_d->sephelper_sctSurfBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_sctSurfECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_sctSurfECC);               
  m_d->sepHelperContainer.push_back(m_d->sephelper_sctLayBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_sctLayECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_sctLayECC);               
  m_d->sepHelperContainer.push_back(m_d->sephelper_trtSurfBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_trtSurfECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_trtSurfECC);               
  m_d->sepHelperContainer.push_back(m_d->sephelper_trtLayBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_trtLayECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_trtLayECC);    
  m_d->sepHelperContainer.push_back(m_d->sephelper_passiveLayBarrel);
  m_d->sepHelperContainer.push_back(m_d->sephelper_passiveLayECA);
  m_d->sepHelperContainer.push_back(m_d->sephelper_passiveLayECC);    
  m_d->sepHelperContainer.push_back(m_d->sephelper_msB);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msI);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msO);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBI);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBM);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBO);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msEI);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msEM);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msEO);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msCS);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msMM);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msSTGC);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msTG);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBIlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBMlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBOlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msEIlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msEMlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msEOlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msCSlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msMMlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msSTGClay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msTGlay);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBTenv);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msETenv);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msShenv);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msFeenv);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msRaenv);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msOtherEnv);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msBTdl);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msETdl);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msShdl);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msFedl);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msRadl);
  m_d->sepHelperContainer.push_back(m_d->sephelper_msOtherDL);

  std::cout << "To here !" << std::endl;

  const Trk::TrackingVolume* highestVolume = trackingGeometry->highestTrackingVolume();

  if (!highestVolume) {
    message("Error: No highest tracking volume registered.");
    return;
  }

  // Set the plane before all categories without rotating the detector.
  auto* clipPlane = new SoClipPlane;
  clipPlane->plane.connectFrom(&m_d->clipPlaneEquation);
  m_d->clipswitch->addChild(clipPlane);
  m_d->root->addChild(m_d->clipswitch);

  for (int i=0; i<VP1TrackingGeometry::CaloCategoryCount; ++i) {
    auto* sceneSwitch = new SoSwitch;
    sceneSwitch->whichChild = SO_SWITCH_NONE;
    auto* separator = new SoSeparator;
    sceneSwitch->addChild(separator);
    m_d->root->addChild(sceneSwitch);
    m_d->caloSwitches[i] = sceneSwitch;
    auto* helper = new VP1ExtraSepLayerHelper(separator);
    m_d->caloHelpers[i] = helper;
    m_d->sepHelperContainer.push_back(helper);
  }

  m_d->trackvol2sonode = new TrackingVolumeToSoNode();
  m_d->surface2sonode = new SurfaceToSoNode();

  m_d->updateLoadingProgress("Building Inner Detector and calorimeter geometry...");
  processTrkVolume(highestVolume);

  m_d->updateLoadingProgress("Building muon tracking geometry...");
  processMsVolume(highestVolume,nullptr,nullptr);
  m_d->updateLoadingProgress("Attaching geometry to the 3D scene...");

  m_d->volswitch->addChild(sep_vol);

  m_d->beamPipeSwitch->addChild(sep_beamPipe);  
  m_d->pixSurfBarrelSwitch->addChild(sep_pixSurfBarrel);
  m_d->pixSurfECASwitch->addChild(sep_pixSurfECA);
  m_d->pixSurfECCSwitch->addChild(sep_pixSurfECC);
  m_d->pixLayBarrelSwitch->addChild(sep_pixLayBarrel);
  m_d->pixLayECASwitch->addChild(sep_pixLayECA);
  m_d->pixLayECCSwitch->addChild(sep_pixLayECC);
  m_d->sctSurfBarrelSwitch->addChild(sep_sctSurfBarrel);
  m_d->sctSurfECASwitch->addChild(sep_sctSurfECA);
  m_d->sctSurfECCSwitch->addChild(sep_sctSurfECC);
  m_d->sctLayBarrelSwitch->addChild(sep_sctLayBarrel);
  m_d->sctLayECASwitch->addChild(sep_sctLayECA);
  m_d->sctLayECCSwitch->addChild(sep_sctLayECC);
  m_d->trtSurfBarrelSwitch->addChild(sep_trtSurfBarrel);
  m_d->trtSurfECASwitch->addChild(sep_trtSurfECA);
  m_d->trtSurfECCSwitch->addChild(sep_trtSurfECC);
  m_d->trtLayBarrelSwitch->addChild(sep_trtLayBarrel);
  m_d->trtLayECASwitch->addChild(sep_trtLayECA);
  m_d->trtLayECCSwitch->addChild(sep_trtLayECC);
  m_d->passiveLayBarrelSwitch->addChild(sep_passiveLayBarrel);
  m_d->passiveLayECASwitch->addChild(sep_passiveLayECA);
  m_d->passiveLayECCSwitch->addChild(sep_passiveLayECC);
  
  m_d->msBswitch->addChild(sep_msB);
  m_d->msIswitch->addChild(sep_msI);
  m_d->msOswitch->addChild(sep_msO);
  m_d->msBIswitch->addChild(sep_msBI);
  m_d->msBMswitch->addChild(sep_msBM);
  m_d->msBOswitch->addChild(sep_msBO);
  m_d->msEIswitch->addChild(sep_msEI);
  m_d->msEMswitch->addChild(sep_msEM);
  m_d->msEOswitch->addChild(sep_msEO);
  m_d->msCSswitch->addChild(sep_msCS);
  m_d->msMMswitch->addChild(sep_msMM);
  m_d->msSTGCswitch->addChild(sep_msSTGC);
  m_d->msTGswitch->addChild(sep_msTG);
  m_d->msBIlayswitch->addChild(sep_msBIlay);
  m_d->msBMlayswitch->addChild(sep_msBMlay);
  m_d->msBOlayswitch->addChild(sep_msBOlay);
  m_d->msEIlayswitch->addChild(sep_msEIlay);
  m_d->msEMlayswitch->addChild(sep_msEMlay);
  m_d->msEOlayswitch->addChild(sep_msEOlay);
  m_d->msCSlayswitch->addChild(sep_msCSlay);
  m_d->msMMlayswitch->addChild(sep_msMMlay);
  m_d->msSTGClayswitch->addChild(sep_msSTGClay);
  m_d->msTGlayswitch->addChild(sep_msTGlay);
  m_d->msBTenvswitch->addChild(sep_msBTenv);
  m_d->msETenvswitch->addChild(sep_msETenv);
  m_d->msShenvswitch->addChild(sep_msShenv);
  m_d->msFeenvswitch->addChild(sep_msFeenv);
  m_d->msRaenvswitch->addChild(sep_msRaenv);
  m_d->msOtherEnvswitch->addChild(sep_msOtherEnv);
  m_d->msBTdlswitch->addChild(sep_msBTdl);
  m_d->msETdlswitch->addChild(sep_msETdl);
  m_d->msShdlswitch->addChild(sep_msShdl);
  m_d->msFedlswitch->addChild(sep_msFedl);
  m_d->msRadlswitch->addChild(sep_msRadl);
  m_d->msOtherDLswitch->addChild(sep_msOtherDL);

  m_d->root->addChild(m_d->volswitch);
  m_d->root->addChild(m_d->beamPipeSwitch);          
  m_d->root->addChild(m_d->pixSurfBarrelSwitch);     
  m_d->root->addChild(m_d->pixSurfECASwitch);        
  m_d->root->addChild(m_d->pixSurfECCSwitch);        
  m_d->root->addChild(m_d->pixLayBarrelSwitch);      
  m_d->root->addChild(m_d->pixLayECASwitch);         
  m_d->root->addChild(m_d->pixLayECCSwitch);         
  m_d->root->addChild(m_d->sctSurfBarrelSwitch);     
  m_d->root->addChild(m_d->sctSurfECASwitch);        
  m_d->root->addChild(m_d->sctSurfECCSwitch);        
  m_d->root->addChild(m_d->sctLayBarrelSwitch);      
  m_d->root->addChild(m_d->sctLayECASwitch);         
  m_d->root->addChild(m_d->sctLayECCSwitch);        
  m_d->root->addChild(m_d->trtSurfBarrelSwitch);     
  m_d->root->addChild(m_d->trtSurfECASwitch);        
  m_d->root->addChild(m_d->trtSurfECCSwitch);        
  m_d->root->addChild(m_d->trtLayBarrelSwitch);      
  m_d->root->addChild(m_d->trtLayECASwitch);         
  m_d->root->addChild(m_d->trtLayECCSwitch);         
  m_d->root->addChild(m_d->passiveLayBarrelSwitch);  
  m_d->root->addChild(m_d->passiveLayECASwitch);     
  m_d->root->addChild(m_d->passiveLayECCSwitch);     
  m_d->root->addChild(m_d->msBswitch);
  m_d->root->addChild(m_d->msIswitch);
  m_d->root->addChild(m_d->msOswitch);
  m_d->root->addChild(m_d->msBIswitch);
  m_d->root->addChild(m_d->msBMswitch);
  m_d->root->addChild(m_d->msBOswitch);
  m_d->root->addChild(m_d->msEIswitch);
  m_d->root->addChild(m_d->msEMswitch);
  m_d->root->addChild(m_d->msEOswitch);
  m_d->root->addChild(m_d->msCSswitch);
  m_d->root->addChild(m_d->msMMswitch);
  m_d->root->addChild(m_d->msSTGCswitch);
  m_d->root->addChild(m_d->msTGswitch);
  m_d->root->addChild(m_d->msBIlayswitch);
  m_d->root->addChild(m_d->msBMlayswitch);
  m_d->root->addChild(m_d->msBOlayswitch);
  m_d->root->addChild(m_d->msEIlayswitch);
  m_d->root->addChild(m_d->msEMlayswitch);
  m_d->root->addChild(m_d->msEOlayswitch);
  m_d->root->addChild(m_d->msCSlayswitch);
  m_d->root->addChild(m_d->msMMlayswitch);
  m_d->root->addChild(m_d->msSTGClayswitch);
  m_d->root->addChild(m_d->msTGlayswitch);
  m_d->root->addChild(m_d->msBTenvswitch);
  m_d->root->addChild(m_d->msETenvswitch);
  m_d->root->addChild(m_d->msShenvswitch);
  m_d->root->addChild(m_d->msFeenvswitch);
  m_d->root->addChild(m_d->msRaenvswitch);
  m_d->root->addChild(m_d->msOtherEnvswitch);
  m_d->root->addChild(m_d->msBTdlswitch);
  m_d->root->addChild(m_d->msETdlswitch);
  m_d->root->addChild(m_d->msShdlswitch);
  m_d->root->addChild(m_d->msFedlswitch);
  m_d->root->addChild(m_d->msRadlswitch);
  m_d->root->addChild(m_d->msOtherDLswitch);

  m_d->retrieveSuccess = true;
  for (QCheckBox* checkBox : m_d->geometryCheckBoxes)
    checkBox->setEnabled(true);
  m_d->updateLoadingProgress("Applying display selections...");
  changeTopLevelView(); // registers all display switches
  const QString notice = m_d->updateAvailability();
  if (!notice.isEmpty()) message("Tracking geometry availability: " + notice);
  for (int i=0; i<VP1TrackingGeometry::CaloCategoryCount; ++i)
    message(QString("Calorimeter: %1 — %2 explicit tracking volumes")
      .arg(m_d->caloControls[i]->text()).arg(m_d->caloCounts[i]));
  message(QString("Passive Inner Detector layers: barrel %1, endcap A %2, endcap C %3")
    .arg(m_d->passiveCounts[0]).arg(m_d->passiveCounts[1]).arg(m_d->passiveCounts[2]));
  changeTopLevelView(); // apply disabled/unchecked categories
  const auto& context = Gaudi::Hive::currentContext();
  QStringList report;
  report << "VP1 tracking geometry retrieval report"
         << "Retrieved (UTC): " + QDateTime::currentDateTimeUtc().toString(Qt::ISODate)
         << "Conditions key: " + geometryKey
         << QString("Event context: run %1, event %2").arg(context.eventID().run_number()).arg(context.eventID().event_number())
         << "Athena version: " + qEnvironmentVariable("AtlasVersion", "unknown")
         << "Highest tracking volume: " + QString::fromStdString(highestVolume->volumeName())
         << "" << m_d->volumeReport.summaryText() << ""
         << QString("Traversal work: %1 volume visits, %2 layer visits, %3 surface visits")
              .arg(m_d->loadingVolumes).arg(m_d->loadingLayers).arg(m_d->loadingSurfaces)
         << "Traversal work may include repeated visits. Layer/surface visits describe VP1 scene construction, not a complete inventory."
         << "" << "Calorimeter display groups (successfully converted volume entries):";
  for (int i=0; i<VP1TrackingGeometry::CaloCategoryCount; ++i)
    report << QString("%1: %2").arg(m_d->caloControls[i]->text()).arg(m_d->caloCounts[i]);
  report << "" << QString("Passive ID layers rendered: barrel %1, endcap A %2, endcap C %3")
    .arg(m_d->passiveCounts[0]).arg(m_d->passiveCounts[1]).arg(m_d->passiveCounts[2]);
  report << "" << (m_d->showNSW() ? "Small-wheel display: New Small Wheel (MM + sTGC)" : "Small-wheel display: CSC")
    << QString("Small-wheel technology configuration: CSC %1, MM %2, sTGC %3")
      .arg(m_d->cscConfigured ? "yes" : "no").arg(m_d->mmConfigured ? "yes" : "no")
      .arg(m_d->stgcConfigured ? "yes" : "no")
    << QString("NSW stations found: MM %1, sTGC %2")
      .arg(m_d->foundMM ? "yes" : "no").arg(m_d->foundSTGC ? "yes" : "no");
  report << "" << QString("Muon static frame converted volumes: barrel %1, endcap A %2, endcap C %3")
      .arg(m_d->frameCounts[0]).arg(m_d->frameCounts[1]).arg(m_d->frameCounts[2])
    << QString("Frame volumes using fallback colour (unset builder colour): %1").arg(m_d->frameFallbackColours)
    << QString("Muon shielding converted entries: envelopes %1, layers/dense volumes %2")
      .arg(m_d->shieldingEnvelopes).arg(m_d->shieldingLayersOrDenseVolumes)
    << "Converted-entry counts can include repeated traversal visits. Frame groups contain static navigation partitions; shielding groups contain detached material objects.";
  report << "" << "Availability at retrieval:" << (notice.isEmpty() ? "All display categories are available." : notice);
  for (const auto& entry : m_d->checkBoxSwitchMap) {
    auto* control = qobject_cast<QCheckBox*>(entry.first);
    if (control && !control->isEnabled())
      report << m_d->selectionName(control) + ": " + control->toolTip();
  }
  report << "" << "Volume conversion diagnostics:";
  report << (m_d->reportDiagnostics.isEmpty() ? QStringList{"None."} : m_d->reportDiagnostics);
  report << "" << "Scope: explicit tracking geometry, not exact detector solids, cells or material-bin sampling boundaries."
         << "This is a snapshot of retrieval, independent of subsequent visibility selections."
         << "" << m_d->volumeReport.inventoryText();
  m_d->retrievalReport = report.join("\n") + "\n";
  m_d->saveReportButton->setEnabled(true);
  m_d->updateLoadingProgress("Tracking geometry loaded. Retrieval report is ready to save.");
  message("Tracking geometry scene ready. Select layers, surfaces, or volumes to display.");
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::processTrkVolume(const Trk::TrackingVolume* tvol)
{
  if (!tvol)
    return;
  ++m_d->loadingVolumes;
  m_d->recordVolume(tvol);
  m_d->updateLoadingProgress();
  
  const std::string& name = tvol->volumeName();
  const QString volumeName = QString::fromStdString(name);
  const int calo = VP1TrackingGeometry::caloCategory(name, tvol->geometrySignature() == Trk::Calo);
  const bool isID = calo < 0 && VP1TrackingGeometry::isInnerDetectorVolume(name, tvol->geometrySignature());
  if (calo >= 0 || isID) {
    SoNode* node = m_d->inspectVolume(m_d->trackvol2sonode->translateTrackingVolume(*tvol), tvol);
    if (node) {
      auto* helper = calo >= 0 ? m_d->caloHelpers[calo] : m_d->sephelper_vol;
      helper->addNodeUnderMaterial(node, m_d->colorCodeConverter.getMaterialFromColorCode(tvol->colorCode()));
      if (calo >= 0) ++m_d->caloCounts[calo];
    } else {
      const QString diagnostic = "Skipping tracking volume with unsupported shape: " + volumeName;
      m_d->reportDiagnostics << diagnostic;
      message(diagnostic);
    }
  }
  // Calorimeter scope is explicit volumes for now. Never route calorimeter
  // or muon layers into the Inner Detector passive-layer controls.
  const Trk::BinnedArray<Trk::Layer>* confinedLayers = isID ? tvol->confinedLayers() : nullptr;

  // loop over confined layers
  if (confinedLayers){
    std::span<Trk::Layer const* const> layerVector = confinedLayers->arrayObjects();
    // loop over layers
    for (const auto *layerIter : layerVector) {
      // push_back the layer
      if (layerIter){
        
        // get the layerIndex
        const Trk::LayerIndex& layIndex = layerIter->layerIndex();
        
        // skip navigaion layers for the moment
        if (!layIndex.value()) continue;
        
        /* check the surface array */
        const Trk::SurfaceArray* layerSubSurfaces = layerIter->surfaceArray();

        /** current separator helpers */
        VP1ExtraSepLayerHelper* layerSepHelper = nullptr;
        VP1ExtraSepLayerHelper* surfaceSepHelper = nullptr;
        
        if ( volumeName.contains("BeamPipe") > 0 ) {
            layerSepHelper = m_d->sephelper_beamPipe;
        } else if (auto* passive = m_d->passiveHelper(*layerIter)) {
          layerSepHelper = passive;
          // Geometry and layer metadata identify passive barrel/endcap layers,
          // including Central/Positive/NegativeEnclosure volumes.
        } else if (volumeName.contains("Pixel") > 0 ) {
        // Pixel sector 
          if ( volumeName.contains("Barrel") > 0 ){
              // pixel barrel surfaces & layers
              layerSepHelper   = m_d->sephelper_pixLayBarrel;
              surfaceSepHelper = m_d->sephelper_pixSurfBarrel;
          } else if ( volumeName.contains("Endcap") > 0 ){
              // pixel endcap surfaces & layers
              if ( volumeName.contains("Pos") > 0){
                  layerSepHelper   = m_d->sephelper_pixLayECA;
                  surfaceSepHelper = m_d->sephelper_pixSurfECA;
              } else {
                  layerSepHelper   = m_d->sephelper_pixLayECC;
                  surfaceSepHelper = m_d->sephelper_pixSurfECC;
              }
           }    
        } else if ((volumeName.contains("SCT") > 0) or (volumeName.contains("Strip") > 0)) {
            // SCT sector
            if ( volumeName.contains("Barrel") > 0 ){
                // sct barrel surfaces & layers
                layerSepHelper   = m_d->sephelper_sctLayBarrel;
                surfaceSepHelper = m_d->sephelper_sctSurfBarrel;
            } else if ( volumeName.contains("Endcap") > 0 ){
                // sct endcap surfaces & layers
                if ( volumeName.contains("Pos") > 0){
                    layerSepHelper   = m_d->sephelper_sctLayECA;
                    surfaceSepHelper = m_d->sephelper_sctSurfECA;
                } else {
                    layerSepHelper   = m_d->sephelper_sctLayECC;
                    surfaceSepHelper = m_d->sephelper_sctSurfECC;
                }
            }   
        } else if (volumeName.contains("TRT") > 0) {
          // TRT sector
          if ( volumeName.contains("Barrel") > 0 ){
              // trt barrel surfaces & layers
              layerSepHelper   = m_d->sephelper_trtLayBarrel;
              surfaceSepHelper = m_d->sephelper_trtSurfBarrel;
          } else if ( volumeName.contains("Endcap") > 0 ){
              // trt endcap surfaces & layers
              if ( volumeName.contains("Pos") > 0 ){
                  layerSepHelper   = m_d->sephelper_trtLayECA;
                  surfaceSepHelper = m_d->sephelper_trtSurfECA;
              } else {
                  layerSepHelper   = m_d->sephelper_trtLayECC;
                  surfaceSepHelper = m_d->sephelper_trtSurfECC;
              }
          }
        } else {
          layerSepHelper = m_d->passiveHelper(*layerIter, true);
        }
        
        std::cout << " VolumeName " << tvol->volumeName() << " / separators : " << layerSepHelper << " / " << surfaceSepHelper << std::endl;
        
        // process the layer with the correct separator helper
        if (layerSepHelper) processTrkLayer(layerIter, layerSepHelper, tvol->colorCode());
        // Surface
        if (layerSubSurfaces && surfaceSepHelper){
          std::span<Trk::Surface const * const>  surfaceVector = layerSubSurfaces->arrayObjects();
          for (const auto *surfaceIter : surfaceVector) {
            // push_back the surface
            if (surfaceIter)
              processTrkSurface(surfaceIter, surfaceSepHelper, tvol->colorCode());
          } 
        }
      }
    }
  }
  
  const Trk::BinnedArray<Trk::TrackingVolume >* confinedVolumes = tvol->confinedVolumes();
  // get the confined volumes and loop over it -> call recursively
  if (confinedVolumes){
    std::span<Trk::TrackingVolume const * const> volumes = confinedVolumes->arrayObjects();
    for (const auto *volIter : volumes) {
      if (volIter) processTrkVolume(volIter);
    }
  }
}
  
//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::processMsVolume(const Trk::TrackingVolume* tvol, VP1ExtraSepLayerHelper* sepHelper, VP1ExtraSepLayerHelper* layHelper )
{
  if (!tvol)
    return;
  ++m_d->loadingVolumes;
  m_d->recordVolume(tvol, sepHelper || layHelper);
  m_d->updateLoadingProgress();

  std::string name = tvol->volumeName();

  // Static navigation partitions belong to the frame; detached stations and
  // inert material keep their own groups. Do not convert unrelated ID/calo leaves.
  const bool displayFrame = !sepHelper && !layHelper &&
    VP1TrackingGeometry::isMuonFrameVolume(name, tvol->geometrySignature());

  if (!tvol->confinedVolumes() && (displayFrame || sepHelper || layHelper)) {
    SoNode * volnode = m_d->inspectVolume(m_d->trackvol2sonode->translateTrackingVolume(*tvol), tvol);
    if (!volnode) {
      const QString diagnostic = "Skipping tracking volume with unsupported shape: " + QString::fromStdString(tvol->volumeName());
      m_d->reportDiagnostics << diagnostic;
      message(diagnostic);
      return;
    }

    if (displayFrame) {
      const auto region = VP1TrackingGeometry::muonFrameRegion(name, tvol->center().z());
      VP1ExtraSepLayerHelper* frame = m_d->sephelper_msB;
      unsigned int index = 0;
      if (region == VP1TrackingGeometry::MuonFrameRegion::EndcapA) {
        frame = m_d->sephelper_msI; index = 1;
      } else if (region == VP1TrackingGeometry::MuonFrameRegion::EndcapC) {
        frame = m_d->sephelper_msO; index = 2;
      }
      const unsigned int colour = VP1TrackingGeometry::muonFrameColour(tvol->colorCode());
      frame->addNodeUnderMaterial(volnode, m_d->colorCodeConverter.getMaterialFromColorCode(colour));
      ++m_d->frameCounts[index];
      if (!tvol->colorCode()) ++m_d->frameFallbackColours;
    }

    // envelopes
    if ( sepHelper ) {
      unsigned int colorCode = 17;
      if ( name.substr(0,3)=="MDT") colorCode = 2;
      if ( name.substr(0,3)=="RPC") colorCode = 4;
      if (VP1TrackingGeometry::smallWheelTechnology(name) != VP1TrackingGeometry::SmallWheelTechnology::None)
        colorCode = 5;
      if ( name.substr(0,1)=="T")   colorCode = 6;
      sepHelper->addNodeUnderMaterial(volnode,m_d->colorCodeConverter.getMaterialFromColorCode(colorCode) );
      if (sepHelper == m_d->sephelper_msShenv) ++m_d->shieldingEnvelopes;
      if (layHelper) processMsLayDense( tvol, sepHelper, layHelper, colorCode );
    } else if  ( layHelper ) {
      unsigned int colorCode = 13;
      layHelper->addNodeUnderMaterial(volnode,m_d->colorCodeConverter.getMaterialFromColorCode(colorCode) );
      if (layHelper == m_d->sephelper_msShdl) ++m_d->shieldingLayersOrDenseVolumes;
    }

  } else {
    const Trk::BinnedArray<Trk::TrackingVolume >* confinedVolumes = tvol->confinedVolumes();
    // get the confined volumes and loop over it -> call recursively
    if (confinedVolumes){
      std::span<Trk::TrackingVolume const * const> volumes = confinedVolumes->arrayObjects();
      for (const auto *volIter : volumes) {
	if ( volIter ) processMsVolume(volIter,sepHelper, layHelper);
      }
    }
  }

  Trk::ArraySpan<const Trk::DetachedTrackingVolume* const> detVols = tvol->confinedDetachedVolumes();
  if ( !(detVols.empty()) ) {
    for (const auto *dIter : detVols) {
      // A detached child must never inherit the enclosing volume's category.
      sepHelper = nullptr;
      layHelper = nullptr;
      if ( (tvol->inside(dIter->trackingVolume()->center(),0.) || dIter->trackingVolume()->center().perp()<0.001) ) {
	std::string name = dIter->name();
        if ( name.substr(0,2) == "BI" ) { sepHelper = m_d->sephelper_msBI; layHelper =  m_d->sephelper_msBIlay; }
        else if ( name.substr(0,2) == "BM" ) { sepHelper = m_d->sephelper_msBM; layHelper =  m_d->sephelper_msBMlay; }
        else if ( name.substr(0,2) == "BO" ) { sepHelper = m_d->sephelper_msBO; layHelper =  m_d->sephelper_msBOlay; }
        else if ( name.substr(0,2) == "EI" ) { sepHelper = m_d->sephelper_msEI; layHelper =  m_d->sephelper_msEIlay; }
        else if ( name.substr(0,2) == "EM" ) { sepHelper = m_d->sephelper_msEM; layHelper =  m_d->sephelper_msEMlay; }
        else if ( name.substr(0,2) == "EO" ) { sepHelper = m_d->sephelper_msEO; layHelper =  m_d->sephelper_msEOlay; }
        else if (VP1TrackingGeometry::smallWheelTechnology(name) == VP1TrackingGeometry::SmallWheelTechnology::MM) {
          m_d->foundMM = true;
          sepHelper = m_d->sephelper_msMM;
          layHelper = m_d->sephelper_msMMlay;
        }
        else if (VP1TrackingGeometry::smallWheelTechnology(name) == VP1TrackingGeometry::SmallWheelTechnology::STGC) {
          m_d->foundSTGC = true;
          sepHelper = m_d->sephelper_msSTGC;
          layHelper = m_d->sephelper_msSTGClay;
        }
        else if (VP1TrackingGeometry::smallWheelTechnology(name) == VP1TrackingGeometry::SmallWheelTechnology::CSC) {
          sepHelper = m_d->sephelper_msCS;
          layHelper = m_d->sephelper_msCSlay;
        }
        else {
          using VP1TrackingGeometry::MuonGroup;
          switch (VP1TrackingGeometry::muonGroup(name)) {
          case MuonGroup::Feet:
            sepHelper = m_d->sephelper_msFeenv;
            layHelper = m_d->sephelper_msFedl;
            break;
          case MuonGroup::Rails:
            sepHelper = m_d->sephelper_msRaenv;
            layHelper = m_d->sephelper_msRadl;
            break;
          case MuonGroup::Shielding:
            sepHelper = m_d->sephelper_msShenv;
            layHelper = m_d->sephelper_msShdl;
            break;
          case MuonGroup::BarrelToroid:
            sepHelper = m_d->sephelper_msBTenv;
            layHelper = m_d->sephelper_msBTdl;
            break;
          case MuonGroup::EndcapToroid:
            sepHelper = m_d->sephelper_msETenv;
            layHelper = m_d->sephelper_msETdl;
            break;
          case MuonGroup::TGC:
            sepHelper = m_d->sephelper_msTG;
            layHelper = m_d->sephelper_msTGlay;
            break;
          case MuonGroup::Other:
            sepHelper = m_d->sephelper_msOtherEnv;
            layHelper = m_d->sephelper_msOtherDL;
            break;
          }
        }
      } else {
	std::string name = dIter->name();
	//std::cout << "VP1 ignores volume:"<<name<< std::endl;
	if ( name.substr(0,3) == "BAR" &&
	     name.substr(0,18) == "BAR_ToroidBAR_Cold" )
	  { sepHelper = m_d->sephelper_msBTenv; layHelper =  m_d->sephelper_msBTdl; }
      }
      if (sepHelper) processMsVolume( dIter->trackingVolume(), sepHelper, layHelper);
    } // end loop over dIter
  }
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::processTrkLayer(const Trk::Layer* tlayer,
                                                VP1ExtraSepLayerHelper* sepLayerHelper,
                                                unsigned int colorCode)
{
  if (!tlayer) return;
  ++m_d->loadingLayers;
  m_d->updateLoadingProgress();
  SoNode* node = m_d->layerNode(tlayer, colorCode);
  if (node) {
      sepLayerHelper->addNodeUnderMaterial(node,m_d->colorCodeConverter.getMaterialFromColorCode( colorCode));
      if (sepLayerHelper == m_d->sephelper_passiveLayBarrel) ++m_d->passiveCounts[0];
      else if (sepLayerHelper == m_d->sephelper_passiveLayECA) ++m_d->passiveCounts[1];
      else if (sepLayerHelper == m_d->sephelper_passiveLayECC) ++m_d->passiveCounts[2];
  }
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::processTrkSurface(const Trk::Surface*tsurf,
                                                 VP1ExtraSepLayerHelper* sepLayerHelper,
                                                  unsigned int colorCode)
{
  if (!tsurf) return;
  ++m_d->loadingSurfaces;
  m_d->updateLoadingProgress();
  SoNode* node = VP1TrackingGeometry::trackingSurface(
    *tsurf, &m_d->outlineVisibility,
    m_d->colorCodeConverter.getMaterialFromColorCode(colorCode)->diffuseColor[0], &m_d->cylinderLighting, &m_d->outlineOverride);
  if (!node) node = m_d->surface2sonode->translateSurface(*tsurf);
  if (node) sepLayerHelper->addNodeUnderMaterial(m_d->inspectSurface(node, *tsurf),m_d->colorCodeConverter.getMaterialFromColorCode( colorCode));
}

//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::processMsLayDense(const Trk::TrackingVolume* tvol, VP1ExtraSepLayerHelper* sepHelper, VP1ExtraSepLayerHelper* layHelper, int color)
{
  if (!tvol) return;

  // ordered layers
  const Trk::BinnedArray< Trk::Layer >* confinedLayers = tvol->confinedLayers();
  if (confinedLayers){
    std::span<Trk::Layer const* const> layerVector = confinedLayers->arrayObjects();
    // loop over layers
    for (const auto *layer : layerVector) {
      // push_back the layer
      if (layer){
        ++m_d->loadingLayers;
        m_d->updateLoadingProgress();
	SoNode * node = m_d->layerNode(layer, layer->layerType() > 0 ? color : 1);
	if (node && layHelper ) {
          if (layHelper == m_d->sephelper_msShdl) ++m_d->shieldingLayersOrDenseVolumes;
          if (layer->layerType()>0)
	    layHelper->addNodeUnderMaterial(node,m_d->colorCodeConverter.getMaterialFromColorCode( color));
          else
	    layHelper->addNodeUnderMaterial(node,m_d->colorCodeConverter.getMaterialFromColorCode( 1));
	}
      }
    } // end of loop over layers
  }
  // unordered layers
  Trk::ArraySpan<const Trk::Layer* const> confALays = tvol->confinedArbitraryLayers();
  if ( !(confALays.empty()) ){
    // loop over layers
    for (const auto *layer : confALays) {
      // push_back the layer
      if (layer){
        ++m_d->loadingLayers;
        m_d->updateLoadingProgress();
	SoNode * node = m_d->layerNode(layer, layer->layerType() > 0 ? color : 1);
	if (node && layHelper ) {
          if (layHelper == m_d->sephelper_msShdl) ++m_d->shieldingLayersOrDenseVolumes;
          if (layer->layerType()>0)
	    layHelper->addNodeUnderMaterial(node,m_d->colorCodeConverter.getMaterialFromColorCode( color));
          else
            layHelper->addNodeUnderMaterial(
              node, m_d->colorCodeConverter.getMaterialFromColorCode(1));
        }
      }
    }
  }
  // dense volumes
  const auto confVols = tvol->confinedDenseVolumes();
  if (!confVols.empty()){
    for (const auto *vol : confVols) {
      if (vol && sepHelper ) processMsVolume( vol, nullptr, layHelper );
    }
  }
}

//_____________________________________________________________________________________
QWidget * VP1TrackingGeometrySystem::buildController()
{
  VP1JobConfigInfo::ensureInit(this);
  if (!(VP1JobConfigInfo::hasMuonGeometry()
	||VP1JobConfigInfo::hasLArGeometry()
	||VP1JobConfigInfo::hasTileGeometry()
	||VP1JobConfigInfo::hasPixelGeometry()
	||VP1JobConfigInfo::hasSCTGeometry()
	||VP1JobConfigInfo::hasITkGeometry()
	||VP1JobConfigInfo::hasTRTGeometry()))
  {
    return new QLabel("Geometry not configured.");
  }

  QWidget * controller = new QWidget(nullptr);
  Ui::TrackingGeometryControllerForm ui;
  ui.setupUi(controller);

  auto* inspection = new QGroupBox("Inspect tracking geometry", ui.DisplayOptions);
  auto* inspectionLayout = new QVBoxLayout(inspection);
  m_d->printOnPick = new QCheckBox("Print information on click", inspection);
  m_d->printOnPick->setChecked(true);
  m_d->printOnPick->setToolTip("Print selected-object details in the VP1 message board. Use the viewer's arrow button to pick objects.");
  m_d->showDetailsWindow = new QCheckBox("Show selected-object information window", inspection);
  m_d->zoomOnPick = new QCheckBox("Zoom to selection", inspection);
  inspectionLayout->addWidget(m_d->printOnPick);
  inspectionLayout->addWidget(m_d->showDetailsWindow);
  inspectionLayout->addWidget(m_d->zoomOnPick);
  // A modeless window preserves subsystem space and can remain open while
  // the user picks successive objects in the viewer.
  m_d->detailsWindow = new QDialog(controller);
  m_d->detailsWindow->setWindowTitle("TrkGeo — selected-object information");
  m_d->detailsWindow->resize(650, 450);
  auto* detailsLayout = new QVBoxLayout(m_d->detailsWindow);
  m_d->selectedDetails = new QPlainTextEdit(m_d->detailsWindow);
  m_d->selectedDetails->setReadOnly(true);
  m_d->selectedDetails->setPlaceholderText("Select an object using the 3D viewer's arrow button to inspect its bounds and renderer.");
  detailsLayout->addWidget(m_d->selectedDetails);
  connect(m_d->showDetailsWindow, &QCheckBox::toggled,
          m_d->detailsWindow, &QDialog::setVisible);
  connect(m_d->detailsWindow, &QDialog::finished, this, [this](int) {
    m_d->showDetailsWindow->setChecked(false);
  });
  m_d->hideSelected = new QPushButton("Hide last selected object", inspection);
  m_d->hideSelected->setEnabled(false);
  m_d->restoreHidden = new QPushButton("Restore hidden objects", inspection);
  m_d->restoreHidden->setEnabled(false);
  inspectionLayout->addWidget(m_d->hideSelected);
  inspectionLayout->addWidget(m_d->restoreHidden);
  static_cast<QVBoxLayout*>(ui.DisplayOptions->layout())->insertWidget(0, inspection);
  connect(m_d->hideSelected, &QPushButton::clicked, this, [this]() {
    if (!m_d->selectedObject) return;
    deselectAll();
    m_d->selectedObject->whichChild = SO_SWITCH_NONE;
    m_d->selectedObject = nullptr;
    m_d->hideSelected->setEnabled(false);
    m_d->restoreHidden->setEnabled(true);
    m_d->selectedDetails->appendPlainText("Hidden. Use Restore hidden objects to show it again.");
    message("Selected tracking-geometry object hidden.");
  });
  connect(m_d->restoreHidden, &QPushButton::clicked, this, [this]() {
    m_d->selection.restore();
    m_d->restoreHidden->setEnabled(false);
    message("Hidden tracking-geometry objects restored; category visibility is unchanged.");
  });

  m_d->availabilityLabel = ui.label_GeometryAvailability;
  m_d->idPage = ui.InnerDetector;
  m_d->muonPage = ui.MuonSpectrometer;
  m_d->caloControls = {ui.checkBox_Calo0, ui.checkBox_Calo1, ui.checkBox_Calo2,
    ui.checkBox_Calo3, ui.checkBox_Calo4, ui.checkBox_Calo5, ui.checkBox_Calo6, ui.checkBox_Calo7};
  for (QCheckBox* control : m_d->caloControls)
    connect(control, SIGNAL(toggled(bool)), this, SLOT(changeTopLevelView()));
  const QString notice = m_d->configurationNotice();
  if (!notice.isEmpty()) {
    m_d->availabilityLabel->setText(notice + "\nLoad tracking geometry with Retrieve to enable available categories.");
    m_d->availabilityLabel->setStyleSheet(
      "QLabel { background-color: #fff0c2; color: #332600; padding: 6px; border: 1px solid #bd8c00; }");
  }

  connect(ui.checkBox_TrackingVolumes,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));

  connect(ui.checkBox_BeamPipeLayer,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_LayersECA,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_LayersBarrel,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_LayersECC,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_PixelLayersECA,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_PixelLayersBarrel,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_PixelLayersECC,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_SctLayersECA,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_SctLayersBarrel,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_SctLayersECC,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_TrtLayersECA,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_TrtLayersBarrel,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_TrtLayersECC,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));

  connect(ui.checkBox_PixelSurfacesECA,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_PixelSurfacesBarrel,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_PixelSurfacesECC,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_SctSurfacesECA,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_SctSurfacesBarrel,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_SctSurfacesECC,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));

  connect(ui.checkBox_ClipPlane,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  auto bindPlane = [this, toggle = ui.checkBox_ClipPlane](QRadioButton* button, const SbVec3f& normal) {
    button->setEnabled(toggle->isChecked());
    connect(toggle, &QCheckBox::toggled, button, &QWidget::setEnabled);
    auto selectPlane = [this, normal](bool selected) {
      if (selected)
        m_d->clipPlaneEquation.setValue(SbPlane(normal, 0.f));
    };
    connect(button, &QRadioButton::toggled, this, selectPlane);
    selectPlane(button->isChecked());
  };
  bindPlane(ui.clipYZ, SbVec3f(1.f, 0.f, 0.f));
  bindPlane(ui.clipXZ, SbVec3f(0.f, 1.f, 0.f));
  bindPlane(ui.clipXY, SbVec3f(0.f, 0.f, 1.f));
  connect(ui.checkBox_MuonStaticFrameB,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_MuonStaticFrameI,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBox_MuonStaticFrameO,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.pushButton_Retrieve,SIGNAL(clicked()),this,SLOT(retrieveTrackingGeometry()));
  connect(ui.checkBoxBIVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBMVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBOVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxEIVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxEMVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxEOVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxCSCVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxMMVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxSTGCVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxTGCVol,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBILay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBMLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBOLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxEILay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxEMLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxEOLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxCSCLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxMMLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxSTGCLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxTGCLay,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBTEnv,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxETEnv,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxShEnv,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxFeetEnv,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxRailEnv,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxOtherEnv,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxBTDL,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxETDL,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxShDL,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxFeetDL,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxRailDL,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect(ui.checkBoxOtherDL,SIGNAL(toggled(bool)),this,SLOT(changeTopLevelView()));
  connect( ui.lineEdit_TrackingGeometryName, SIGNAL( returnPressed()),
           ui.pushButton_Retrieve, SIGNAL( clicked()));

  m_d->lineEdit_TrackingGeometryName = ui.lineEdit_TrackingGeometryName;

  m_d->lineEdit_TrackingGeometryName->setText( m_d->initialTrackingGeometryName);

  m_d->pushButton_Retrieve = ui.pushButton_Retrieve;
  m_d->saveReportButton = ui.pushButton_SaveReport;
  connect(ui.pushButton_SaveReport, &QPushButton::clicked, this,
          &VP1TrackingGeometrySystem::saveRetrievalReport);
  m_d->checkBox_TrackingVolumes = ui.checkBox_TrackingVolumes;

  m_d->checkBox_beamPipe         = ui.checkBox_BeamPipeLayer;
  m_d->checkBox_pixLayECA        = ui.checkBox_PixelLayersECA;
  m_d->checkBox_pixLayBarrel     = ui.checkBox_PixelLayersBarrel;
  m_d->checkBox_pixLayECC        = ui.checkBox_PixelLayersECC;
  m_d->checkBox_sctLayECA        = ui.checkBox_SctLayersECA;
  m_d->checkBox_sctLayBarrel     = ui.checkBox_SctLayersBarrel;
  m_d->checkBox_sctLayECC        = ui.checkBox_SctLayersECC;
  m_d->checkBox_trtLayECA        = ui.checkBox_TrtLayersECA;
  m_d->checkBox_trtLayBarrel     = ui.checkBox_TrtLayersBarrel;
  m_d->checkBox_trtLayECC        = ui.checkBox_TrtLayersECC;
  m_d->checkBox_passiveLayECA    = ui.checkBox_LayersECA;
  m_d->checkBox_passiveLayBarrel = ui.checkBox_LayersBarrel;
  m_d->checkBox_passiveLayECC    = ui.checkBox_LayersECC;

  m_d->checkBox_pixSurfECA = ui.checkBox_PixelSurfacesECA;
  m_d->surfacesNames.emplace_back("PixelECA");
  m_d->checkBox_pixSurfBarrel = ui.checkBox_PixelSurfacesBarrel;
  m_d->surfacesNames.emplace_back("PixelBarrel");
  m_d->checkBox_pixSurfECC = ui.checkBox_PixelSurfacesECC;
  m_d->surfacesNames.emplace_back("PixelECC");
  m_d->checkBox_sctSurfECA = ui.checkBox_SctSurfacesECA;
  m_d->surfacesNames.emplace_back("SCT_ECA");
  m_d->checkBox_sctSurfBarrel = ui.checkBox_SctSurfacesBarrel;
  m_d->surfacesNames.emplace_back("SCT_Barrel");
  m_d->checkBox_sctSurfECC = ui.checkBox_SctSurfacesECC;
  m_d->surfacesNames.emplace_back("SCT_ECC");

  m_d->checkBox_customOutline = ui.checkBox_CustomOutlineColour;
  m_d->customOutlineButton = ui.matButton_OutlineColour;
  SoMaterial* initialOutline = VP1MaterialButton::createMaterial(0.9, 0.9, 0.9);
  initialOutline->ref();
  m_d->customOutlineButton->copyValuesFromMaterial(initialOutline);
  initialOutline->unref();
  m_d->customOutlineButton->setMaterialText("Tracking surface outlines");
  m_d->customOutlineButton->setEnabled(false);
  connect(ui.checkBox_CustomOutlineColour, SIGNAL(toggled(bool)), this, SLOT(changeTopLevelView()));
  connect(ui.matButton_OutlineColour, SIGNAL(lastAppliedChanged()), this, SLOT(changeTopLevelView()));
  m_d->checkBox_cylinderLighting = ui.checkBox_CylinderLighting;
  connect(ui.checkBox_CylinderLighting, SIGNAL(toggled(bool)), this, SLOT(changeTopLevelView()));
  m_d->checkBox_thickness = ui.checkBox_LayerThickness;
  connect(ui.checkBox_LayerThickness, SIGNAL(toggled(bool)), this, SLOT(changeTopLevelView()));
  m_d->checkBox_outlines = ui.checkBox_Outlines;
  connect(ui.checkBox_Outlines, SIGNAL(toggled(bool)), this, SLOT(changeTopLevelView()));
  m_d->checkBox_ClipPlane = ui.checkBox_ClipPlane;
  m_d->checkBox_MuonStaticFrameB = ui.checkBox_MuonStaticFrameB;
  m_d->checkBox_MuonStaticFrameI = ui.checkBox_MuonStaticFrameI;
  m_d->checkBox_MuonStaticFrameO = ui.checkBox_MuonStaticFrameO;
  m_d->checkBox_msBIvol = ui.checkBoxBIVol;
  m_d->checkBox_msBMvol = ui.checkBoxBMVol;
  m_d->checkBox_msBOvol = ui.checkBoxBOVol;
  m_d->checkBox_msEIvol = ui.checkBoxEIVol;
  m_d->checkBox_msEMvol = ui.checkBoxEMVol;
  m_d->checkBox_msEOvol = ui.checkBoxEOVol;
  m_d->checkBox_msCSvol = ui.checkBoxCSCVol;
  m_d->checkBox_msMMvol = ui.checkBoxMMVol;
  m_d->checkBox_msSTGCvol = ui.checkBoxSTGCVol;
  m_d->checkBox_msTGvol = ui.checkBoxTGCVol;
  m_d->checkBox_msBIlay = ui.checkBoxBILay;
  m_d->checkBox_msBMlay = ui.checkBoxBMLay;
  m_d->checkBox_msBOlay = ui.checkBoxBOLay;
  m_d->checkBox_msEIlay = ui.checkBoxEILay;
  m_d->checkBox_msEMlay = ui.checkBoxEMLay;
  m_d->checkBox_msEOlay = ui.checkBoxEOLay;
  m_d->checkBox_msCSlay = ui.checkBoxCSCLay;
  m_d->checkBox_msMMlay = ui.checkBoxMMLay;
  m_d->checkBox_msSTGClay = ui.checkBoxSTGCLay;
  m_d->checkBox_msTGlay = ui.checkBoxTGCLay;
  m_d->checkBox_msBTenv = ui.checkBoxBTEnv;
  m_d->checkBox_msBTdl  = ui.checkBoxBTDL;
  m_d->checkBox_msETenv = ui.checkBoxETEnv;
  m_d->checkBox_msETdl  = ui.checkBoxETDL;
  m_d->checkBox_msShenv = ui.checkBoxShEnv;
  m_d->checkBox_msShdl  = ui.checkBoxShDL;
  m_d->checkBox_msFeenv = ui.checkBoxFeetEnv;
  m_d->checkBox_msFedl  = ui.checkBoxFeetDL;
  m_d->checkBox_msRaenv = ui.checkBoxRailEnv;
  m_d->checkBox_msOtherEnv = ui.checkBoxOtherEnv;
  m_d->checkBox_msRadl  = ui.checkBoxRailDL;
  m_d->checkBox_msOtherDL  = ui.checkBoxOtherDL;

  m_d->cscLabel = ui.active_3;
  m_d->mmLabel = ui.label_MMStations;
  m_d->stgcLabel = ui.label_STGCStations;
  m_d->mmConfigured = m_d->stgcConfigured = VP1JobConfigInfo::hasMuonNSWGeometry();
  if (VP1JobConfigInfo::hasMuonGeometry()) {
    // Use the job's actual technology flags rather than treating all muon
    // categories as configured. CSC is absent in Run 3 and later layouts.
    ServiceHandle<Muon::IMuonIdHelperSvc> idHelper(
      "Muon::MuonIdHelperSvc/MuonIdHelperSvc", "VP1TrackingGeometrySystem");
    if (idHelper.retrieve().isSuccess()) {
      m_d->cscConfigured = idHelper->hasCSC();
      m_d->mmConfigured = idHelper->hasMM();
      m_d->stgcConfigured = idHelper->hasSTGC();
    } else {
      message("Muon technology configuration is unavailable; retrieved tracking geometry will determine available small-wheel categories.");
    }
  }
  m_d->updateSmallWheelControls();


  
  std::cout << " Filling map entry [ " <<  m_d->checkBox_pixSurfBarrel  << " ] - with " << m_d->pixSurfBarrelSwitch << std::endl;
  
  // loop and set initial state
  std::map<QObject*,std::pair<SoSwitch*,bool> >::iterator chbMapIter    =  m_d->checkBoxSwitchMap.begin();
  std::map<QObject*,std::pair<SoSwitch*,bool> >::iterator chbMapIterEnd =  m_d->checkBoxSwitchMap.end();  
  
  for ( ; chbMapIter != chbMapIterEnd; ++chbMapIter ){
      QCheckBox* checkBox = dynamic_cast<QCheckBox*>((chbMapIter)->first);
      if (checkBox) checkBox->setChecked( ((chbMapIter)->second).second );
      
  }
  // Keep geometry selections and display options unavailable until the
  // complete tracking geometry scene has been loaded successfully.
  for (QCheckBox* checkBox : controller->findChildren<QCheckBox*>()) {
    m_d->geometryCheckBoxes.push_back(checkBox);
    checkBox->setEnabled(m_d->retrieveSuccess);
  }
  return controller;
}


//_____________________________________________________________________________________
void VP1TrackingGeometrySystem::changeTopLevelView()
{
  if (const auto* control = qobject_cast<const QCheckBox*>(sender())) {
    QString selection = control->text().remove('&').trimmed();
    if (selection.isEmpty()) selection = control->accessibleName();
    if (selection.isEmpty()) selection = control->objectName();
    if (m_d->retrieveSuccess) {
      message(QString("Updating tracking geometry: %1 '%2'...")
                .arg(control->isChecked() ? "showing" : "hiding", selection));
    } else {
      message(QString("Selection saved: '%1' %2. Click Retrieve to load tracking geometry.")
                .arg(selection, control->isChecked() ? "enabled" : "disabled"));
    }
    // Paint the acknowledgement before potentially expensive scene updates,
    // without dispatching input or timers into a partially updated scene.
    QApplication::sendPostedEvents(nullptr, QEvent::UpdateRequest);
  }
  if (m_d->customOutlineButton && m_d->checkBox_customOutline) {
    const bool custom = m_d->checkBox_customOutline->isChecked();
    m_d->customOutlineButton->setEnabled(custom);
    const QColor colour = m_d->customOutlineButton->lastAppliedDiffuseColour();
    const SbColor selected(colour.redF(), colour.greenF(), colour.blueF());
    if (m_d->outlineOverride.colour[0] != selected)
      m_d->outlineOverride.colour.setValue(selected);
    if (m_d->outlineOverride.mode.getValue() != (custom ? 1 : 0))
      m_d->outlineOverride.mode = custom ? 1 : 0;
  }
  if (! m_d->retrieveSuccess)
    return;
   
   
  if (! m_d->senderMapFilled ){
      // register the map for states and signal handling
       for (int i=0; i<VP1TrackingGeometry::CaloCategoryCount; ++i)
         m_d->checkBoxSwitchMap[m_d->caloControls[i]] = std::make_pair(m_d->caloSwitches[i], false);
       m_d->checkBoxSwitchMap[m_d->checkBox_TrackingVolumes]      = std::make_pair(m_d->volswitch,false);             
       m_d->checkBoxSwitchMap[m_d->checkBox_pixSurfBarrel]        = std::make_pair(m_d->pixSurfBarrelSwitch,false);   
       m_d->checkBoxSwitchMap[m_d->checkBox_pixSurfECA]           = std::make_pair(m_d->pixSurfECASwitch,false);      
       m_d->checkBoxSwitchMap[m_d->checkBox_pixSurfECC]           = std::make_pair(m_d->pixSurfECCSwitch,false);      
       m_d->checkBoxSwitchMap[m_d->checkBox_sctSurfBarrel]        = std::make_pair(m_d->sctSurfBarrelSwitch,false);   
       m_d->checkBoxSwitchMap[m_d->checkBox_sctSurfECA]           = std::make_pair(m_d->sctSurfECASwitch,false);      
       m_d->checkBoxSwitchMap[m_d->checkBox_sctSurfECC]           = std::make_pair(m_d->sctSurfECCSwitch,false);      
       m_d->checkBoxSwitchMap[m_d->checkBox_beamPipe]             = std::make_pair(m_d->beamPipeSwitch,false);        
       m_d->checkBoxSwitchMap[m_d->checkBox_pixLayBarrel]         = std::make_pair(m_d->pixLayBarrelSwitch,false);    
       m_d->checkBoxSwitchMap[m_d->checkBox_pixLayECA]            = std::make_pair(m_d->pixLayECASwitch,false);       
       m_d->checkBoxSwitchMap[m_d->checkBox_pixLayECC]            = std::make_pair(m_d->pixLayECCSwitch,false);       
       m_d->checkBoxSwitchMap[m_d->checkBox_sctLayBarrel]         = std::make_pair(m_d->sctLayBarrelSwitch,false);    
       m_d->checkBoxSwitchMap[m_d->checkBox_sctLayECA]            = std::make_pair(m_d->sctLayECASwitch,false);       
       m_d->checkBoxSwitchMap[m_d->checkBox_sctLayECC]            = std::make_pair(m_d->sctLayECCSwitch,false);       
       m_d->checkBoxSwitchMap[m_d->checkBox_trtLayBarrel]         = std::make_pair(m_d->trtLayBarrelSwitch,false);    
       m_d->checkBoxSwitchMap[m_d->checkBox_trtLayECA]            = std::make_pair(m_d->trtLayECASwitch,false);       
       m_d->checkBoxSwitchMap[m_d->checkBox_trtLayECC]            = std::make_pair(m_d->trtLayECCSwitch,false);       
       m_d->checkBoxSwitchMap[m_d->checkBox_passiveLayBarrel]     = std::make_pair(m_d->passiveLayBarrelSwitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_passiveLayECA]        = std::make_pair(m_d->passiveLayECASwitch,false);   
       m_d->checkBoxSwitchMap[m_d->checkBox_passiveLayECC]        = std::make_pair(m_d->passiveLayECCSwitch,false);   
       m_d->checkBoxSwitchMap[m_d->checkBox_ClipPlane]            = std::make_pair(m_d->clipswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_MuonStaticFrameB]     = std::make_pair(m_d->msBswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_MuonStaticFrameI]     = std::make_pair(m_d->msIswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_MuonStaticFrameO]     = std::make_pair(m_d->msOswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBIvol]              = std::make_pair(m_d->msBIswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBIlay]              = std::make_pair(m_d->msBIlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBMvol]              = std::make_pair(m_d->msBMswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBMlay]              = std::make_pair(m_d->msBMlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBOvol]              = std::make_pair(m_d->msBOswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBOlay]              = std::make_pair(m_d->msBOlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msEIvol]              = std::make_pair(m_d->msEIswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msEIlay]              = std::make_pair(m_d->msEIlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msEMvol]              = std::make_pair(m_d->msEMswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msEMlay]              = std::make_pair(m_d->msEMlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msEOvol]              = std::make_pair(m_d->msEOswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msEOlay]              = std::make_pair(m_d->msEOlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msCSvol]              = std::make_pair(m_d->msCSswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msMMvol]              = std::make_pair(m_d->msMMswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msSTGCvol]              = std::make_pair(m_d->msSTGCswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msCSlay]              = std::make_pair(m_d->msCSlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msMMlay]              = std::make_pair(m_d->msMMlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msSTGClay]              = std::make_pair(m_d->msSTGClayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msTGvol]              = std::make_pair(m_d->msTGswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msTGlay]              = std::make_pair(m_d->msTGlayswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBTenv]              = std::make_pair(m_d->msBTenvswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msETenv]              = std::make_pair(m_d->msETenvswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msShenv]              = std::make_pair(m_d->msShenvswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msFeenv]              = std::make_pair(m_d->msFeenvswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msRaenv]              = std::make_pair(m_d->msRaenvswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msOtherEnv]              = std::make_pair(m_d->msOtherEnvswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msBTdl]               = std::make_pair(m_d->msBTdlswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msETdl]               = std::make_pair(m_d->msETdlswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msShdl]               = std::make_pair(m_d->msShdlswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msFedl]               = std::make_pair(m_d->msFedlswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msRadl]               = std::make_pair(m_d->msRadlswitch,false);
       m_d->checkBoxSwitchMap[m_d->checkBox_msOtherDL]               = std::make_pair(m_d->msOtherDLswitch,false);
       m_d->senderMapFilled = true;
  }      
  // Synchronize all controls, including selections made before Retrieve.
  // Do not dirty unchanged switches: this would invalidate scene caches.
  const bool notify = m_d->root->enableNotify(false);
  const int outlines = m_d->checkBox_outlines->isChecked() ? SO_SWITCH_ALL : SO_SWITCH_NONE;
  bool changed = m_d->outlineVisibility.getValue() != outlines;
  if (changed) m_d->outlineVisibility = outlines;
  const int lighting = m_d->checkBox_cylinderLighting->isChecked()
                     ? SoLightModel::PHONG : SoLightModel::BASE_COLOR;
  if (m_d->cylinderLighting.getValue() != lighting) {
    m_d->cylinderLighting = lighting;
    changed = true;
  }
  const int thickness = m_d->checkBox_thickness->isChecked() ? SO_SWITCH_ALL : SO_SWITCH_NONE;
  if (m_d->thicknessVisibility.getValue() != thickness) {
    m_d->thicknessVisibility = thickness;
    m_d->referenceVisibility = thickness == SO_SWITCH_NONE ? SO_SWITCH_ALL : SO_SWITCH_NONE;
    changed = true;
  }
  for (const auto& entry : m_d->checkBoxSwitchMap) {
    const auto* checkBox = qobject_cast<const QCheckBox*>(entry.first);
    SoSwitch* sceneSwitch = entry.second.first;
    if (!checkBox || !sceneSwitch) continue;
    const int child = checkBox->isChecked() ? SO_SWITCH_ALL : SO_SWITCH_NONE;
    if (sceneSwitch->whichChild.getValue() != child) {
      sceneSwitch->whichChild = child;
      changed = true;
    }
  }
  m_d->root->enableNotify(notify);
  if (notify && changed) m_d->root->touch();

  // The channel's initial viewAll happens before interactive retrieval.
  // Frame the first visible geometry once, preserving subsequent user views.
  if (!m_d->initialGeometryViewSet) {
    SoGetBoundingBoxAction bounds{SbViewportRegion()};
    bounds.apply(m_d->root);
    if (!bounds.getBoundingBox().isEmpty()) {
      const auto cameras = getCameraList();
      for (SoCamera* camera : cameras) {
        VP1CameraHelper::animatedZoomToSubTree(camera, m_d->root, m_d->root, 0.0);
      }
      m_d->initialGeometryViewSet = !cameras.empty();
    }
  }
}

void VP1TrackingGeometrySystem::saveRetrievalReport()
{
  if (m_d->retrievalReport.isEmpty()) return;
  const QString suggested = "vp1-tracking-geometry-" +
    QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss") + ".txt";
  const QString path = QFileDialog::getSaveFileName(m_d->saveReportButton->window(),
    "Save tracking geometry report", suggested, "Text reports (*.txt);;All files (*)");
  if (path.isEmpty()) return;
  QSaveFile file(path);
  QString error;
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) error = file.errorString();
  else {
    const QByteArray data = m_d->retrievalReport.toUtf8();
    if (file.write(data) != data.size() || !file.commit()) error = file.errorString();
  }
  if (!error.isEmpty()) {
    QMessageBox::warning(m_d->saveReportButton->window(), "Could not save tracking geometry report", error);
    message("Could not save tracking geometry report: " + error);
  } else message("Tracking geometry report saved to " + path);
}

QByteArray
VP1TrackingGeometrySystem::saveState()
{
  //TK: BAD!!!!
  messageDebug("WARNING: VP1TrackingGeometrySystem persistification disabled for now due to crashes!");
  return {};
  /** sroe: unreachable code, coverity 17207
  ensureBuildController();
  // Setup stream writing to a byteArray:
  QByteArray byteArray;
  QBuffer buffer(&byteArray);
  buffer.open(QIODevice::WriteOnly);
  QDataStream out(&buffer);

  // Write Data:

  // Version & base state:
  out << (qint32)0; //version
  out << IVP13DSystemSimple::saveState();//Always include state info from the base class.

  out << m_d->lineEdit_TrackingGeometryName->text();

  std::map<QObject*,std::pair<SoSwitch*,bool> >::iterator chbMapIter    =  m_d->checkBoxSwitchMap.begin();
  std::map<QObject*,std::pair<SoSwitch*,bool> >::iterator chbMapIterEnd =  m_d->checkBoxSwitchMap.end();
  for ( ; chbMapIter != chbMapIterEnd; ++chbMapIter ){
       QCheckBox* checkBox = dynamic_cast<QCheckBox*>((chbMapIter)->first);
       if (checkBox) out << checkBox->isChecked();

  }

  // Last step
  buffer.close();
  return byteArray;
  **/
}

void
VP1TrackingGeometrySystem::restoreFromState( QByteArray /*ba*/) //unused parameter
{
  messageDebug("WARNING: VP1TrackingGeometrySystem persistification disabled for now due to crashes!");
 /** sroe: none of the following code was reachable, coverity defect 17185
  // Setup stream for getting the contents of the byteArray:
  QBuffer buffer(&ba);
  buffer.open(QIODevice::ReadOnly);
  QDataStream state(&buffer);

  // Check version and pass on state info to base class:
  qint32 version;
  state >> version;
  if (version!=0)
  {
    message("Warning: State data in .vp1 file is in wrong format - ignoring!");
    return;
  }
  ensureBuildController();

  QByteArray basestate;
  state >> basestate;
  IVP13DSystemSimple::restoreFromState(basestate);

  state >> m_d->initialTrackingGeometryName;
  m_d->lineEdit_TrackingGeometryName->setText( m_d->initialTrackingGeometryName);

  retrieveTrackingGeometry();
  **/
}
