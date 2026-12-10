/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CxxUtils/checker_macros.h"
ATLAS_NO_CHECK_FILE_THREAD_SAFETY;

#include "src/MDTSensitiveDetector.h"

#include "gtest/gtest.h"

#include <vector>
#include <memory>

#include "TestTools/initGaudi.h"

#include "G4HCofThisEvent.hh"
#include "G4Step.hh"
#include "G4TouchableHistory.hh"

#include "G4Track.hh"
#include "G4StepPoint.hh"
#include "G4DynamicParticle.hh"
#include "G4ThreeVector.hh"
#include "G4Box.hh"
#include "G4NistManager.hh"
#include "G4Material.hh"
#include "G4VPhysicalVolume.hh"
#include "G4SystemOfUnits.hh"
#include "G4TrackStatus.hh"  
#include "G4ChargedGeantino.hh"

#include "G4AtlasTools/DerivedG4PhysicalVolume.h"
#include "G4AtlasTools/DerivedG4SensitiveDetectorTestSetting.h"
#include "G4AtlasTools/DerivedG4Process.h"
#include "G4AtlasTools/DerivedG4SensitiveDetector.h"

//set environment
class GaudiEnvironment : public ::testing::Environment {
  protected:
  virtual void SetUp() override {
    Athena_test::initGaudi("MuonG4SD/optionForTest.txt", m_svcLoc);
  }
  ISvcLocator* m_svcLoc = nullptr;
};
class MDTSensitiveDetectortest : public ::testing::Test {	
  protected:
    virtual void SetUp() override {
    }

    virtual void TearDown() override {
    }
};
//end of environment setting

