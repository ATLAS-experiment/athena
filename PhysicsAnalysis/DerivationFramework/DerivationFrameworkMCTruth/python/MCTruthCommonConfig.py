# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# MCTruthCommonConfig
# Contains the configuration for the common truth containers/decorations used in analysis DAODs
# including PHYS(LITE)

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import TruthDecayCollectionMakerCfg


def DFCommonTruthCharmAugmentationCfg(flags, name="PhysCommonTruthCharm", **kwargs):
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import DFCommonTruthCharmToolCfg
    tool = acc.getPrimaryAndMerge(DFCommonTruthCharmToolCfg(flags, name=f'{name}Tool', **kwargs))
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(name = f'{name}Kernel', AugmentationTools=[tool]))
    return acc


def TruthMetaDataWriterCfg(flags, name):
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    theTruthMetaDataWriter = acc.addPublicTool(CompFactory.DerivationFramework.TruthMetaDataWriter(name))
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(f"{name}Kernel", AugmentationTools=[theTruthMetaDataWriter]))
    return acc


def HepMCtoXAODTruthCfg(flags):
    """Conversion of HepMC to xAOD truth"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Only run for MC input
    if flags.Input.isMC is False and flags.Overlay.DataOverlay is False:
        raise RuntimeError("Common MC truth building requested for non-MC input")

    # Local steering flag to identify EVNT input
    # Commented because the block it is needed for isn't working (TruthMetaData)
    isEVNT = False

    # Ensure EventInfoCnvAlg is scheduled
    if "EventInfo#McEventInfo" in flags.Input.TypedCollections and "xAOD::EventInfo#EventInfo" not in flags.Input.TypedCollections:
        from xAODEventInfoCnv.xAODEventInfoCnvConfig import EventInfoCnvAlgCfg
        acc.merge(EventInfoCnvAlgCfg(flags, inputKey="McEventInfo", outputKey="Input_EventInfo", disableBeamSpot=True))

        from xAODEventInfoCnv.xAODEventInfoCnvConfig import EventInfoUpdateFromContextAlgCfg
        acc.merge(EventInfoUpdateFromContextAlgCfg(flags, disableBeamSpot=True))

    # Build truth collection if input is HepMC. Must be scheduled first to allow slimming.
    # Input file is event generator output (EVNT)
    from xAODTruthCnv.xAODTruthCnvConfig import GEN_EVNT2xAODCfg
    if "McEventCollection#GEN_EVENT" in flags.Input.TypedCollections:
        acc.merge(GEN_EVNT2xAODCfg(flags, name="GEN_EVNT2xAOD", AODContainerName="GEN_EVENT"))
        isEVNT = True
    # Input file is simulation output (HITS)
    elif "McEventCollection#TruthEvent" in flags.Input.TypedCollections:
        acc.merge(GEN_EVNT2xAODCfg(flags, name="GEN_EVNT2xAOD", AODContainerName="TruthEvent"))
        # This is not really EVNT, but we do need to treat it like EVNT for Metadata
        isEVNT = True
    # Input file already has xAOD truth. Don't do anything.
    elif "xAOD::TruthEventContainer#TruthEvents" in flags.Input.TypedCollections:
        pass
    else:
        raise RuntimeError("No recognised HepMC truth information found in the input")

    # If it isn't available, make a truth meta data object (will hold MC Event Weights)
    if "TruthMetaDataContainer#TruthMetaData" not in flags.Input.TypedCollections and not isEVNT:
        # If we are going to be making the truth collection (isEVNT) then this will be made elsewhere
        acc.merge(TruthMetaDataWriterCfg(flags, name='DFCommonTruthMetaDataWriter'))

    return acc


# Helper for adding truth jet collections via new jet config
def AddTruthJetsCfg(flags):

    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from JetRecConfig.StandardSmallRJets import AntiKt4Truth, AntiKt4TruthWZ, AntiKt4TruthDressedWZ, AntiKtVRTruthCharged
    from JetRecConfig.StandardLargeRJets import AntiKt10TruthSoftDrop
    from JetRecConfig.JetRecConfig import JetRecCfg

    inputCollections = set(flags.Input.Collections)
    jetList = [AntiKt4Truth, AntiKt4TruthWZ, AntiKt4TruthDressedWZ, AntiKtVRTruthCharged,
               AntiKt10TruthSoftDrop]

    for jd in jetList:
        # Encode the expected name to match the bytes in inputCollections.
        expectedName = jd.fullname().encode("utf-8")
        if expectedName in inputCollections:
            continue
        acc.merge(JetRecCfg(flags, jd))
    return acc

# Helper for scheduling the truth MET collection


def AddTruthMETCfg(flags):

    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Only do this if the truth MET is not present
    # This should handle EVNT correctly without an explicit check
    if ("MissingETContainer#MET_Truth") not in flags.Input.TypedCollections:
        from METReconstruction.METTruth_Cfg import METTruth_Cfg
        acc.merge(METTruth_Cfg(flags))

    return acc


def TruthClassificationAugmentationsCfg(flags, **kwargs):

    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import DFCommonTruthClassificationToolCfg
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(name="MCTruthClassificationKernel",
                                                                        AugmentationTools=[acc.addPublicTool(acc.popToolsAndMerge(DFCommonTruthClassificationToolCfg(flags)))]))

    return acc


def PreJetMCTruthAugmentationsCfg(flags, **kwargs):

    acc = TruthClassificationAugmentationsCfg(flags)
    acc.flagPerfmonDomain('Truth')
    augmentationToolsList = []

    # These augmentations do *not* require truth jets at all
    # If requested, add a decoration to photons that were used in the dressing

    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import (DFCommonTruthElectronDressingToolCfg,
                                                                       DFCommonTruthMuonDressingToolCfg, DFCommonTruthMuonToolCfg, DFCommonTruthElectronToolCfg, DFCommonTruthLightToolCfg,
                                                                       DFCommonTruthPhotonToolSimCfg, DFCommonTruthNeutrinoToolCfg, DFCommonTruthBottomToolCfg, DFCommonTruthTopToolCfg,
                                                                       DFCommonTruthBosonToolCfg, DFCommonTruthBSMToolCfg, DFCommonTruthForwardProtonToolCfg, DFCommonTruthElectronIsolationTool1Cfg,
                                                                       DFCommonTruthElectronIsolationTool2Cfg, DFCommonTruthMuonIsolationTool1Cfg, DFCommonTruthMuonIsolationTool2Cfg,
                                                                       DFCommonTruthPhotonIsolationTool1Cfg, DFCommonTruthPhotonIsolationTool2Cfg, DFCommonTruthPhotonIsolationTool3Cfg)

    # schedule the special truth building tools and add them to a common augmentation; note taus are handled separately below
    for item in [DFCommonTruthMuonToolCfg, DFCommonTruthElectronToolCfg, DFCommonTruthLightToolCfg,
                 DFCommonTruthPhotonToolSimCfg, DFCommonTruthNeutrinoToolCfg, DFCommonTruthBottomToolCfg, DFCommonTruthTopToolCfg,
                 DFCommonTruthBosonToolCfg, DFCommonTruthBSMToolCfg, DFCommonTruthElectronIsolationTool1Cfg,
                 DFCommonTruthElectronIsolationTool2Cfg, DFCommonTruthMuonIsolationTool1Cfg, DFCommonTruthMuonIsolationTool2Cfg,
                 DFCommonTruthPhotonIsolationTool1Cfg, DFCommonTruthPhotonIsolationTool2Cfg, DFCommonTruthPhotonIsolationTool3Cfg]:
        augmentationToolsList.append(acc.getPrimaryAndMerge(item(flags)))
    augmentationToolsList.append(acc.getPrimaryAndMerge(DFCommonTruthForwardProtonToolCfg(flags)))

    # The truth collection makers copy all the aux variables of the selected TruthParticles,
    # including the decorations present at that moment. The dressing tools decorate
    # TruthParticles (decorationDressing), so the collections built before the dressing do
    # not have the dressing decorations: make the dressing depend on all the collections
    # built here, so that in MT the content of the collections does not depend on the
    # scheduling (same order as in serial). The electron and muon dressing need anyway
    # TruthElectrons/TruthMuons in input.
    collectionKeys = set()
    for tool in augmentationToolsList:
        try:
            key = tool.OutputCollectionName
        except AttributeError:
            continue
        if key:
            collectionKeys.add(('xAOD::TruthParticleContainer', 'StoreGateSvc+' + str(key)))

    dressingToolsList = []
    if 'decorationDressing' in kwargs:
        dressingToolsList.append(acc.getPrimaryAndMerge(DFCommonTruthElectronDressingToolCfg(flags, decorationName=kwargs['decorationDressing'])))
        dressingToolsList.append(acc.getPrimaryAndMerge(DFCommonTruthMuonDressingToolCfg(flags, decorationName=kwargs['decorationDressing'])))

    for i, tool in enumerate(augmentationToolsList + dressingToolsList):
        algKwargs = {'ExtraInputs': collectionKeys} if i >= len(augmentationToolsList) else {}
        acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(name="MCTruthCommonPreJetKernelNo{num}".format(num=i + 1), AugmentationTools=[tool], **algKwargs))

    return acc


def PostJetMCTruthAugmentationsCfg(flags, **kwargs):

    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Tau collections are built separately
    # truth tau matching needs truth jets, truth electrons and truth muons
    from DerivationFrameworkTau.TauTruthCommonConfig import TauTruthToolsCfg
    acc.merge(TauTruthToolsCfg(flags))
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import DFCommonTruthTauDressingToolCfg
    augmentationToolsList = [acc.getPrimaryAndMerge(DFCommonTruthTauDressingToolCfg(flags))]

    # Save the post-shower HT and MET filter values that will make combining filtered samples easier (adds to the EventInfo)
    from DerivationFrameworkMCTruth.GenFilterToolConfig import GenFilterToolCfg
    # schedule the special truth building tools and add them to a common augmentation; note taus are handled separately below
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import DFCommonTruthDressedWZQGLabelToolCfg
    augmentationToolsList += [acc.addPublicTool(acc.popToolsAndMerge(GenFilterToolCfg(flags))),
                              acc.getPrimaryAndMerge(DFCommonTruthDressedWZQGLabelToolCfg(flags))]

    # SUSY signal decorations
    from DerivationFrameworkSUSY.DecorateSUSYProcessConfig import IsSUSYSignalRun3
    if IsSUSYSignalRun3(flags):
        from DerivationFrameworkSUSY.DecorateSUSYProcessConfig import SUSYSignalTaggerCfg
        augmentationToolsList += [acc.getPrimaryAndMerge(SUSYSignalTaggerCfg(flags, 'MCTruthCommon'))]

    CommonAugmentation = CompFactory.DerivationFramework.CommonAugmentation
    for i, tool in enumerate(augmentationToolsList):
        acc.addEventAlgo(CommonAugmentation(name="MCTruthCommonPostJetKernelNo{num}".format(num=i + 1),
                                            AugmentationTools=[tool]))

    # add SoW of individual SUSY final states, relies on augmentation from DecorateSUSYProcess()
    if IsSUSYSignalRun3(flags):
        from DerivationFrameworkSUSY.SUSYWeightMetadataConfig import AddSUSYWeightsCfg
        acc.merge(AddSUSYWeightsCfg(flags))

    return acc


# Standard truth content (truth collections, truth jets and MET, navigation)
def AddStandardTruthContentsCfg(flags,
                                decorationDressing='dressedPhoton',
                                includeTausInDressingPhotonRemoval=False,
                                navInputCollections=["TruthElectrons", "TruthMuons", "TruthPhotons", "TruthTaus", "TruthNeutrinos", "TruthBSM", "TruthBottom", "TruthTop", "TruthBoson"],
                                prefix=''):

    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Schedule HepMC->xAOD truth conversion
    acc.merge(HepMCtoXAODTruthCfg(flags))

    # Local flag
    isEVNT = False
    if "McEventCollection#GEN_EVENT" in flags.Input.TypedCollections:
        isEVNT = True
    # Tools that must come before jets
    acc.merge(PreJetMCTruthAugmentationsCfg(flags, decorationDressing=decorationDressing))
    # Jets and MET
    acc.merge(AddTruthJetsCfg(flags))
    acc.merge(AddTruthMETCfg(flags))
    # Tools that must come after jets
    acc.merge(PostJetMCTruthAugmentationsCfg(flags))
    # Should photons that are dressed onto taus also be removed from truth jets?
    if includeTausInDressingPhotonRemoval:
        acc.getPublicTool("DFCommonTruthTauDressingTool").decorationName = decorationDressing + "_tau"

    # Add back the navigation contect for the collections we want
    acc.merge(AddTruthCollectionNavigationDecorationsCfg(flags, navInputCollections, prefix=prefix))
    # Separate navigation for the light partons, linking their beforeFSR and afterFSR copies
    acc.merge(AddTruthCollectionNavigationDecorationsCfg(flags, ["TruthLight"], prefix=prefix+"TruthLight"))
    # Some more additions for standard TRUTH3
    acc.merge(AddBosonsAndDownstreamParticlesCfg(flags))
    if isEVNT:
        acc.merge(AddLargeRJetD2Cfg(flags))
    # Special collection for BSM particles
    acc.merge(AddBSMAndDownstreamParticlesCfg(flags))
    # Special collection for Born leptons
    acc.merge(AddBornLeptonCollectionCfg(flags))
    # Energy density for isolation corrections
    if isEVNT:
        acc.merge(AddTruthEnergyDensityCfg(flags))

    return acc


def AddParentAndDownstreamParticlesCfg(flags,
                                       generations=1,
                                       parents=[6],
                                       prefix='TopQuark',
                                       collection_prefix=None,
                                       rejectHadronChildren=False):
    """Configure tools for adding immediate parents and descendants"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    collection_name = collection_prefix + 'WithDecay' if collection_prefix is not None else 'Truth' + prefix + 'WithDecay'
    # Set up a tool to keep the W/Z/H bosons and all downstream particles
    collection_maker = acc.getPrimaryAndMerge(TruthDecayCollectionMakerCfg(flags,
                                                                           name='DFCommon' + prefix + 'AndDecaysTool',
                                                                           NewParticleKey=collection_name + 'Particles',
                                                                           NewVertexKey=collection_name + 'Vertices',
                                                                           PDGIDsToKeep=parents,
                                                                           Generations=generations,
                                                                           RejectHadronChildren=rejectHadronChildren))
    CommonAugmentation = CompFactory.DerivationFramework.CommonAugmentation
    kernel_name = 'MCTruthCommon' + prefix + 'AndDecaysKernel'
    acc.addEventAlgo(CommonAugmentation(kernel_name, AugmentationTools=[collection_maker]))
    return acc

