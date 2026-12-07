#!/usr/bin/env python
#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Test script for NavigationDAODTesterAlgv2 - verifies R2 to R3 navigation conversion on DAOD level.

if __name__ == "__main__":
    import sys
    # Set the Athena configuration flags
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    flags = initConfigFlags()
    # flags.Exec.VerboseMessageComponents = ["*Trigger*"]  # uncomment for debugging

    # Input DAOD: the file must contain the R2 TrigMatch_<chain> branches AND
    # the R2->R3 converted HLTNav_Summary_DAODSlimmed branch. No central file
    # can serve as a default input: set the path here or on the command line
    # (--filesInput=<file>, handled by flags.fillFromArgs()).
    flags.Input.Files = [""]
    flags.Exec.MaxEvents = -1
    flags.Exec.SkipEvents = 0
    flags.Common.MsgSuppression = False
    flags.fillFromArgs()
    flags.lock()

    # Initialize main services and merge necessary configurations.
    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    from AthenaConfiguration.ComponentFactory import CompFactory
    # from AthenaCommon.Constants import DEBUG  # for the optional debug OutputLevel below

    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    cfg = MainServicesCfg(flags)
    cfg.merge(PoolReadCfg(flags))

    from EventBookkeeperTools.EventBookkeeperToolsConfig import CutFlowSvcCfg
    cfg.merge(CutFlowSvcCfg(flags))

    # MetaDataSvc is scheduled by TrigDecisionToolCfg, no need to add it explicitly.

    # Obtain the default Trigger Decision Tool (configured from the file metadata).
    # HLTSummary and NavigationFormat are auto-configured by TrigDecisionToolCfg.
    from TrigDecisionTool.TrigDecisionToolConfig import TrigDecisionToolCfg
    tdt = cfg.getPrimaryAndMerge(TrigDecisionToolCfg(flags))

    # Create matching and composite tools
    r3MatchingTool = CompFactory.Trig.R3MatchingTool("R3MatchingTool")
    r3MatchingTool.TrigDecisionTool = tdt
    # Subfeatures OFF while confirming R2 == R3 equivalence. The TrigMatch
    # branches only contain the primary (highest-pT) feature, so the R3 side
    # must use the primary feature only for a like-for-like comparison.
    r3MatchingTool.IncludeSubfeatures = False

    matchFromCompositeTool = CompFactory.Trig.MatchFromCompositeTool("MatchFromCompositeTool")
    matchFromCompositeTool.InputPrefix = "TrigMatch_"
    # Pointer/shallow equality for the R2 match (DRThreshold < 0 disables DR
    # matching), following the physics-analysis usage of MatchFromCompositeTool.
    matchFromCompositeTool.DRThreshold = -1
    matchFromCompositeTool.MatchShallow = True


    # Select triggers to test - the definitive list comes from the FILE itself:
    # every TrigMatch_<chain> container in the DAOD is a chain with a pre-stored
    # R2 matching reference to compare against.
    # Do NOT select the list via TriggerListsHelper + flags.Trigger.EDMVersion:
    # a converted DAOD reports EDMVersion 3 ("HLTNav_Summary.* found in POOL
    # file"), so the helper returns the Run-3 menu names, none of which exist
    # in a Run-2 file -> a full sweep would vacuously pass (found 2026-06-12).
    list_triggers = sorted(c[len("TrigMatch_"):] for c in flags.Input.Collections
                           if c.startswith("TrigMatch_"))
    # The derivation replaces '.' by '_' in the TrigMatch_ container names
    # (e.g. HLT_tau35_medium1_tracktwo_tau25_medium1_tracktwo_L1TAU20IM_2TAU12IM_4J12.0ETA23). Map them back to the real
    # chain names from the trigger menu in the file metadata: otherwise such
    # chains are unknown to the TrigDecisionTool and are silently never tested.
    # The algorithm itself applies the same replacement to find the container.
    from AthenaConfiguration.AutoConfigFlags import GetFileMD
    menuChains = GetFileMD(flags.Input.Files).get("TriggerMenu", {}).get("HLTChains", []) or []
    byContainerName = {c.replace(".", "_"): c for c in menuChains}
    notInMenu = sorted(c for c in list_triggers if c not in byContainerName)
    list_triggers = sorted(byContainerName.get(c, c) for c in list_triggers)
    print("########################### Trigger menu chains in the file metadata:", len(menuChains),
          "- TrigMatch_ names mapped back to dotted chain names:", sum(1 for c in list_triggers if "." in c))
    if notInMenu:
        print("########################### WARNING:", len(notInMenu), "TrigMatch_ names not found in the trigger menu",
              "(left unchanged, e.g. no TriggerMenu metadata in the file):", notInMenu[:10])

    print("########################### Testing triggers:", list_triggers)

    # Note: a single R3-configured TDT is sufficient when running from a DAOD -
    # the converted navigation is already in the file, there is no Run2 payload
    # left, so no separate Run2/Run3 TDT pair is needed (unlike the AOD test).

    # --- Create NavigationDAODTesterAlgv2 ---
    # This algorithm compares R2 (from pre-stored composites) and R3 (from converted navigation)
    # matching results for offline physics objects.

    checker = CompFactory.Trig.NavigationDAODTesterAlgv2(
        TrigDecisionTool = tdt,
        R3MatchingTool = r3MatchingTool,
        MatchFromCompositeTool = matchFromCompositeTool,
        # Exception list: chains whose R2/R3 comparison is not validated by this
        # test (substring match against chain names). The list belongs to this
        # test only: the AOD-level checker (NavigationTesterAlg) skips its own
        # list of exact names, SpecialCases.h excludedChains. The converter uses
        # neither list: excluded chains are converted like any other chain.
        # Only chains with a TrigMatch_<chain> container in the input file are
        # tested (see list_triggers above), a pattern has no effect on others.
        #
        # Chains that are NOT excluded and need a remark:
        # - Chains with one muon noL1 leg (HLT_mu22_mu8noL1, HLT_mu20_2mu4noL1,
        #   HLT_mu20_nomucomb_mu6noL1_nscan03, HLT_e26_lhmedium_nod0_mu8noL1,
        #   HLT_mu20_msonly_mu15noL1_msonly_nscan05_noComb and others). The
        #   converter gives the full-scan, narrow-scan and calo-tag TEs of the
        #   noL1 leg their own leg ID, so the Run-3 matching can build a
        #   combination. The Run-2 reference of these chains is weak: an entry
        #   holds one object per TE of the last signature step only.
        #   * It is often EMPTY. When the Run-3 matching finds a match, the event
        #     is reported as unverifiable (WARNING "R2 TrigMatch reference is
        #     EMPTY"). When neither side matches, it is counted as an agreement
        #     (INFO "R2/R3 agreement verified"), which says nothing about the
        #     conversion.
        #   * An entry can hold fewer muons than the chain has (for example one
        #     for the two-muon chains in the 2015 data and in a part of the 2016
        #     data, and for HLT_mu22_mu8noL1_TagandProbe; two for the three-muon
        #     chain HLT_mu20_2mu4noL1 in later data). The chain is then compared
        #     per object (property PerObjectForShortR2Reference of the algorithm).
        #   * A few "R2 passes but R3 fails" errors remain (376 of about 196
        #     thousand compared cases in 371 data files, for example in
        #     HLT_mu22_mu8noL1, HLT_mu20_ivarmedium_mu8noL1 and
        #     HLT_mu20_msonly_mu15noL1_msonly_nscan05_noComb). Every object of
        #     the failing combination is matched alone by both sides: the
        #     reference can pair two muons of the scan reconstruction without
        #     the L1-seeded muon, which the Run-3 matching asks for.
        # - The "nomucomb" chains and HLT_2mu6_10invm30_pt2_z10: their TrigMatch
        #   layout is linearised (one entry per matched object) and they are
        #   compared per object (property ChainsWithLinearisedR2Matching of the
        #   algorithm).
        # - The Zee chains: the algorithm offers Electrons and Photons on their
        #   etcut leg, as the Run-2 matching did.
        # A per-object comparison (the noL1 chains with a short reference
        # included) does not test which objects form the combination, on which
        # leg they sit, or a pair-level selection (invariant mass). For the Zee
        # chains the pair-level selection is not tested either: the per-leg
        # Run-3 navigation holds no pair information.
        ChainsToExclude = [
            # === 1) not supported by the conversion, or not comparable ===
            # B-physics dimuon chains: one leg of two muons, the decision is
            # taken on the muon pair by a topological TE (EF_2mu4_bJpsimumu,
            # EF_2mu6_bUpsimumu, ...). Their conversion is not supported: the chains
            # are still converted, the result is not validated.
            "HLT_2mu4_bJpsimumu",          # also matches its variants (L1 seed, _Lxy0, _noL2)
            "HLT_2mu4_bUpsimumu",          # also matches its variants (L1 seed)
            "HLT_2mu6_bJpsimumu",          # also matches its variants (_delayed, L1 seed, _Lxy0, _noL2)
            "HLT_2mu6_bUpsimumu",          # also matches its variants (_delayed, L1 seed)
            # The 2mu4 leg ends at L2 (no EF TE): the R2 reference holds one
            # muon per entry, the Run-3 matching needs three muons.
            "HLT_mu18_2mu4_JpsimumuL2",
            "HLT_mu20_2mu4_JpsimumuL2",
            # The mu6_dRl1 leg is only an overlap removal of two L1 muons (TE
            # L2_OvlRem_dRl1), no muon is reconstructed for it: the three legs
            # of the chain name cannot be filled.
            "HLT_mu6_dRl1_mu20_msonly_iloosems_mu6noL1_dRl1_msonly",
            # Photon + six jets: this test has no offline jets and the R2
            # reference holds the photon only, while the Run-3 matching needs
            # the jet leg as well.
            "HLT_g45_loose_6j45_0eta240",
            # Two muon noL1 legs: the converter assigns a noL1 leg only when
            # the chain has exactly one. No file used for the validation holds
            # a TrigMatch container of these chains, so they were never tested.
            "HLT_mu22_mu8noL1_mu6noL1",
            "mu15noL1_mu2noL1",            # HLT_g35_loose_L1EM22VHI_mu15noL1_mu2noL1 and the other g35 / g40 variants
            # The 03dR30 di-tau family (all variants: tracktwo, tracktwoEF,
            # tracktwoMVA, with or without the L1 suffix): topological di-tau
            # chains with a pair-level dR requirement (0.3 < dR < 3.0). The
            # Run-2 decision is taken on the tau PAIR, while the Run-3
            # navigation stores objects per leg, so the R3 matching can accept
            # an offline pair whose online taus fail the dR cut. Observed in
            # data18 run 358395, event 5549 (1 event in 10k): three online
            # taus, only the pair with dR=0.89 passed; the R3 matching
            # accepted the pair with dR=4.26, while the R2 reference pair
            # could not be matched because one of its offline taus was
            # removed by thinning (invalid TrigMatch link).
            "03dR30",
            # === 2) chains with one muon noL1 leg that never fired in the validation data ===
            # The chains have a TrigMatch container, but no event of the
            # validation data (371 data files of 2015-2018) passed them, so
            # the comparison could not be checked. Excluded until it is.
            "HLT_mu20_msonly_mu10noL1_msonly_nscan05_noComb_L1MU4_UNPAIRED_ISO",
            "HLT_mu20_msonly_mu15noL1_msonly_nscan05_noComb_L1MU4_UNPAIRED_ISO",
            "HLT_mu20_msonly_mu15noL1_msonly_nscan05_noComb_L1MU6_EMPTY",
        ],

        PrintSubfeatures = False)  # set True (+ OutputLevel = DEBUG) to inspect subfeatures
    checker.Chains = list_triggers

    cfg.addEventAlgo(checker)


    # Alter the MessageSvc output.
    msg = cfg.getService('MessageSvc')
    msg.Format = '% F%35W%C% F%9W%e%7W%R%T %0W%M'

    cfg.printConfig(withDetails=True, summariseProps=False)
    sc = cfg.run()
    sys.exit(0 if sc.isSuccess() else 1)