TEST_F ( MDTSensitiveDetectortest, ProcessHits )
{
  G4Step sp;
  G4TouchableHistory th;

  G4double totalenergydeposit = 3.0;

  std::vector<G4String> physicalname = {"Atlas::Atlas","MUONQ02::MUONQ02","Muon::MuonSys","BIL1_station","ml[1]MDT01component","DriftTube17","SensitiveGas"};
  G4String logicalname = "logicalName";
  std::vector<G4int> copynos = {0,0,0,404,1,138,16969};
  G4ThreeVector preStepPos = G4ThreeVector(0,0,1);
  G4ThreeVector postStepPos = G4ThreeVector(0,0,2);
  G4double globaltime0 = 0.5;
  G4double kineticenergy0 = 1.5;
  G4double velocity0 = 99.93100;
  G4double globaltime = 5.0;
  G4double kineticenergy = 0.5;
  G4double globaltime1 = 0.5;
  G4double kineticenergy1 = 0.5;
  G4double velocity1 = 99.93100;
  G4double steplength = 1.0;
  G4double charge = 1.0;
  G4int encoding = 22;
  G4int antiencoding = 22;
  G4String astring = "Cerenkov";
  G4ProcessType atype = (G4ProcessType)0;
  G4String nop1 = "opticalphoton";
  G4String nop2 = "opticalphoton";
  G4String nop3 = "photon";
  DerivedG4SensitiveDetectorTestSetting(sp, totalenergydeposit, physicalname, logicalname, copynos, preStepPos, postStepPos, globaltime0, kineticenergy0, velocity0, globaltime, kineticenergy, globaltime1, kineticenergy1, velocity1, steplength, charge, encoding, antiencoding, astring, atype, nop1, nop2, nop3);

//the following lines aims to set a G4StepPoint object for sp as a PreStepPoint since the setting for that in the function DerivedG4SensitiveDetectorTestSetting is not complete
  G4StepPoint* stepPoint0 = new G4StepPoint();
  stepPoint0->SetPosition(preStepPos);//para
  G4NavigationHistory* navigationHistory0 = new G4NavigationHistory();
  G4String boxName0 = "name";
  G4Box* box0 = new G4Box(boxName0, 1.0, 1.0, 1.0);
  G4NistManager* man = G4NistManager::Instance();
  G4Material* material0 = man->FindOrBuildMaterial("G4_AIR");
  G4String name0 = "logicalName";
  G4LogicalVolume* fLogical0 = new G4LogicalVolume(box0, material0, name0);
  G4MySensitiveDetector* SDetector = new G4MySensitiveDetector("SensitiveDetectorName");
  fLogical0->SetSensitiveDetector(SDetector);
  G4String PhysicalName0 = physicalname[0];//para
  G4VPhysicalVolume* pPhysical0 = nullptr;
  G4MyPhysicalVolume* physicalVolume0 = new G4MyPhysicalVolume(nullptr, G4ThreeVector(0,0,0), PhysicalName0, fLogical0, pPhysical0);
  G4int CopyNo0 = copynos[0];
  physicalVolume0->SetCopyNo(CopyNo0);//para
  G4int nReplica0 = 2;
  navigationHistory0->SetFirstEntry(physicalVolume0);
  if (physicalname.size()==1) {
    // temporary workaround
    navigationHistory0->NewLevel(physicalVolume0, kNormal, nReplica0);
    navigationHistory0->NewLevel(physicalVolume0, kNormal, nReplica0);
    navigationHistory0->NewLevel(physicalVolume0, kNormal, nReplica0);
    navigationHistory0->NewLevel(physicalVolume0, kNormal, nReplica0);
    navigationHistory0->NewLevel(physicalVolume0, kNormal, nReplica0);
  }
  else {
    bool skip(true);
    size_t idx(0);
    for( const auto& name : physicalname) {
      if (skip) { skip=false; ++idx; continue; }//skip first entry
      G4MyPhysicalVolume* parentPhysVol = new G4MyPhysicalVolume(nullptr, G4ThreeVector(0,0,0), name, fLogical0, pPhysical0);
      parentPhysVol->SetCopyNo(copynos[idx]);
      ++idx;
      navigationHistory0->NewLevel(parentPhysVol, kNormal, nReplica0);
    }
  }
  G4TouchableHistory* touchableHistory0 = new G4TouchableHistory(*navigationHistory0);
  G4TouchableHandle touchableHandle0(touchableHistory0);
  stepPoint0->SetTouchableHandle(touchableHandle0);
  G4double GlobalTime00 = globaltime0;
  G4double KineticEnergy00 = kineticenergy0;
  G4double Velocity00 = velocity0;
  stepPoint0->SetGlobalTime(GlobalTime00);//para
  stepPoint0->SetKineticEnergy(KineticEnergy00);//para
  stepPoint0->SetVelocity(Velocity00);//para

  G4Material* material00 = man->FindOrBuildMaterial("G4_WATER");
  stepPoint0->SetMaterial(material00); 

  sp.SetPreStepPoint(stepPoint0);

//the following lines aims to set a G4StepPoint object for sp as a PostStepPoint since the setting for that in the function DerivedG4SensitiveDetectorTestSetting is not complete
  G4StepPoint* stepPoint = new G4StepPoint();
  stepPoint->SetPosition(preStepPos);//para
  G4NavigationHistory* navigationHistory = new G4NavigationHistory();
  G4String boxName = "name";
  G4Box* box = new G4Box(boxName, 1.0, 1.0, 1.0);
  G4Material* material = man->FindOrBuildMaterial("G4_AIR");
  G4String name = "logicalName";
  G4LogicalVolume* fLogical = new G4LogicalVolume(box, material, name);
  G4String PhysicalName = physicalname[0];//para
  G4VPhysicalVolume* pPhysical = nullptr;
  G4MyPhysicalVolume* physicalVolume = new G4MyPhysicalVolume(nullptr, G4ThreeVector(0,0,0), PhysicalName, fLogical, pPhysical);
  G4int CopyNo = copynos[0];
  physicalVolume->SetCopyNo(CopyNo);//para
  G4int nReplica = 2;
  navigationHistory->SetFirstEntry(physicalVolume);
  if (physicalname.size()==1) {
    // temporary workaround
    navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
    navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
    navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
    navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
    navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
  }
  else {
    bool skip(true);
    size_t idx(0);
    for( const auto& name : physicalname) {
      if (skip) { skip=false; ++idx; continue; }//skip first entry
      G4MyPhysicalVolume* parentPhysVol = new G4MyPhysicalVolume(nullptr, G4ThreeVector(0,0,0), name, fLogical0, pPhysical0);
      parentPhysVol->SetCopyNo(copynos[idx]);
      ++idx;
      navigationHistory->NewLevel(parentPhysVol, kNormal, nReplica);
    }
  }
  G4TouchableHistory* touchableHistory = new G4TouchableHistory(*navigationHistory);
  G4TouchableHandle touchableHandle(touchableHistory);
  stepPoint->SetTouchableHandle(touchableHandle);
  G4double GlobalTime0 = globaltime0;
  G4double KineticEnergy0 = kineticenergy0;
  G4double Velocity0 = velocity0;
  stepPoint->SetGlobalTime(GlobalTime0);//para
  stepPoint->SetKineticEnergy(KineticEnergy0);//para
  stepPoint->SetVelocity(Velocity0);//para

  G4Material* material1 = man->FindOrBuildMaterial("G4_WATER");
  stepPoint->SetMaterial(material1);

//  sp.SetPreStepPoint(stepPoint);
  sp.SetPostStepPoint(stepPoint);

//the following lines aims to set a G4Track object for sp since the setting in the function DerivedG4SensitiveDetectorTestSetting is not complete
  G4double Charge = charge;
  G4int Encoding = encoding;
  G4int Antiencoding = antiencoding;
  G4String NOP1 = "higgs";
  G4String NOP2 = "higgs";
  G4String NOP3 = "higgs";
  G4ParticleDefinition* particle = new G4ParticleDefinition(NOP1,         0.0*MeV,       0.0*MeV,         Charge,//para
                    2,              -1,            -1,
                    0,               0,             0,
              NOP2,               0,             0,          Encoding,//para
              true,               -1.0,          nullptr,
             false,           NOP3,          Antiencoding//para
              );
  G4ThreeVector aMomentumDirection(0,0,0);
  G4double aKineticEnergy = kineticenergy;//para
  G4DynamicParticle* dynamicPar = new G4DynamicParticle(particle, aMomentumDirection, aKineticEnergy);
  G4double aValueTime = 1;
  G4ThreeVector ValuePosition(1.0, 1.0, 1.0);
  G4Track* track = new G4Track(dynamicPar, aValueTime, ValuePosition);
  G4double globalTime = globaltime;
  track->SetGlobalTime(globalTime);//para
  int trackID = 3;
  track->SetTrackID(trackID);
  G4String boxName1 = "name";
  G4Box* box1 = new G4Box(boxName1, 1.0, 1.0, 1.0);
  G4Material* material2 = man->FindOrBuildMaterial("G4_AIR");
  G4String name2 = "logicalname1";//para
  G4LogicalVolume* fLogical1 = new G4LogicalVolume(box1, material2, name2);
  track->SetLogicalVolumeAtVertex(fLogical1);
  G4Step* stepForTrack = new G4Step();
  G4StepPoint* stepPoint2 = new G4StepPoint();
  stepForTrack->SetPreStepPoint(stepPoint2);
  track->SetStep(stepForTrack);

  G4ProcessType aType = atype; 
  G4String aString = std::move(astring);
  G4MyProcess* process = new G4MyProcess( aString, aType );//para para
  track->SetCreatorProcess( process );

  track->SetTouchableHandle(touchableHandle);
  track->SetTrackStatus(fStopAndKill);

  sp.SetTrack(track);
//end

  MDTSensitiveDetector sd2("name2", "name2", 78); // all MDT/sMDT chambers used in Run1/2 have maximum 78 tubes
  sd2.Initialize( nullptr );
  auto hitColl = std::make_unique<MDTSimHitCollection>();
  sd2.m_MDTHitColl = hitColl.get();
  sd2.ProcessHits(&sp, &th );

  int barcode = 0;
  HepMcParticleLink plink(barcode,0,HepMcParticleLink::IS_POSITION,HepMcParticleLink::IS_BARCODE); // FIXME barcode-based

  MDTSimHitCollection* a = sd2.m_MDTHitColl;
  ASSERT_EQ(a->begin()->MDTid(), 35753088); //test if the MDTid value of the Hit generated by this member function is right, the same below
  ASSERT_EQ(a->begin()->globalTime(), 0.5);
  ASSERT_EQ(a->begin()->driftRadius(), 0);
  ASSERT_EQ(a->begin()->localPosition(), Amg::Vector3D(0,0,1));
  ASSERT_EQ(a->begin()->particleLink(), plink);
  ASSERT_EQ(a->begin()->stepLength(), 1);
  ASSERT_EQ(a->begin()->energyDeposit(), 3);
  ASSERT_EQ(a->begin()->particleEncoding(), 22);
  ASSERT_EQ(a->begin()->kineticEnergy(), 1.5);

}