# Next two don't seem to be used for anything...
# Add taus and their downstream particles (immediate and further decay products) in a special collection
# def addTausAndDownstreamParticles(kernel=None, generations=1):
#    return addParentAndDownstreamParticles(kernel=kernel,
#                                    generations=generations,
#                                    parents=[15],
#                                    prefix='Tau')
#
# Add W bosons and their downstream particles
# def addWbosonsAndDownstreamParticles(kernel=None, generations=1,
#                                     rejectHadronChildren=False):
#    return addParentAndDownstreamParticles(kernel=kernel,
#                                           generations=generations,
#                                           parents=[24],
#                                           prefix='Wboson',
#                                           rejectHadronChildren=rejectHadronChildren)

# Add W/Z/H bosons and their downstream particles (notice "boson" here does not include photons and gluons)


def AddBosonsAndDownstreamParticlesCfg(flags,
                                       generations=1,
                                       rejectHadronChildren=False):
    """Add bosons and downstream particles (not photons/gluons)"""
    return AddParentAndDownstreamParticlesCfg(flags,
                                              generations=generations,
                                              parents=[23, 24, 25],
                                              prefix='Bosons',
                                              rejectHadronChildren=rejectHadronChildren)

# Add top quark and their downstream particles


def AddTopQuarkAndDownstreamParticlesCfg(flags,
                                         generations=1,
                                         rejectHadronChildren=False):
    """Add top quarks and downstream particles"""
    return AddParentAndDownstreamParticlesCfg(flags,
                                              generations=generations,
                                              parents=[6],
                                              prefix='TopQuark',
                                              rejectHadronChildren=rejectHadronChildren)


