/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRIG_NAVTOOLS_NAVIGATIONDAODTESTERALGV2_H
#define TRIG_NAVTOOLS_NAVIGATIONDAODTESTERALGV2_H

/**
 * @file NavigationDAODTesterAlgv2.h
 * @brief Independent verification of trigger object matching on DAOD level.
 *
 * This algorithm compares R2 (Run2 format) and R3 (Run3 format) trigger
 * matching results for offline physics objects to validate the correctness
 * of the Run2 to Run3 navigation conversion.
 */

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "TrigDecisionTool/TrigDecisionTool.h"
#include "TriggerMatchingTool/R3MatchingTool.h"
#include "TriggerMatchingTool/MatchFromCompositeTool.h"
#include "TriggerMatchingTool/IIParticleRetrievalTool.h"
#include "xAODBase/IParticleContainer.h"

#include "CxxUtils/checker_macros.h"

#include <vector>
#include <map>
#include <string>
#include <mutex>


namespace Trig {

class NavigationDAODTesterAlgv2 : public AthReentrantAlgorithm
{
public:
    NavigationDAODTesterAlgv2(const std::string &name, ISvcLocator *pSvcLocator);
    virtual ~NavigationDAODTesterAlgv2() override = default;

    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext &context) const override;
    virtual StatusCode finalize() override;

private:

    // Tool handles
    PublicToolHandle<Trig::TrigDecisionTool> m_tdt{
        this, "TrigDecisionTool", "", "Read R3 navigation data from TDT"};

    PublicToolHandle<Trig::R3MatchingTool> m_matchingTool{
        this, "R3MatchingTool", "Trig::R3MatchingTool", "R3 matching tool for converted navigation"};

    PublicToolHandle<Trig::MatchFromCompositeTool> m_matchFromCompositeTool{
        this, "MatchFromCompositeTool", "Trig::MatchFromCompositeTool", "R2 matching from pre-stored TrigComposite containers"};

    // Properties
    Gaudi::Property<std::vector<std::string>> m_chains{
        this, "Chains", {}, "The trigger chains to test"};

    Gaudi::Property<std::vector<std::string>> m_chainsToExclude{
        this, "ChainsToExclude", {},
        "Chain name patterns to skip (substring match). Exception list of "
        "this DAOD checker: chains whose R2/R3 comparison it cannot make "
        "(chains not supported by the conversion, legs that exist only at L1 "
        "or L2, legs without offline objects in this test (jets), chains with "
        "pair-level online selections, chains that never fired or have no "
        "reference in the validation data). The list and the "
        "reasons are in testTrigR2ToR3NavDAOD.py. The AOD-level checker "
        "(NavigationTesterAlg) has its own list, SpecialCases.h."};

    Gaudi::Property<std::vector<std::string>> m_linearisedR2Chains{
        this, "ChainsWithLinearisedR2Matching", {"nomucomb", "HLT_2mu6_10invm30_pt2_z10"},
        "Chain name patterns (substring match) whose TrigMatch container uses "
        "the linearised layout: N entries of vector size 1, one per "
        "individually matched offline object, instead of one entry of size "
        "= sum of leg multiplicities per matched combination. These chains "
        "are compared PER OBJECT (pool of reference objects vs "
        "single-object R3 matching) instead of per combination, since the "
        "reference carries no combination structure. A per-object agreement "
        "shows that every reference object is matched by a complete R3 "
        "combination; it does "
        "not test which objects form the combination nor a pair-level "
        "selection such as the invariant-mass window of "
        "HLT_2mu6_10invm30_pt2_z10."};