namespace {
enum class TraversalEnd { Continue, LeaveTube, Kill };

G4Material* traversalMaterial(bool outside)
{
  const char* name = outside ? "MdtTraversalOutside" : "MdtTraversalGas";
  if (auto* material = G4Material::GetMaterial(name, false)) return material;
  return new G4Material(name, 1., 1.*g/mole, 1.*g/cm3);
}

G4TouchableHandle traversalGeometry(MDTSensitiveDetector& detector,
                                    int tube = 0, bool outside = false)
{
  auto* solid = new G4Box("MdtTraversalSolid", 1000., 1000., 1000.);
  auto* logical = new G4LogicalVolume(solid, traversalMaterial(outside), "MdtTraversalLogical");
  if (!outside) logical->SetSensitiveDetector(&detector);
  const std::vector<G4String> names = {
    "Atlas::Atlas", "MUONQ02::MUONQ02", "Muon::MuonSys", "BIL1_station",
    "ml[1]MDT01component", "DriftTube17", "SensitiveGas"
  };
  const int copies[] = {0, 0, 0, 404, 1, 138 + tube, 16969};
  G4NavigationHistory history;
  for (std::size_t i = 0; i < names.size(); ++i) {
    auto* volume = new G4MyPhysicalVolume(nullptr, G4ThreeVector(), names[i], logical, nullptr);
    volume->SetCopyNo(copies[i]);
    if (i == 0) history.SetFirstEntry(volume);
    else history.NewLevel(volume, kNormal, 0);
  }
  return G4TouchableHandle(new G4TouchableHistory(history));
}

std::unique_ptr<G4Track> traversalTrack(int id, const G4TouchableHandle& tube)
{
  auto* particle = new G4DynamicParticle(G4ChargedGeantino::Definition(),
                                        G4ThreeVector(0., 0., 1.), 100.);
  auto track = std::make_unique<G4Track>(particle, 0., G4ThreeVector());
  track->SetTrackID(id);
  track->SetTouchableHandle(tube);
  track->SetLogicalVolumeAtVertex(tube->GetVolume()->GetLogicalVolume());
  return track;
}

void traversalStep(MDTSensitiveDetector& detector, G4Track& track,
                   const G4TouchableHandle& tube, const G4TouchableHandle& outside,
                   double radius, double z, double time, double energy, TraversalEnd end)
{
  G4Step step;
  step.SetTrack(&track);
  track.SetStep(&step);
  track.SetTouchableHandle(tube);
  track.SetTrackStatus(end == TraversalEnd::Kill ? fStopAndKill : fAlive);
  for (auto* point : {step.GetPreStepPoint(), step.GetPostStepPoint()}) {
    point->SetPosition(G4ThreeVector(radius, 0., z));
    point->SetGlobalTime(time);
    point->SetKineticEnergy(100.);
  }
  step.GetPreStepPoint()->SetTouchableHandle(tube);
  step.GetPreStepPoint()->SetMaterial(traversalMaterial(false));
  step.GetPostStepPoint()->SetTouchableHandle(end == TraversalEnd::LeaveTube ? outside : tube);
  step.GetPostStepPoint()->SetMaterial(traversalMaterial(end == TraversalEnd::LeaveTube));
  step.SetStepLength(1.);
  step.SetTotalEnergyDeposit(energy);
  EXPECT_TRUE(detector.ProcessHits(&step, nullptr));
  track.SetStep(nullptr);
}

void expectTraversalHit(const MDTSimHit& hit, double radius, double z, double time, double energy)
{
  EXPECT_EQ(hit.driftRadius(), radius);
  EXPECT_EQ(hit.localPosition(), Amg::Vector3D(radius, 0., z));
  EXPECT_EQ(hit.globalTime(), time);
  EXPECT_EQ(hit.energyDeposit(), energy);
  EXPECT_EQ(hit.stepLength(), 1.);
  EXPECT_EQ(hit.kineticEnergy(), 100.);
  EXPECT_EQ(hit.particleEncoding(), G4ChargedGeantino::Definition()->GetPDGEncoding());
  EXPECT_EQ(hit.particleLink().barcode(), 0);
}
}