def AddTauAndDownstreamParticlesCfg(flags,
                                    generations=-1,
                                    rejectHadronChildren=False):
    """Add tau and downstream particles"""
    return AddParentAndDownstreamParticlesCfg(flags,
                                              generations=generations,
                                              parents=[15],
                                              prefix='Taus',
                                              rejectHadronChildren=rejectHadronChildren)

# Following commented methods don't seem to be used for anything...

# def addBottomQuarkAndDownstreamParticles(kernel=None, generations=1, rejectHadronChildren=False):
#   return addParentAndDownstreamParticles(kernel=kernel,
#                                          generations=generations,
#                                          parents=[5],
#                                          prefix='BottomQuark',
#                                          rejectHadronChildren=rejectHadronChildren)
#
#
# Add electrons, photons, and their downstream particles in a special collection
# def addEgammaAndDownstreamParticles(kernel=None, generations=1):
#    return addParentAndDownstreamParticles(kernel=kernel,
#                                           generations=generations,
#                                           parents=[11,22],
#                                           prefix='Egamma')
#

# Add b/c-hadrons and their downstream particles (immediate and further decay products) in a special collection


def AddHFAndDownstreamParticlesCfg(flags, **kwargs):
    """Add b/c-hadrons and their downstream particles"""
    kwargs.setdefault("addB", True)
    kwargs.setdefault("addC", True)
    kwargs.setdefault("generations", -1)
    kwargs.setdefault("prefix", '')
    acc = TruthClassificationAugmentationsCfg(flags)
    # Set up a tool to keep b- and c-quarks and all downstream particles
    collection_name = kwargs['prefix'] + "TruthHFWithDecay"
    DFCommonHFAndDecaysTool = acc.getPrimaryAndMerge(TruthDecayCollectionMakerCfg(
        flags,
        name=kwargs['prefix'] + "DFCommonHFAndDecaysTool",
        NewParticleKey=collection_name + 'Particles',
        NewVertexKey=collection_name + 'Vertices',
        KeepBHadrons=kwargs['addB'],
        KeepCHadrons=kwargs['addC'],
        Generations=kwargs['generations']))
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(
        kwargs['prefix'] + "MCTruthCommonHFAndDecaysKernel",
        AugmentationTools=[DFCommonHFAndDecaysTool]))
    return acc


