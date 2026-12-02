# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentFactory import CompFactory

def LArFixElecSCCalibCfg(flags, fixflag=0, fixfactor=0.):

   #Get basic services and cond-algos
   if fixflag != 4: 
      from LArCalibProcessing.LArCalibBaseConfig import LArCalibBaseCfg
      result=LArCalibBaseCfg(flags)
   else: 
      from LArCabling.LArCablingConfig import LArOnOffIdMappingSCCfg
      result = LArOnOffIdMappingSCCfg(flags)
      result.addCondAlgo(CompFactory.CaloSuperCellAlignCondAlg('CaloSuperCellAlignCondAlg'))
      from LArConfiguration.LArElecCalibDBConfig import LArElecCalibDBMCSCCfg
      result.merge(LArElecCalibDBMCSCCfg(flags,["NoiseSC"]))

   result.addEventAlgo(CompFactory.FixLArElecSCCalib(SCCablingKey="LArOnOffIdMapSC",
                                                     FixFactor = fixfactor,
                                                     FixFlag = fixflag
                                                    ))

   from RegistrationServices.OutputConditionsAlgConfig import OutputConditionsAlgCfg
   result.merge(OutputConditionsAlgCfg(flags,
                                       outputFile="dummy.root",
                                       ObjectList=["CondAttrListCollection#"+flags.LArCalib.DetCellParams.Folder, ],
                                       IOVTagList=[flags.LArCalib.Input.Type],
                                       Run1=flags.LArCalib.IOVStart,
                                       Run2=flags.LArCalib.IOVEnd
                                   ))

   #RegistrationSvc
   result.addService(CompFactory.IOVRegistrationSvc(RecreateFolders = True, SVFolder=False,
                                     OverrideNames = [flags.LArCalib.Input.SubDet], OverrideTypes = ["Blob16M"]))

   #MC Event selector since we have no input data file
   from McEventSelector.McEventSelectorConfig import McEventSelectorCfg
   result.merge(McEventSelectorCfg(flags,
                                   RunNumber         = flags.LArCalib.Input.RunNumbers[0],
                                   EventsPerRun      = 1,
                                   FirstEvent        = 1,
                                   InitialTimeStamp  = 0,
                                   TimeStampInterval = 1))

   return result

if __name__=="__main__":

    import sys
    import argparse
 
    # now process the CL options and assign defaults
    parser = argparse.ArgumentParser(formatter_class=argparse.ArgumentDefaultsHelpFormatter)
    parser.add_argument('-i','--infile', dest='infile', default="", help='Input file with constants`', type=str)
    parser.add_argument('-r','--run', dest='run', default=404400, help='Run to use query/create DB`', type=int)
    parser.add_argument('--flag', dest='flag', default=0, help='Flag, which action to start`', type=int)
    parser.add_argument('--factor', dest='factor', default=0., help='Factor to use`', type=float)
    parser.add_argument('-f','--folder', dest='fld', default="", help='Folder for constants`', type=str)
    parser.add_argument('-t','--tag', dest='tag', default="", help='Folder tag for constants`', type=str)
    parser.add_argument('-b','--blob', dest='blb', default="", help='Blob name for constants`', type=str)
    parser.add_argument('-o','--outfile', dest='outfile', default="Float.db", help='Output sqlite file', type=str)
    parser.add_argument('-m','--nocheck', dest='check', default=True, action="store_false", help='check input file ?')
 
    args = parser.parse_args()
    if help in args and args.help is not None and args.help:
       parser.print_help()
       sys.exit(0)
 
    for _, value in args._get_kwargs():
     if value is not None:
         print(value)

    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    flags=initConfigFlags()
    from LArCalibProcessing.LArCalibConfigFlags import addLArCalibFlags
    addLArCalibFlags(flags, True)

    flags.Input.Files=[]
    flags.LArCalib.isSC = True
    flags.LArCalib.Input.RunNumbers = [args.run,]
    flags.Input.RunNumbers=flags.LArCalib.Input.RunNumbers

    if args.flag == 4:
       flags.Input.isMC=True
       flags.IOVDb.DatabaseInstance="OFLP200"
       flags.IOVDb.GlobalTag = "OFLCOND-MC21-SDR-RUN4-05"
    else:   
       flags.IOVDb.DatabaseInstance="CONDBR2"
       flags.IOVDb.GlobalTag = "LARCALIB-RUN2-00"
    flags.IOVDb.DBConnection="sqlite://;schema=" + args.outfile +";dbname="+flags.IOVDb.DatabaseInstance

    flags.LAr.doAlign=True
    from AthenaConfiguration.TestDefaults import defaultGeometryTags
    flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN3

    #The global tag we are working with

    # misusing these flags, but do not want to introduce new ones
    flags.LArCalib.DetCellParams.Folder=args.fld
    flags.LArCalib.Input.Files=[args.infile]
    flags.LArCalib.Input.Type=args.tag
    flags.LArCalib.Input.SubDet=args.blb

    flags.LArCalib.doValidation=args.check

    #Define the global output Level:
    from AthenaCommon.Constants import INFO
    flags.Exec.OutputLevel = INFO

    flags.Detector.GeometryID = False
    flags.Detector.GeometryITk = False
    flags.Detector.GeometryHGTD = False
    flags.Detector.GeometryCalo = False
    flags.Detector.GeometryMuon = False
    flags.Detector.GeometryForward = False

    flags.lock()

    from AthenaConfiguration.MainServicesConfig import MainServicesCfg

    cfg=MainServicesCfg(flags)
    cfg.merge(LArFixElecSCCalibCfg(flags,fixflag=args.flag, fixfactor=args.factor))

    # for debugging uncomment:   
    #cfg.getService("MessageSvc").defaultLimit=999999999

    cfg.run(1)