    Gaudi::Property<bool> m_perObjectForShortR2{
        this, "PerObjectForShortR2Reference", true,
        "Compare per object (as for ChainsWithLinearisedR2Matching) also when, "
        "in an event, every entry of the TrigMatch container of the chain "
        "holds fewer objects than a full combination of the chain. This is "
        "decided per event from the container, not from the chain name: the "
        "entry size depends on the chain and on the data period, e.g. "
        "HLT_mu22_mu8noL1 has one muon per entry in the 2015 data and in a "
        "part of the 2016 data, and two (a full combination) afterwards. A "
        "short entry can never match a full "
        "combination, so the generic comparison cannot test such an event. "
        "A per-object agreement means: for each object of the reference, a "
        "complete R3 combination exists that matches this object. It does not "
        "test the objects of legs that the reference does not hold, the leg "
        "an object is assigned to, whether the reference objects match "
        "different online objects at the same time, nor a pair-level "
        "selection. An object matched only by R3 is not an error as long as "
        "at least one reference object is found among the offline objects "
        "(DEBUG 'R3 passes but R2 fails (expected)'); if none is found, the "
        "ERROR 'R3 found at least one match but R2 found none' is raised. "
        "The chains are listed in the summary 'Chains with events compared "
        "per object (short R2 reference)', together with the chains of "
        "ChainsWithLinearisedR2Matching, whose entries are short by "
        "construction. "
        "ChainsWithLinearisedR2Matching forces the per-object comparison by "
        "chain name, whatever the entry size, also when this property is "
        "false."};

    Gaudi::Property<bool> m_failOnDifference{
        this, "FailOnDifference", false,
        "Return FAILURE if the navigation does not compare equal"};

    Gaudi::Property<bool> m_verifyCombinationsSize{
        this, "VerifyCombinationsSize", true,
        "Check if combinations have matching size (that is Run2 >= Run3)"};

    Gaudi::Property<bool> m_verifyCombinations{
        this, "VerifyCombinationsContent", true,
        "Check if combinations are compatible (point to same objects)"};

    Gaudi::Property<std::string> m_inputPrefix{
        this, "InputPrefix", "TrigMatch_",
        "Prefix used for pre-matched trigger combinations branches"};

    Gaudi::Property<bool> m_printSubfeatures{
        this, "PrintSubfeatures", false,
        "When true, print subfeatures (lower-pT objects from Run2->Run3 conversion) for each passing chain"};

    Gaudi::Property<bool> m_r3MatchingRerun{
        this, "R3MatchingRerun", true,
        "Pass rerun=true to the R3 matching, i.e. also accept chains whose "
        "decision is only resurrected (prescaled or disabled chains evaluated "
        "in rerun). This must match how the R2 reference was produced: the "
        "DerivationFramework TriggerMatchingTool writes the TrigMatch_<chain> "
        "containers with Rerun=true. With false, every rerun-only event of a "
        "prescaled chain shows up as 'R2 passes, R3 fails' although the "
        "converted navigation holds the matching objects."};

    Gaudi::Property<bool> m_drFromRun2Lists{
        this, "DRThresholdFromRun2Lists", true,
        "Choose the R3 matching dR as the Run 2 TrigMatch production did, per "
        "trigger list (DerivationFrameworkPhys/PhysCommonConfig.py): 0.2 only "
        "for chains of the Tau list, i.e. chains with a tau leg and no e/mu/g "
        "leg (tau, di-tau, tau+xe), 0.1 for every chain of the NoTau list, "
        "which includes the e+tau and mu+tau chains. Exact for the TriggerAPI "
        "lists and the run2ExtraMatching*.txt files; chains added through "
        "flags.Trigger.derivationsExtraChains are routed by the substring 'tau' "
        "in their name instead. With false: 0.2 for any chain with a tau leg, "
        "0.1 otherwise (the previous rule, which lets the R3 matching accept "
        "lepton+tau objects the Run 2 reference never considered)."};

    Gaudi::Property<bool> m_etcutLegsEGamma{
        this, "EtcutLegsUseElectronsAndPhotons", true,
        "Offer offline Electrons AND Photons on 'etcut' legs (electron or "
        "photon legs built from a calorimeter cluster only, i.e. 'etcut' "
        "without 'trkcut', e.g. the probe leg of the Zee chains; generic "
        "combination path only). The Run 2 TrigMatch production matches such "
        "an online cluster to both containers, so the reference can hold an "
        "Electron + Photon pair, and R3MatchingTool matches a cluster leg to "
        "both types as well. With false only the container of the leg "
        "signature is offered (the previous behaviour): the reference pair "
        "can then never be formed and every R3 match of another pair is "
        "reported as 'R3 found at least one match but R2 found none'. The "
        "comparison does not test a pair-level selection such as the Zee mass "
        "window: the converted navigation stores objects per leg, so R3 can "
        "also accept pairs that Run 2 did not select (DEBUG 'R3 passes but R2 "
        "fails (expected)')."};