# Truth collections with navigation decorations in DAOD_PHYS
PhysTruthNavigationCollections = ["TruthElectrons",
                                  "TruthMuons",
                                  "TruthPhotons",
                                  "TruthTaus",
                                  "TruthNeutrinos",
                                  "TruthBSM",
                                  "TruthBottom",
                                  "TruthTop",
                                  "TruthBoson",
                                  "TruthCharm",
                                  "TruthHFWithDecayParticles"]

# Expects xAOD truth: on EVNT input, schedule HepMCtoXAODTruthCfg before it


def AddPhysTruthContentsCfg(flags):
    """Truth augmentations of DAOD_PHYS that need only the truth record"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    acc.merge(TruthClassificationAugmentationsCfg(flags))
    acc.merge(DFCommonTruthCharmAugmentationCfg(flags))
    acc.merge(AddHFAndDownstreamParticlesCfg(flags))
    acc.merge(AddStandardTruthContentsCfg(flags, navInputCollections=PhysTruthNavigationCollections))
    acc.merge(AddPVCollectionCfg(flags))
    return acc


def AddPhysTruthExtrasCfg(flags):
    """Truth content that DAOD_PHYS adds to AddPhysTruthContentsCfg: HF classification,
    Higgs truth categories, tau decay collections"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from DerivationFrameworkMCTruth.HFClassificationCommonConfig import HFClassificationCommonCfg
    acc.merge(HFClassificationCommonCfg(flags))
    from DerivationFrameworkHiggs.TruthCategoriesConfig import TruthCategoriesDecoratorCfg
    acc.merge(TruthCategoriesDecoratorCfg(flags))
    acc.merge(AddTauAndDownstreamParticlesCfg(flags))
    return acc


