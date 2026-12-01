# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator, ConfigurationError
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import Format, ProductionStep
from AthenaCommon.Logging import logging

def outputStreamName(streamName):
   return f"Stream{streamName}"


def _rntupleUnsplitFieldsFromFile(fileName, msg):
   """Return the top-level RNTuple fields of the event data in fileName whose numeric
   columns are stored without byte splitting (empty list if not RNTuple or unreadable)."""
   try:
      import ROOT
      T = ROOT.ENTupleColumnType
      unsplitTypes = {int(t) for t in (T.kReal64, T.kReal32, T.kInt64, T.kUInt64, T.kInt32, T.kUInt32, T.kInt16, T.kUInt16)}
      from PyUtils.PoolFile import PoolOpts, isRNTuple
      with ROOT.TFile.Open(fileName) as tfile:
         anchor = tfile.Get(PoolOpts.RNTupleNames.EventData)
         if not isRNTuple(anchor):
            return []
         reader = ROOT.RNTupleReader.Open(anchor)
         desc = reader.GetDescriptor()
         fields = set()
         for columnId in range(desc.GetNPhysicalColumns()):
            column = desc.GetColumnDescriptor(columnId)
            if int(column.GetType()) in unsplitTypes:
               fields.add(desc.GetQualifiedFieldName(column.GetFieldId()).split(".")[0])
         return sorted(fields)
   except Exception as e:
      msg.warning("Could not read the RNTuple column encoding of %s: %s", fileName, e)
      return []