    Gaudi::Property<bool> m_dumpFeaturesWithoutR2{
        this, "DumpFeaturesWithoutR2", false,
        "Diagnostic: when the TrigMatch_<chain> container is absent (e.g. when "
        "running directly on the conversion output at AOD level, where no R2 "
        "matching reference exists), still print the per-leg R3 features of "
        "passed chains. The cross-leg feature pooling converter defect shows "
        "up directly in this dump (identical pooled lists on every leg)."};

    // Mutable counters for statistics (thread-safe)
    mutable std::map<std::string, int> m_failingChains ATLAS_THREAD_SAFE;
    /// Events where the chain passed and R3 matched, but the R2 TrigMatch
    /// reference container is EMPTY. TrigMatch production is independent of
    /// the navigation conversion, so such events cannot indicate a conversion
    /// defect - there is nothing to compare against. Counted separately.
    mutable std::map<std::string, int> m_emptyR2Chains ATLAS_THREAD_SAFE;
    /// Events where the chain passed, the R2 TrigMatch reference is NOT empty
    /// but none of its entries can be resolved (every entry holds at least one
    /// link to an object removed from the DAOD by thinning, e.g. a tau below
    /// the TauJets thinning cuts), and the R3 side found no match either, or
    /// no offline combination could be formed. "R2 found none" is then a
    /// property of the derivation output, not of the navigation. Counted
    /// separately so that such events are not reported as vacuous agreements.
    /// Events where R3 matched despite such a reference stay in
    /// m_failingChains (the ERROR line carries a note); the two counters are
    /// disjoint.
    mutable std::map<std::string, int> m_unresolvableR2Chains ATLAS_THREAD_SAFE;
    /// Events with a TrigMatch reference in which the chain passed only in
    /// rerun (resurrected decision, not after prescale). Informational: shows
    /// how much of the comparison relies on rerun decisions.
    mutable std::map<std::string, int> m_rerunOnlyChains ATLAS_THREAD_SAFE;
    /// Events in which the chain was compared per object because every entry
    /// of its R2 TrigMatch reference held fewer objects than a full
    /// combination (PerObjectForShortR2Reference). Informational: an agreement
    /// in such an event is a per-object one. Counted whenever the rule fires,
    /// also for a chain of ChainsWithLinearisedR2Matching.
    mutable std::map<std::string, int> m_perObjectShortR2Chains ATLAS_THREAD_SAFE;
    mutable std::mutex m_failingChainsMutex;

    // Helper methods

    /// Number of legs of a chain, derived from ChainNameParser::multiplicities().
    /// Returns 0 if the multiplicities could not be determined (caller should
    /// treat this as an error).
    std::size_t numberOfLegs(const std::string& chain) const;

    /// Dump the per-leg R3 features of a chain at the given message level.
    /// Used both for diagnostics on failing chains and for the optional
    /// subfeature printout. The linkName selects "feature" (default) or
    /// "subfeature".
    void dumpFeaturesPerLeg(const std::string& chain,
                            std::size_t nLegs,
                            MSG::Level level,
                            const std::string& linkName = "") const;

    /// True if the chain name contains any of the patterns (substring match).
    static bool matchesAnyPattern(const std::string& chain,
                                  const std::vector<std::string>& patterns);

    /// Resolve a possible shallow copy to its original object via the
    /// "originalObjectLink" decoration (mirrors the MatchShallow behaviour
    /// of MatchFromCompositeTool::areTheSame, plus a defensive validity
    /// check on the link).
    static const xAOD::IParticle* resolveOriginal(const xAOD::IParticle* p);

    /// R2 verdict of the per-object comparison (chains with linearised
    /// TrigMatch layout, e.g. nomucomb, and events with a short reference,
    /// see PerObjectForShortR2Reference): true if every given particle
    /// consumes a distinct object from the pool of reference objects (the
    /// pool is taken by value and consumed during the test). Used with a
    /// single particle in the per-object comparison path.
    static bool matchLinearisedR2(std::vector<const xAOD::IParticle*> pool,
                                  const std::vector<const xAOD::IParticle*>& particles);

}; // end class NavigationDAODTesterAlgv2


} // end namespace Trig

#endif // TRIG_NAVTOOLS_NAVIGATIONDAODTESTERALGV2_H
