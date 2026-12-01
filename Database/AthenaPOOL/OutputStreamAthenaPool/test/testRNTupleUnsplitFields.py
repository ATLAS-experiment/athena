#!/usr/bin/env python3
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Check the RNTupleUnsplitFields argument of OutputStreamCfg: with RNTuple output the
# listed fields are written without byte splitting, other fields keep the default split
# encoding. With TTree output no attribute is set.

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.TestDefaults import defaultTestFiles
from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
import sys

STREAM = "DAOD_UNSPLITTEST"
# Only EventInfo is written, so that the test runs in all projects (e.g. AthGeneration has no xAODTrigger)
UNSPLIT_FIELD = "EventInfoAux:"                    # requested unsplit: the static EventInfo aux store (struct field)
SPLIT_FIELD = "EventInfoAuxDyn:onlineBeamPosX"     # not requested, a dynamic EventInfo variable
ITEMS = ["xAOD::EventInfo#EventInfo", "xAOD::EventAuxInfo#EventInfoAux."]


def unsplitAttributes(acc, fileName):
    return [a for a in acc.getService("AthenaPoolCnvSvc").PoolAttributes
            if "RNTUPLE_UNSPLIT_FIELD_LIST" in a and fileName in a]


def columnTypes(fileName, ntupleName, fieldPrefix):
    """Return {qualified field name-column index: column type name} for fields starting with fieldPrefix."""
    import ROOT
    names = {int(getattr(ROOT.ENTupleColumnType, n)): n[1:] for n in dir(ROOT.ENTupleColumnType) if n.startswith("k")}
    inspector = ROOT.Experimental.RNTupleInspector.Create(ntupleName, fileName)
    desc = inspector.GetDescriptor()
    result = {}
    for cid in range(desc.GetNPhysicalColumns()):
        col = inspector.GetColumnInspector(cid).GetDescriptor()
        field = desc.GetQualifiedFieldName(col.GetFieldId())
        if field.startswith(fieldPrefix):
            result[f"{field}-{col.GetIndex()}"] = names.get(int(col.GetType()), str(int(col.GetType())))
    return result


def main():
    outputFile = f"unsplit-{STREAM}.pool.root"
    flags = initConfigFlags()
    flags.Input.Files = defaultTestFiles.AOD_RUN3_MC
    flags.Exec.MaxEvents = 5
    flags.addFlag(f"Output.{STREAM}FileName", outputFile)

    # TTree output: no attribute (configuration only)
    treeFlags = flags.clone()
    treeFlags.Output.DefaultContainerType = "ROOTTREE"
    treeFlags.lock()
    treeAcc = OutputStreamCfg(treeFlags, STREAM, ItemList=ITEMS, RNTupleUnsplitFields=[UNSPLIT_FIELD])
    attrs = unsplitAttributes(treeAcc, outputFile)
    treeAcc.wasMerged()
    assert not attrs, f"unsplit attribute set for TTree output: {attrs}"
    print("OK: no unsplit attribute for TTree output")

    # RNTuple output: attribute set and applied on disk
    flags.Output.DefaultContainerType = "ROOTRNTUPLE"
    flags.lock()
    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    acc = MainServicesCfg(flags)
    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    acc.merge(PoolReadCfg(flags))
    acc.merge(OutputStreamCfg(flags, STREAM, ItemList=ITEMS, RNTupleUnsplitFields=[UNSPLIT_FIELD]))
    attrs = unsplitAttributes(acc, outputFile)
    assert len(attrs) == 1 and UNSPLIT_FIELD in attrs[0], f"unsplit attribute not set as expected: {attrs}"
    print(f"OK: unsplit attribute set: {attrs[0]}")

    if acc.run().isFailure():
        sys.exit(1)

    # Value columns of the listed field are not byte-split (offset columns of collections
    # keep their split index encoding); other fields stay split
    values = {k: t for k, t in columnTypes(outputFile, "EventData", UNSPLIT_FIELD).items() if "Index" not in t}
    assert values, f"no value columns found for {UNSPLIT_FIELD}"
    wrong = {k: t for k, t in values.items() if t.startswith("Split")}
    assert not wrong, f"columns of {UNSPLIT_FIELD} are still byte-split: {wrong}"
    print(f"OK: {len(values)} value columns of {UNSPLIT_FIELD} are unsplit")

    split = columnTypes(outputFile, "EventData", SPLIT_FIELD)
    assert split and all(t.startswith("Split") for t in split.values()), \
        f"{SPLIT_FIELD} is expected to keep split encoding: {split}"
    print(f"OK: {SPLIT_FIELD} keeps split encoding: {split}")


if __name__ == "__main__":
    main()