def OutputStreamCfg(
    flags,
    streamName,
    ItemList=None,
    MetadataItemList=None,
    disableEventTag=False,
    trigNavThinningSvc=None,
    takeItemsFromInput=False,
    extendProvenanceRecord=True,
    keepProvenanceTagsRegEx=None,
    AcceptAlgs=None,
    HelperTools=None,
    CompressionListHigh=None,
    CompressionListLow=None,
    RNTupleUnsplitFields=None,
):
   """Configure an output stream for writing data to POOL files.

   Args:
       flags: Configuration flags object
       streamName: Name of the output stream (e.g., 'ESD', 'AOD', 'DAOD_PHYS')
       ItemList: List of data objects to write to the stream
       MetadataItemList: List of metadata objects to write
       disableEventTag: If True, disable event tagging
       trigNavThinningSvc: Trigger navigation thinning service
       takeItemsFromInput: If True, take items from input file
       extendProvenanceRecord: If True, extend provenance record with processing tags
       keepProvenanceTagsRegEx: RegEx string to match processing tags in the Event provenance.
                               Only matching tags will be copied to the new DataHeader.
                               Empty string rejects all tags. Direct provenance is not affected
                               (see extendProvenanceRecord).
       AcceptAlgs: List of algorithms that must accept the event for it to be written
       HelperTools: List of helper tools to attach to the stream
       CompressionListHigh: Aux container entries whose floats are stored with a truncated
                           mantissa, keeping CompressionBitsHigh bits (7 by default).
       CompressionListLow: Aux container entries whose floats are stored with a truncated
                           mantissa, keeping CompressionBitsLow bits (15 by default).
       RNTupleUnsplitFields: RNTuple fields written without byte splitting (lossless; values are
                           unchanged, only the column encoding differs). Entries are matched as
                           substrings of the RNTuple field name, e.g. 'xTrigDecisionAux:'.
                           Only used for RNTuple output, set by the stream that owns the file.
                           If not given and takeItemsFromInput is set (e.g. merging), the fields
                           stored unsplit in the first input file are used. An entry for the stream
                           in flags.Output.RNTupleUnsplitFields overrides both.


   Returns:
       ComponentAccumulator: Configured output stream and associated services
   """
   # Handle mutable default arguments
   if ItemList is None:
      ItemList = []
   if MetadataItemList is None:
      MetadataItemList = []
   if AcceptAlgs is None:
      AcceptAlgs = []
   if HelperTools is None:
      HelperTools = []
   if CompressionListHigh is None:
      CompressionListHigh = []
   if CompressionListLow is None:
      CompressionListLow = []
   if RNTupleUnsplitFields is None:
      RNTupleUnsplitFields = []

   eventInfoKey = "EventInfo"
   if flags.Common.ProductionStep in [ProductionStep.PileUpPresampling, ProductionStep.PileUpPretracking, ProductionStep.MinbiasPreprocessing]:
      eventInfoKey = f"{flags.Overlay.BkgPrefix}EventInfo"

   msg = logging.getLogger("OutputStreamCfg")
   flagName = f"Output.{streamName}FileName"
   if flags.hasFlag(flagName):
      fileName = flags[flagName]
   else:
      fileName = f"my{streamName}.pool.root"
      msg.info("No file name predefined for stream %s. Using %s", streamName, fileName)

   if fileName in flags.Input.Files:
      raise ConfigurationError("Same name for input and output file %s" % fileName)

   result = ComponentAccumulator(sequence = CompFactory.AthSequencer("AthOutSeq", StopOverride=True))

   # Set up AthenaPoolCnvSvc through PoolWriteCfg
   from AthenaPoolCnvSvc.PoolWriteConfig import PoolWriteCfg
   result.merge(PoolWriteCfg(flags))

   # define athena output stream
   writingTool = CompFactory.AthenaOutputStreamTool(
      f"{outputStreamName(streamName)}Tool",
      DataHeaderKey=outputStreamName(streamName),
      TopLevelContainerName="",
      SubLevelBranchName="<type>/<key>",
      ConversionService="AthenaPoolSharedIOCnvSvc" if flags.MP.UseSharedReader or flags.MP.UseSharedWriter else "AthenaPoolCnvSvc",
   )

   # If we're running in augmentation mode, configure the writing tool accordingly
   parentStream = f"Output.{streamName}ParentStream"
   childStream = f"Output.{streamName}ChildStream"
   if flags.hasFlag(childStream):
      writingTool.SaveDecisions = True
   elif flags.hasFlag(parentStream):
      disableEventTag = True
      writingTool.OutputCollection = f"POOLContainer_{streamName}"
      writingTool.PoolContainerPrefix = f"CollectionTree_{streamName}"
      writingTool.MetaDataOutputCollection = f"MetaDataHdr_{streamName}"
      writingTool.MetaDataPoolContainerPrefix = f"MetaData_{streamName}"
      msg.info("Stream %s running in augmentation mode with %s as parent", streamName, flags[parentStream])

   # RNTuple fields to be written without byte splitting: a file-level attribute,
   # so only the stream owning the file sets it. When copying items from the input
   # (e.g. merging), keep the encoding of the input file unless given explicitly.
   unsplitOverride = flags.Output.RNTupleUnsplitFields
   if isinstance(unsplitOverride, dict) and streamName in unsplitOverride:
      RNTupleUnsplitFields = list(unsplitOverride[streamName] or [])
      msg.info("Stream %s uses the unsplit RNTuple fields from flags.Output.RNTupleUnsplitFields: %s", streamName, RNTupleUnsplitFields)
   elif (takeItemsFromInput and not RNTupleUnsplitFields and "RNTUPLE" in flags.Output.DefaultContainerType
         and not flags.hasFlag(parentStream) and flags.Input.Format is Format.POOL and flags.Input.Files):
      RNTupleUnsplitFields = _rntupleUnsplitFieldsFromFile(flags.Input.Files[0], msg)
      if RNTupleUnsplitFields:
         msg.info("Stream %s keeps the unsplit RNTuple fields of the input: %s", streamName, RNTupleUnsplitFields)
   if RNTupleUnsplitFields and "RNTUPLE" in flags.Output.DefaultContainerType:
      if flags.hasFlag(parentStream):
         msg.warning("Stream %s is an augmentation, RNTupleUnsplitFields is ignored", streamName)
      else:
         from AthenaPoolCnvSvc import PoolAttributeHelper as pah
         cnvSvc = CompFactory.AthenaPoolSharedIOCnvSvc if flags.MP.UseSharedReader or flags.MP.UseSharedWriter else CompFactory.AthenaPoolCnvSvc
         result.addService(cnvSvc(PoolAttributes=[pah.setUnsplitFieldList(fileName, ",".join(RNTupleUnsplitFields))]))

   # In DAOD production the EventInfo is prepared specially by the SlimmingHelper to ensure it is written in AuxDyn form
   # So for derivations the ItemList from the SlimmingHelper alone is used without the extra EventInfo items
   finalItemList = []
   if any(name in streamName for name in {"DAOD_", "D2AOD_"}):
      finalItemList = ItemList
   else:
      finalItemList = [f"xAOD::EventInfo#{eventInfoKey}", f"xAOD::EventAuxInfo#{eventInfoKey}Aux."] + ItemList 

   outputStream = CompFactory.AthenaOutputStream(
      outputStreamName(streamName),
      StreamName=outputStreamName(streamName),
      WritingTool=writingTool,
      ItemList=finalItemList,
      MetadataItemList=MetadataItemList,
      OutputFile=fileName,
      HelperTools=HelperTools,
   )
   if takeItemsFromInput:
      # Avoid explicitly setting the property unless we want to set it
      # to True (default in C++ is False). This avoids CA merge
      # conflicts.
      outputStream.TakeItemsFromInput = True
   if not extendProvenanceRecord:
       # Treat this similar to takeItemsFromInput
       # (C++ default in this case is True)
       outputStream.ExtendProvenanceRecord = False
   if keepProvenanceTagsRegEx is not None:
      # C++ defaults to '.*' which means all. Overwrite only on request.
      outputStream.KeepProvenanceTagsRegEx = keepProvenanceTagsRegEx
   outputStream.AcceptAlgs += AcceptAlgs
   if CompressionListHigh:
      outputStream.CompressionListHigh += CompressionListHigh
   if CompressionListLow:
      outputStream.CompressionListLow += CompressionListLow
   outputStream.ExtraOutputs.add(("DataHeader", f"StoreGateSvc+{outputStreamName(streamName)}"))
   if flags.Scheduler.CheckOutputUsage and flags.Concurrency.NumThreads > 0:
      outputStream.ExtraInputs = {tuple(l.split('#')) for l in finalItemList if '*' not in l and 'Aux' not in l}
      # Ignore dependencies
      from AthenaConfiguration.MainServicesConfig import OutputUsageIgnoreCfg
      result.merge(OutputUsageIgnoreCfg(flags, outputStream.name))

   result.addService(CompFactory.StoreGateSvc("MetaDataStore"))
   outputStream.MetadataStore = result.getService("MetaDataStore")

   # Support for MT thinning.
   thinningCacheTool = CompFactory.Athena.ThinningCacheTool(f"ThinningCacheTool_Stream{streamName}",
                                                            StreamName=outputStreamName(streamName))
   if trigNavThinningSvc is not None:
      thinningCacheTool.TrigNavigationThinningSvc = trigNavThinningSvc
   outputStream.HelperTools.append(thinningCacheTool)

   # Event Tag
   if not disableEventTag:
      key = "SimpleTag"
      outputStream.WritingTool.AttributeListKey=key

      propagateInputAttributeList = False
      if "AthenaAttributeList#Input" in flags.Input.TypedCollections:
         from SGComps.SGInputLoaderConfig import SGInputLoaderCfg
         result.merge(SGInputLoaderCfg(flags, ["AthenaAttributeList#Input"]))
         propagateInputAttributeList = True

      # build eventinfo attribute list
      tagBuilder = CompFactory.EventInfoTagBuilder(AttributeList=key,
                                                   Tool=CompFactory.EventInfoAttListTool(),
                                                   EventInfoKey=eventInfoKey,
                                                   PropagateInput=propagateInputAttributeList)
      result.addEventAlgo(tagBuilder)

   # For xAOD output
   if "AOD" in streamName:
      outputStream.WritingTool.SubLevelBranchName = "<key>"

   result.addEventAlgo(outputStream, domain='IO')
   return result


