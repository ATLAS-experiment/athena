/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "StorageSvc/DbReflex.h"
#include "AthenaKernel/getMessageSvc.h"
#include "GaudiKernel/MsgStream.h"

using namespace std;


bool testGuid( const string& guid, bool shouldwork, MsgStream& mylog )
{
   
   RootType typ = DbReflex::forGuid( Guid(guid) );
   if( shouldwork ) {
      if( typ ) mylog << MSG::INFO  << "GetGuid (" << guid << ") worked as expected" << endmsg;
      else      mylog << MSG::ERROR << "GetGuid did NOT work as expected" << endmsg;
   } else {
      if( !typ ) mylog << MSG::INFO << "GetGuid failed as expected" << endmsg;
      else       mylog << MSG::ERROR << "GetGuid(" << guid << ") did NOT fail as expected" << endmsg;
   }
   return not (shouldwork xor typ);
}

//coverity[root_function]
int main()
{
   MsgStream mylog( Athena::getMessageSvc(Athena::Options::Eager,true), "APR Guid TEST" );
   mylog.setLevel( MSG::VERBOSE );

   bool res = true;
   res = testGuid( "AAAAAAAA-AAAA-AAAA-AAAA-AAAAAAAAAAAF", false, mylog ) and res;
   res = testGuid( "F41DF744-242D-11E6-B472-02163E010CEC", true, mylog ) and res;
   
   mylog << MSG::INFO << "Test " << (res?"SUCCESS":"FAILURE") << endmsg;
   return res? 0 : -1;
}