def AddTruthDerivationContentsCfg(flags):
    """Truth content of DAOD_PHYS for the truth derivations (TRUTH1, TRUTH3)"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # The HepMC->xAOD conversion must run before the truth augmentations
    # (merged again in AddStandardTruthContentsCfg, it is scheduled once)
    acc.merge(HepMCtoXAODTruthCfg(flags))
    acc.merge(AddPhysTruthContentsCfg(flags))
    acc.merge(AddPhysTruthExtrasCfg(flags))
    return acc

# Add a one-vertex-per event "primary vertex" container


def AddPVCollectionCfg(flags, name="DFCommonTruthPVColl"):
    """Add a one-vertex-per event "primary vertex" container"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Set up a tool to keep the primary vertices
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import TruthPVCollectionMakerCfg
    tool = acc.getPrimaryAndMerge(
        TruthPVCollectionMakerCfg(flags, name=f'{name}Tool', NewCollectionName="TruthPrimaryVertices")
    )
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(name=f'{name}Kernel', AugmentationTools=[tool]))
    return acc


# Add navigation decorations on the truth collections
def AddTruthCollectionNavigationDecorationsCfg(flags, TruthCollections=[], prefix=''):
    """Tool to add navigation decorations on the truth collections"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    if len(TruthCollections) > 0:
        # Set up a tool to add the navigation decorations
        from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import TruthNavigationDecoratorCfg
        tool = acc.getPrimaryAndMerge(TruthNavigationDecoratorCfg(flags,
                                                                  name=prefix + 'DFCommonTruthNavigationDecorator',
                                                                  InputCollections=TruthCollections))
        acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(prefix + "MCTruthNavigationDecoratorKernel",
                                                                            AugmentationTools=[tool]))
    return acc


# Add BSM particles and their downstream particles (immediate and further decay products) in a special collection
def AddBSMAndDownstreamParticlesCfg(flags, generations=-1):
    """Add BSM particles and their downstream particles in a special collection"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Set up a tool to keep the taus and all downstream particles
    collection_name = "TruthBSMWithDecay"
    DFCommonBSMAndDecaysTool = acc.getPrimaryAndMerge(TruthDecayCollectionMakerCfg(flags,
                                                                                   name="DFCommonBSMAndDecaysTool",
                                                                                   NewParticleKey=collection_name + 'Particles',
                                                                                   NewVertexKey=collection_name + 'Vertices',
                                                                                   KeepBSM=True,
                                                                                   Generations=generations))
    CommonAugmentation = CompFactory.DerivationFramework.CommonAugmentation
    acc.addEventAlgo(CommonAugmentation(name="MCTruthCommonBSMAndDecaysKernel",
                                        AugmentationTools=[DFCommonBSMAndDecaysTool]))
    return acc