def addToESD(flags, itemOrList, **kwargs):
   """
   Adds items to ESD stream

   The argument can be either list of items or just one item
   if further customisations are needed for output stream they can be passed via kwargs

   returns CA to be merged i.e.: result.merge(addToESD(flags, "xAOD::CoolObject"))
   """
   if not flags.Output.doWriteESD:
      return ComponentAccumulator()
   items = [itemOrList] if isinstance(itemOrList, str) else itemOrList
   return OutputStreamCfg(flags, "ESD", ItemList=items, **kwargs)


def addToAOD(flags, itemOrList, **kwargs):
   """
   Adds items to AOD stream

   @see add addToESD
   """
   if not flags.Output.doWriteAOD:
      return ComponentAccumulator()
   items = [itemOrList] if isinstance(itemOrList, str) else itemOrList
   return OutputStreamCfg(flags, "AOD", ItemList=items, **kwargs)

def addToMetaData(flags, streamName, itemOrList, AcceptAlgs=[], HelperTools=[], **kwargs):
   """
   Adds Metadata items to the stream named streamName

   Similar to addToESD/AOD, itemOrList can be either a list of items or just one time
   The additional arguments, AcceptAlgs and HelperTools, are passed to the underlying stream
   The former is needed when there are special kernels, e.g., simulation/derivation
   The latter is needed primarily for the propagation of the FileMetaData tool

   Returns CA to be merged
   """
   flagName = f"Output.doWrite{streamName}"
   if not flags.hasFlag(flagName):
       return ComponentAccumulator()
   items = [itemOrList] if isinstance(itemOrList, str) else itemOrList
   return OutputStreamCfg(flags, streamName, MetadataItemList=items,
                          AcceptAlgs=AcceptAlgs, HelperTools=HelperTools, **kwargs)
