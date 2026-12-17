#!/usr/bin/env python

# art-description: DirectIOART TFile::Open
# art-type: grid
# art-include: main/Athena

import ROOT
import os

f = ROOT.TFile.Open("root://lcg-lrz-rootd.grid.lrz.de:1094/pnfs/lrz-muenchen.de/data/atlas/dq2/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1 |  root://dcache-atlas-xrootd-wan.desy.de:1094//pnfs/desy.de/atlas/dq2/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1 | root://atlasxrootd-kit.gridka.de:1094//pnfs/gridka.de/atlas/disk-only/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1")
if f: print("art-result: 0 DirectIOART_TFileOpen_protocol_ROOT")
else: print("art-result: 1 DirectIOART_TFileOpen_protocol_ROOT")
del f

f = ROOT.TFile.Open("davs://lcg-lrz-http.grid.lrz.de:443 | davs://dcache-atlas-webdav.desy.de:2880//pnfs/desy.de/atlas/dq2/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1 | davs://atlaswebdav-kit.gridka.de:2880//pnfs/gridka.de/atlas/disk-only/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1")
if f: print("art-result: 0 DirectIOART_TFileOpen_protocol_DAVS")
else: print("art-result: 1 DirectIOART_TFileOpen_protocol_DAVS")
del f

f = ROOT.TFile.Open("https://lcg-lrz-http.grid.lrz.de:443//pnfs/lrz-muenchen.de/data/atlas/dq2/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1 | https://dcache-atlas-webdav.desy.de:2880//pnfs/desy.de/atlas/dq2/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1 | https://atlaswebdav-kit.gridka.de:2880//pnfs/gridka.de/atlas/disk-only/atlasdatadisk/rucio/mc16_13TeV/fe/21/AOD.11982116._000010.pool.root.1")
if f: print("art-result: 0 DirectIOART_TFileOpen_protocol_HTTPS")
else: print("art-result: 1 DirectIOART_TFileOpen_protocol_HTTPS")
del f

outstr = """<?xml version="1.0" encoding="UTF-8" standalone="no" ?>
<!-- Edited By POOL -->
<!DOCTYPE POOLFILECATALOG SYSTEM "InMemory">
<POOLFILECATALOG>

</POOLFILECATALOG>"""
with open("PoolFileCatalog.xml", "w") as outfile:
  outfile.write(outstr)