# Add a mini-collection for the born leptons
def AddBornLeptonCollectionCfg(flags):
    """Add born leptons as a mini collection"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Set up a tool to keep the taus and all downstream particles
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import TruthBornLeptonCollectionMakerCfg
    DFCommonBornLeptonCollTool = acc.getPrimaryAndMerge(TruthBornLeptonCollectionMakerCfg(flags,
                                                                                          name="DFCommonBornLeptonCollTool",
                                                                                          NewCollectionName="BornLeptons"))
    CommonAugmentation = CompFactory.DerivationFramework.CommonAugmentation
    acc.addEventAlgo(CommonAugmentation("MCTruthCommonBornLeptonsKernel", AugmentationTools=[DFCommonBornLeptonCollTool]))
    return acc


def AddLargeRJetD2Cfg(flags):
    """Add large-R jet D2 variable"""
    # Extra classifier for D2 variable
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import TruthD2DecoratorCfg
    theTruthD2Decorator = acc.getPrimaryAndMerge(TruthD2DecoratorCfg(flags,
                                                                     name="TruthD2Decorator",
                                                                     JetContainerKey="AntiKt10TruthSoftDropBeta100Zcut10Jets",
                                                                     DecorationName="D2"))
    TruthD2DecoratorKernel = CompFactory.DerivationFramework.CommonAugmentation
    acc.addEventAlgo(TruthD2DecoratorKernel("TRUTHD2Kernel", AugmentationTools=[theTruthD2Decorator]))
    return acc


def DFCommonTruthEDDecoratorCfg(flags, name="DFCommonTruthEDDecorator", **kwargs):
    """Truth energy density decorator"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    kwargs.setdefault("EventInfoName", "EventInfo")
    kwargs.setdefault("EventShapeKeys", ["TruthIsoCentralEventShape", "TruthIsoForwardEventShape"])
    suffix = kwargs.pop("DecorationSuffix", "_rho")
    kwargs.setdefault("EnergyDensityDecorKeys", [x + suffix for x in kwargs["EventShapeKeys"]])
    acc.setPrivateTools(CompFactory.DerivationFramework.TruthEDDecorator(name, **kwargs))
    return acc


# Truth energy density tools
def DFCommonTruthCentralEDAlgCfg(flags):
    """ """
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from EventShapeTools.EventDensityConfig import configEventDensityTool
    from JetRecConfig.StandardJetConstits import stdConstitDic as cst
    DFCommonTruthCentralEDTool = configEventDensityTool("DFCommonTruthCentralEDTool",
                                                        cst.Truth,
                                                        0.5,
                                                        AbsRapidityMax=1.5,
                                                        OutputContainer="TruthIsoCentralEventShape",
                                                        )
    acc.addEventAlgo(CompFactory.EventDensityAthAlg("DFCommonTruthCentralEDAlg",
                                                    EventDensityTool=DFCommonTruthCentralEDTool))
    return acc


def DFCommonTruthForwardEDAlgCfg(flags):
    """ """
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    from EventShapeTools.EventDensityConfig import configEventDensityTool
    from JetRecConfig.StandardJetConstits import stdConstitDic as cst
    DFCommonTruthForwardEDTool = configEventDensityTool("DFCommonTruthForwardEDTool",
                                                        cst.Truth,
                                                        0.5,
                                                        AbsRapidityMin=1.5,
                                                        AbsRapidityMax=3.0,
                                                        OutputContainer="TruthIsoForwardEventShape",
                                                        )
    acc.addEventAlgo(CompFactory.EventDensityAthAlg("DFCommonTruthForwardEDAlg",
                                                    EventDensityTool=DFCommonTruthForwardEDTool))
    return acc


