/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// AlignWrt.cxx
// Richard Hawkings, started 15/4/04
// Algorithm to create ID Alignment database in TDS and optionally write
// it to conditions database
//
#include <fstream>
#include "AthenaBaseComps/AthCheckMacros.h" 	
#include "GaudiKernel/SmartDataPtr.h"
#include "AthenaKernel/IOVTime.h"
#include "InDetAlignGenTools/IInDetAlignDBTool.h"
#include "DetDescrConditions/DetCondKeyTrans.h"
#include "RegistrationServices/IIOVRegistrationSvc.h"

#include "InDetAlignGenAlgs/InDetAlignWrt.h"
#include "GeoPrimitives/CLHEPtoEigenConverter.h"


StatusCode InDetAlignWrt::initialize() {
  ATH_MSG_DEBUG( "InDetAlignWrt::initialize() called" );
  // get storegate pointers
  if ( (evtStore().retrieve().isFailure()) ||
       (detStore().retrieve().isFailure())) {
    ATH_MSG_VERBOSE ("StoreGate or DetStore services not found" );
    return StatusCode::FAILURE;
  }


  ATH_CHECK( m_iddbtool.retrieve() );

  // get second InDetAlignDBTool for migration if needed
  if (m_par_migrate) {
    ATH_CHECK (m_migratetool.retrieve() );
  }
  
  if (msgLvl(MSG::DEBUG)) {
    if (m_par_create) msg() << "ID Alignment database structures will be created" << endmsg;
    if (m_par_rfile!="") {
      if (m_par_ntuple) msg() << "Alignment constants will be initialised from ntuple: " << m_par_rfile.value() << endmsg;  
      else msg() << "Alignment constants will be initialised from text file" << m_par_rfile.value() << endmsg;
    }
    if (m_par_dispfile!="") 
      msg() << "Alignment constants will be set according to recipe in file " << m_par_dispfile.value() << endmsg;
    if (m_par_wrt) 
      msg() << "ID Alignment database structures will be written on run " 
      << m_par_wrtrun.value() << " event " << m_par_wrtevent.value() << endmsg;
    if (m_par_wfile!="") 
      msg() << "Structures will be written on file " << m_par_wfile.value() << endmsg;
  if (m_par_writetop) 
    msg() << "Toplevel transforms will be read from file " << m_par_topname.value() 
    << "and written on run " << m_par_wrtrun.value() << " event " << m_par_wrtevent.value() << endmsg;
  if (!m_par_wrtiov) 
    msg() << "IOV writing will be suppressed - only output stream" << endmsg;
  }

  return StatusCode::SUCCESS;
}

StatusCode InDetAlignWrt::execute(const EventContext& /*ctx*/) {

  if (!m_setup) {
    m_setup=true;
    if (m_par_create) {
      ATH_MSG_DEBUG( 
        "Creating null alignment database from geometry information in GeoModel");
      m_iddbtool->createDB();
    }
    if (m_par_rfile!="") {
      if (m_par_ntuple) {
	m_iddbtool->readNtuple(m_par_rfile);
      } else {
	m_iddbtool->readTextFile(m_par_rfile);
      }
    }
    if (m_par_dispmode>0 || m_par_dispcsc>0) DispDB();
    if (m_par_dispfile!="") dispFile();
    if (m_par_print) m_iddbtool->printDB(2);
  }
  // make a fall back solution in case event info not available to prevent crash
  int run = -1;
  int event = 0;
  if (evtStore()->contains< xAOD::EventInfo >( "EventInfo" ) && 
		  StatusCode::SUCCESS==evtStore()->retrieve(p_eventinfo)) {
    run=p_eventinfo->runNumber();
    event=p_eventinfo->eventNumber();
  }

  ATH_MSG_DEBUG(  "In AlignWrt::execute for run/event " << run << 
      "," << event );
  // trigger database write by setting filter passed to false
  if ((m_par_wrt || m_par_writetop) && 
      m_par_wrtrun==run && m_par_wrtevent==event) doOutput();

  return StatusCode::SUCCESS;
}


StatusCode InDetAlignWrt::finalize() {
  if (m_par_wrtrun==-1) doOutput();
  if (m_par_migrate) doMigration();
  return StatusCode::SUCCESS;
}