TEST_F ( MDTSensitiveDetectortest, InterleavedTracks )
{
  MDTSensitiveDetector detector("MdtTraversal", "MdtTraversal", 78);
  detector.Initialize(nullptr);
  MDTSimHitCollection hits;
  detector.m_MDTHitColl = &hits;
  const auto tube = traversalGeometry(detector);
  const auto otherTube = traversalGeometry(detector, 1);
  const auto outside = traversalGeometry(detector, 0, true);
  auto a = traversalTrack(11, tube);
  auto b = traversalTrack(12, tube);

  // B passes closer to the same wire, but must not change A's closest point.
  traversalStep(detector, *a, tube, outside, 5., 100., 10., .125, TraversalEnd::Continue);
  traversalStep(detector, *b, tube, outside, 1., 200., 20., .25, TraversalEnd::Continue);
  EXPECT_EQ(detector.m_closestApproach.size(), 2u);
  traversalStep(detector, *a, tube, outside, 4., 102., 12., .125, TraversalEnd::Continue);
  traversalStep(detector, *a, tube, outside, 6., 103., 13., .125, TraversalEnd::Kill);
  traversalStep(detector, *b, tube, outside, 2., 201., 21., .25, TraversalEnd::Kill);
  ASSERT_EQ(hits.size(), 2u);
  expectTraversalHit(hits[0], 4., 102., 12., .125);
  expectTraversalHit(hits[1], 1., 200., 20., .25);
  EXPECT_TRUE(detector.m_closestApproach.empty());

  // Leaving and revisiting a tube starts a fresh traversal, also for one ID.
  auto c = traversalTrack(13, tube);
  traversalStep(detector, *c, tube, outside, 3., 300., 30., .125, TraversalEnd::Continue);
  traversalStep(detector, *c, tube, outside, 4., 301., 31., .125, TraversalEnd::LeaveTube);
  traversalStep(detector, *c, otherTube, outside, 2., 400., 40., .125, TraversalEnd::LeaveTube);
  traversalStep(detector, *c, tube, outside, 9., 500., 50., .125, TraversalEnd::LeaveTube);
  ASSERT_EQ(hits.size(), 5u);
  EXPECT_NE(hits[2].MDTid(), hits[3].MDTid());
  EXPECT_EQ(hits[2].MDTid(), hits[4].MDTid());
  expectTraversalHit(hits[2], 3., 300., 30., .125);
  expectTraversalHit(hits[3], 2., 400., 40., .125);
  expectTraversalHit(hits[4], 9., 500., 50., .125);

  // Unfinished traversals cannot leak through either event reset boundary.
  traversalStep(detector, *c, tube, outside, 1., 600., 60., .125, TraversalEnd::Continue);
  detector.EndOfEvent(nullptr);
  EXPECT_TRUE(detector.m_closestApproach.empty());
  traversalStep(detector, *c, tube, outside, 8., 800., 80., .125, TraversalEnd::LeaveTube);
  traversalStep(detector, *c, tube, outside, 1., 900., 90., .125, TraversalEnd::Continue);
  detector.Initialize(nullptr);
  detector.m_MDTHitColl = &hits;
  EXPECT_TRUE(detector.m_closestApproach.empty());
  traversalStep(detector, *c, tube, outside, 7., 901., 91., .125, TraversalEnd::LeaveTube);
  ASSERT_EQ(hits.size(), 7u);
  expectTraversalHit(hits[5], 8., 800., 80., .125);
  expectTraversalHit(hits[6], 7., 901., 91., .125);
}