def AddTruthEnergyDensityCfg(flags):
    """Truth energy density tools"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    # Algorithms for the energy density - needed only if e/gamma hasn't set things up already
    acc.merge(DFCommonTruthCentralEDAlgCfg(flags))
    acc.merge(DFCommonTruthForwardEDAlgCfg(flags))

    DFCommonTruthEDKernel = CompFactory.DerivationFramework.CommonAugmentation("DFCommonTruthEDKernel",
                                                                               AugmentationTools=[acc.addPublicTool(acc.popToolsAndMerge(DFCommonTruthEDDecoratorCfg(flags)))])
    acc.addEventAlgo(DFCommonTruthEDKernel)
    return acc


# Sets up modifiers to move pointers to old truth collections to new mini truth collections
def AddMiniTruthCollectionLinksCfg(flags, **kwargs):
    """Tool to move pointers to new mini truth collections"""
    acc = ComponentAccumulator()
    acc.flagPerfmonDomain('Truth')
    kwargs.setdefault("doElectrons", True)
    kwargs.setdefault("doPhotons", True)
    kwargs.setdefault("doMuons", True)
    aug_tools = []
    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import TruthLinkRepointToolCfg
    if kwargs['doElectrons']:
        electron_relink = acc.getPrimaryAndMerge(TruthLinkRepointToolCfg(
            flags,
            name="ElMiniCollectionTruthLinkTool",
            RecoCollection="Electrons",
            TargetCollections=["TruthMuons", "TruthPhotons", "TruthElectrons"]))
        aug_tools += [electron_relink]
    if kwargs['doPhotons']:
        photon_relink = acc.getPrimaryAndMerge(TruthLinkRepointToolCfg(
            flags,
            name="PhMiniCollectionTruthLinkTool",
            RecoCollection="Photons",
            TargetCollections=["TruthMuons", "TruthPhotons", "TruthElectrons"]))
        aug_tools += [photon_relink]
    if kwargs['doMuons']:
        muon_relink = acc.getPrimaryAndMerge(TruthLinkRepointToolCfg(
            flags,
            name="MuMiniCollectionTruthLinkTool",
            RecoCollection="Muons",
            TargetCollections=["TruthMuons", "TruthPhotons", "TruthElectrons"]))
        aug_tools += [muon_relink]
    for i, tool in enumerate(aug_tools):
        acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(
            "MiniCollectionTruthLinkKernelNo{num}".format(num=i + 1),
            AugmentationTools=[tool]))
    return acc


def addTruth3ContentToSlimmerTool(slimmer, reduced=False):
    slimmer.ExtraVariables += [
        f"AntiKt4TruthDressedWZJets.GhostCHadronsFinalCount.GhostBHadronsFinalCount.pt.eta.phi.m.numConstit.HadronConeExclTruthLabelID.HadronConeExclExtendedTruthLabelID.{'HadronConeExclTruthLabelPdgId.HadronGhostTruthLabelID.HadronGhostExtendedTruthLabelID.' if not reduced else ''}PartonTruthLabelID.TrueFlavor",
        "AntiKt10TruthSoftDropBeta100Zcut10Jets.pt.eta.phi.m.Tau1_wta.Tau2_wta.Tau3_wta.D2.numConstit",
        "TruthEvents.Q.XF1.XF2.PDGID1.PDGID2.PDFID1.PDFID2.X1.X2.crossSection",
        "MET_Truth.mpx.mpy.sumet.name.source",
        "TruthElectrons.prodVtxLink.decayVtxLink.parentLinks.childLinks.m.px.py.pz.e.pdgId.ptcone30.etcone20.classifierParticleOrigin.Classification.status.classifierParticleType.classifierParticleOutCome.polarizationPhi.polarizationTheta.e_dressed.pt_dressed.eta_dressed.phi_dressed.nPhotons_dressed.uid",
        "TruthMuons.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.e_dressed.pt_dressed.eta_dressed.phi_dressed.nPhotons_dressed.ptcone30.etcone20.decayVtxLink.prodVtxLink.parentLinks.childLinks.polarizationPhi.polarizationTheta.uid",
        "TruthPhotons.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.ptcone20.etcone20.etcone40.prodVtxLink.decayVtxLink.parentLinks.childLinks.polarizationPhi.polarizationTheta.uid",
        "TruthTaus.prodVtxLink.decayVtxLink.parentLinks.childLinks.m.px.py.pz.e.pdgId.classifierParticleOrigin.Classification.pt_vis.eta_vis.phi_vis.m_vis.status.classifierParticleType.classifierParticleOutCome.originalTruthParticle.polarizationPhi.polarizationTheta.pt_vis_dressed.eta_vis_dressed.phi_vis_dressed.m_vis_dressed.nPhotons_dressed.numCharged.numChargedPion.numNeutral.numNeutralPion.IsHadronicTau.pt_invis.eta_invis.phi_invis.m_invis.pt_vis_neutral.eta_vis_neutral.phi_vis_neutral.m_vis_neutral.DecayModeVector.decay_vertex_x.decay_vertex_y.decay_vertex_z.prod_vertex_x.prod_vertex_y.prod_vertex_z.uid",
        "TruthNeutrinos.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.prodVtxLink.decayVtxLink.parentLinks.childLinks.polarizationPhi.polarizationTheta.uid",
        "TruthBSM.childLinks.Classification.classifierParticleOrigin.classifierParticleOutCome.classifierParticleType.decayVtxLink.e.m.parentLinks.pdgId.polarizationPhi.polarizationTheta.prodVtxLink.px.py.pz.status.uid",
        "TruthBottom.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.prodVtxLink.decayVtxLink.parentLinks.childLinks.polarizationPhi.polarizationTheta.uid",
        "TruthTop.m.px.py.pz.e.pdgId.status.prodVtxLink.decayVtxLink.parentLinks.childLinks.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.polarizationPhi.polarizationTheta.uid",
        "TruthBoson.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.prodVtxLink.decayVtxLink.parentLinks.childLinks.polarizationPhi.polarizationTheta.uid",
        "TruthForwardProtons.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.prodVtxLink.decayVtxLink.polarizationPhi.polarizationTheta.uid",
        "BornLeptons.prodVtxLink.decayVtxLink.m.px.py.pz.e.pdgId.classifierParticleOrigin.Classification.status.classifierParticleType.classifierParticleOutCome.polarizationPhi.polarizationTheta.uid",
        "TruthBosonsWithDecayParticles.m.px.py.pz.e.pdgId.status.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.Classification.id.x.y.z.t.prodVtxLink.decayVtxLink.incomingParticleLinks.outgoingParticleLinks.uid",
        "TruthBosonsWithDecayVertices.id.x.y.z.t.prodVtxLink.decayVtxLink.incomingParticleLinks.outgoingParticleLinks.uid.status",
        "TruthBSMWithDecayParticles.Classification.classifierParticleOrigin.classifierParticleOutCome.classifierParticleType.decayVtxLink.e.m.pdgId.prodVtxLink.px.py.pz.status.uid",
        "TruthBSMWithDecayVertices.id.incomingParticleLinks.outgoingParticleLinks.t.x.y.z.uid",
        "TruthLight.m.px.py.pz.e.pdgId.status.parentLinks.childLinks.uid",
    ]


# Truth slimming of DAOD_PHYS that needs only the truth record
def addPhysTruthContentToSlimmerTool(slimmer):
    addTruth3ContentToSlimmerTool(slimmer)
    slimmer.AllVariables += ['TruthLHEParticles']
    slimmer.ExtraVariables += [
        "AntiKt4TruthDressedWZJets.IsoFixedCone5Pt.HFHadronOriginID",
        # Truth large-R jets: PHYS gets these from the smart slimming of the reco UFO large-R jets
        # (AntiKt10UFOCSSKSoftDropBeta100Zcut10JetsCPContent.py), which TRUTH3 does not have
        "AntiKt10TruthSoftDropBeta100Zcut10Jets.pt.eta.phi.m.Parent.numConstit.D2.Tau1_wta.Tau2_wta.Tau3_wta.Qw.GhostCHadronsFinalCount.GhostBHadronsFinalCount",
        "AntiKt10TruthJets.pt.eta.phi.m.numConstit.Split12.Split23.GhostCHadronsFinalCount.GhostBHadronsFinalCount",
        "TruthPrimaryVertices.t.x.y.z",
        "TruthHFWithDecayParticles.prodVtxLink.prodVtxLink.prodVtxLink.decayVtxLink.decayVtxLink.decayVtxLink.parentLinks.childLinks.m.px.py.pz.e.pdgId.Classification.uid.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.status",
        "TruthHFWithDecayVertices.incomingParticleLinks.outgoingParticleLinks.uid.status.x.y.z.t",
        "TruthCharm.prodVtxLink.prodVtxLink.prodVtxLink.decayVtxLink.decayVtxLink.decayVtxLink.parentLinks.childLinks.m.px.py.pz.e.pdgId.Classification.uid.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.status.polarizationPhi.polarizationTheta",
        "TruthTausWithDecayParticles.prodVtxLink.prodVtxLink.prodVtxLink.decayVtxLink.decayVtxLink.decayVtxLink.m.px.py.pz.e.pdgId.Classification.uid.classifierParticleOrigin.classifierParticleType.classifierParticleOutCome.status",
        "TruthTausWithDecayVertices.incomingParticleLinks.outgoingParticleLinks.uid.status.x.y.z.t"
    ]