void InDetAlignWrt::DispDB() {
  // displace silicon modules according to recipe in DispMode
  // or use DispCSC if appropriate parameter is set
  //if (m_par_dispcsc!=0) {
  //  ATH_MSG_DEBUG("DispCSC called for mode " << m_par_dispcsc );
  //  m_iddbtool->dispCSC(m_par_dettype, m_par_bec, m_par_layer, m_par_ring,
  //    m_par_sector, m_par_dispcsc);
  //} else {
  ATH_MSG_DEBUG( "DispDB called for mode " << m_par_dispmode.value() );
  m_iddbtool->dispGroup(m_par_dettype,m_par_bec,m_par_layer,m_par_ring,m_par_sector,
			m_par_rphidisp,m_par_rdisp,m_par_zdisp,m_par_systdisp,m_par_dispmode,m_par_irskip);
  //}
}

void InDetAlignWrt::dispFile() {
  ATH_MSG_DEBUG( 
    "::dispFile() : Initialise AlignableTransforms from parameters file "
    << m_par_dispfile.value() );
  std::ifstream infile;
  infile.open(m_par_dispfile.value().c_str());
  // loop over lines in file
  int nline=0;
  std::string cline;
  int level,isyst,dettype,bec,layer,ring,sector;
  float rpd,rd,zd;
  while (infile >> level >> isyst >> dettype >> bec >> layer >> ring >> 
   sector >> rpd >> 
   rd >> zd) {
    ++nline;
    ATH_MSG_DEBUG( "Add displacement level " << level << " syst " << 
       isyst << " to [det,bec,layer] [" << dettype << "," << bec << "," << 
       layer << "] {rphi,r,z} {" << rpd << "," << rd << "," << zd << "}" );
    m_iddbtool->dispGroup(dettype,bec,layer,ring,sector,
        rpd,rd,zd,isyst,level,m_par_irskip);
  } // end of input loop
  ATH_MSG_DEBUG( "Read " << nline << 
     " displacement recipe lines" );
}

void InDetAlignWrt::doOutput() {
  // write all objects and fill IOV database 
  if (m_par_wrt) {
    // first sort, just in case
    m_iddbtool->sortTrans();
    if (m_par_wfile=="") {
      ATH_MSG_DEBUG( "doOutput for AlignableTransforms" );
      if (StatusCode::SUCCESS!=m_iddbtool->outputObjs()) 
        msg(MSG::ERROR) << "Write of AlignableTransforms fails" << endmsg;
      if (m_par_wrtiov)
  m_iddbtool->fillDB(m_par_iovtag,m_par_run1,m_par_evt1,m_par_run2,m_par_evt2);
    } else {
      m_iddbtool->writeFile(m_par_ntuple,m_par_wfile);
    }
  }
  if (m_par_writetop) {
    genTopTrans();
  }
}

void InDetAlignWrt::genTopTrans() {
  // generate top level transforms into TDS
  ATH_MSG_DEBUG( "Initialise TOPTRANS from parameters file: " <<
     m_par_topname.value());
  DetCondKeyTrans* dkp=new DetCondKeyTrans();
  std::ifstream infile;
  infile.open(m_par_topname.value().c_str());
  // loop over all lines in file
  int nline=0;
  std::string cline,key;
  float xd,yd,zd,phi,theta,psi;
  while (infile >> key >> xd >> yd >> zd >> phi >> theta >> psi) {
    ++nline;
    ATH_MSG_DEBUG( "Add transform name: " << key << " x/y/z " << xd << "," << yd <<
       "," << zd << " phi/theta/psi " << phi << "," << theta << "," << psi );
    HepGeom::Transform3D newtrans=HepGeom::Transform3D(CLHEP::HepRotation(phi,theta,psi),
             CLHEP::Hep3Vector(xd,yd,zd));
    dkp->setTransform(key,newtrans);
  }
  ATH_MSG_DEBUG( "Read " << nline << " lines from recipe file" );
  // record object in TDS
  if (StatusCode::SUCCESS==detStore()->record(dkp,"/GLOBAL/GEOM/TOPTRANS")) {
    ATH_MSG_DEBUG( "Recorded TOPTRANS in TDS" );
  } else {
    ATH_MSG_DEBUG( "Failed to record TOPTRANS in TDS");
  }
}

void InDetAlignWrt::doMigration() {
  ATH_MSG_DEBUG( "Convert Pixel/SCT alignment from old to new format");
  // create new format database
  m_migratetool->createDB();
  // copy data from old to new database via temporary file
  m_iddbtool->writeFile(false,"migrate.dat");
  m_migratetool->readTextFile("migrate.dat");
  m_migratetool->writeFile(false,"migrate.check");
  // write data to POOL file and optionally IOV
  if (StatusCode::SUCCESS!=m_migratetool->outputObjs())
    msg(MSG::ERROR) << "Write of AlignableTransform fails" << endmsg;
  if (m_par_wrtiov)
    m_migratetool->fillDB(m_par_iovtag,m_par_run1,m_par_evt1,m_par_run2,m_par_evt2);
}
