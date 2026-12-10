#!/usr/bin/env python
# Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration

## quick script to get comma-separated list of files
## This version now requires rucio to be defined to lookup the PFN

import sys, os.path, argparse, subprocess

# Parsing arguments
parser = argparse.ArgumentParser( description = "MakePlots.py options:" )
parser.add_argument( "-s", "--sampleName", help="Short name of the sample to get" )

MyArgs = parser.parse_args()
sampleName = MyArgs.sampleName

## New samples added 20/5/25 JK
## Samples use the latest ATLAS-P2-RUN4-05-00-00 geometry as described in https://codimd.web.cern.ch/nXzwmsUVSIiosWlXfxOQaA#Geometry-05-00-00 except where noted.
samplesDict = {
    "ttbar_pu200" : [
        "valid1:RDO.53187217._000001.pool.root.1", # from valid1.601229.PhPy8EG_A14_ttbar_hdamp258p75_SingleLep.recon.RDO.e8514_e8586_s4680_r17882
    ],
    "ttbar_pu200_noFPT" : [
        "valid1:RDO.53187386._000001.pool.root.1", # from valid1.601229.PhPy8EG_A14_ttbar_hdamp258p75_SingleLep.recon.RDO.e8514_e8586_s4680_r17880
    ],
    "Zee_pu200" : [
        "mc23_valid:RDO.53153588._000001.pool.root.1", # from mc23_valid.601189.PhPy8EG_AZNLO_Zee.recon.RDO.e8514_e8586_s4680_r17880
    ],
    "Zmumu_pu200" : [
        "mc23_valid:RDO.53153617._000001.pool.root.1", # from mc23_valid.601190.PhPy8EG_AZNLO_Zmumu.recon.RDO.e8514_e8586_s4680_r17880
    ],
    "singleMu_10GeV" : [
        "mc23_valid:RDO.53358314._000001.pool.root.1", # from mc23_valid.900495.PG_single_muonpm_Pt10_etaFlatnp0_43.recon.RDO.e8626_s4680_r17883
    ],
    "singleMu_100GeV" : [
        "mc23_valid:RDO.53358321._000001.pool.root.1", # from mc23_valid.900498.PG_single_muonpm_Pt100_etaFlatnp0_43.recon.RDO.e8626_s4680_r17883
    ]
}

def errorExit(rc, message):
    print(message, file=sys.stderr)
    sys.exit(rc)

prog = os.path.basename(sys.argv[0])
if sampleName not in samplesDict:
    errorExit( 1, f"{prog}: unrecognised sample name: {sampleName}" )
else:
    files=[]
    for fileName in samplesDict[ sampleName ]:
        if "/" in fileName:
            files.append( fileName )
        else:
            try:
                result = subprocess.run( ["rucio", "list-file-replicas", "--pfns", "--protocols", "root", fileName],
                                        stdout=subprocess.PIPE, text=True )
            except FileNotFoundError:
                errorExit( 2, f"{prog}: rucio not found. Use `lsetup rucio` before running {prog}" )
                raise  # keep linter happy, although we never get here
            if result.returncode != 0:
                errorExit( 3, f"{prog}: rucio list-file-replicas: failed with return code {result.returncode}" )
            pfns = result.stdout.splitlines()
            if not pfns:
                errorExit( 4, f"{prog}: rucio list-file-replicas: found no replicas for {fileName}" )
            files.append( pfns[0] )
        print( ','.join( files ) )