TEST_F ( MDTSensitiveDetectortest, GetIdentifier )
{
//the following line aims to define a complete G4TouchableHistory object
  G4NavigationHistory* navigationHistory = new G4NavigationHistory();
  G4String boxName = "name";
  G4Box* box = new G4Box(boxName, 1.0, 1.0, 1.0);
  G4NistManager* man = G4NistManager::Instance();
  G4Material* material = man->FindOrBuildMaterial("G4_AIR");
  G4String name = "logicalName";
  G4LogicalVolume* fLogical = new G4LogicalVolume(box, material, name);
  std::vector<G4String> physicalname = {"physical_MDT_Muon::STN[2]_av___impr_Name"};
  G4VPhysicalVolume* pPhysical = nullptr;
  G4MyPhysicalVolume* physicalVolume = new G4MyPhysicalVolume(nullptr, G4ThreeVector(0,0,0), physicalname[0], fLogical, pPhysical);
  physicalVolume->SetCopyNo(10100000);
  G4int nReplica = 2;
  navigationHistory->SetFirstEntry(physicalVolume);
  navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
  navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
  navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
  navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
  navigationHistory->NewLevel(physicalVolume, kNormal, nReplica);
  G4TouchableHistory* touchableHistory = new G4TouchableHistory(*navigationHistory);

  MDTSensitiveDetector sd3("name3", "name3", 78); // all MDT/sMDT chambers used in Run1/2 have maximum 78 tubes
  int theID = sd3.GetIdentifier(touchableHistory);

  ASSERT_EQ(theID, 335872);

}

int main( int argc, char** argv ) {

  auto g=new GaudiEnvironment;
  ::testing::AddGlobalTestEnvironment(g);
  ::testing::InitGoogleTest( &argc, argv );
  return RUN_ALL_TESTS();

}
