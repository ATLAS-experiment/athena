# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

import logging

from AnalysisAlgorithmsConfig.ConfigBlock import ConfigBlock


_ALIAS_OVERRIDE_WARNING_EMITTED = False

_PARTON_MATCH_ALIAS_MAP = {
    "wtb": {
        "jetTruthRoles": [
            "Wtb_MC_b_afterFSR_from_t",
            "Wtb_MC_Wdecay1_afterFSR_from_t",
            "Wtb_MC_Wdecay2_afterFSR_from_t",
            "Wtb_MC_Wdecay1_afterFSR",
            "Wtb_MC_Wdecay2_afterFSR",
            "Wtb_MC_b_afterFSR",
        ],
        "leptonTruthRoles": [
            "Wtb_MC_Wdecay1_afterFSR_from_t",
            "Wtb_MC_Wdecay2_afterFSR_from_t",
            "Wtb_MC_Wdecay1_afterFSR",
            "Wtb_MC_Wdecay2_afterFSR",
        ],
    },
    "ttbar": {
        "jetTruthRoles": [
            "Ttbar_MC_b_afterFSR_from_t",
            "Ttbar_MC_Wdecay1_afterFSR_from_t",
            "Ttbar_MC_Wdecay2_afterFSR_from_t",
            "Ttbar_MC_bbar_afterFSR_from_tbar",
            "Ttbar_MC_Wdecay1_afterFSR_from_tbar",
            "Ttbar_MC_Wdecay2_afterFSR_from_tbar",
        ],
        "leptonTruthRoles": [
            "Ttbar_MC_Wdecay1_afterFSR_from_t",
            "Ttbar_MC_Wdecay2_afterFSR_from_t",
            "Ttbar_MC_Wdecay1_afterFSR_from_tbar",
            "Ttbar_MC_Wdecay2_afterFSR_from_tbar",
        ],
    },
    "ttbb": {
        "jetTruthRoles": [
            "Ttbarbbbar_MC_b_afterFSR_from_t",
            "Ttbarbbbar_MC_Wdecay1_afterFSR_from_t",
            "Ttbarbbbar_MC_Wdecay2_afterFSR_from_t",
            "Ttbarbbbar_MC_bbar_afterFSR_from_tbar",
            "Ttbarbbbar_MC_Wdecay1_afterFSR_from_tbar",
            "Ttbarbbbar_MC_Wdecay2_afterFSR_from_tbar",
            "Ttbarbbbar_MC_b_afterFSR",
            "Ttbarbbbar_MC_bbar_afterFSR",
        ],
        "leptonTruthRoles": [
            "Ttbarbbbar_MC_Wdecay1_afterFSR_from_t",
            "Ttbarbbbar_MC_Wdecay2_afterFSR_from_t",
            "Ttbarbbbar_MC_Wdecay1_afterFSR_from_tbar",
            "Ttbarbbbar_MC_Wdecay2_afterFSR_from_tbar",
        ],
    },
    "ttz": {
        "jetTruthRoles": [
            "Ttz_MC_b_afterFSR_from_t",
            "Ttz_MC_Wdecay1_afterFSR_from_t",
            "Ttz_MC_Wdecay2_afterFSR_from_t",
            "Ttz_MC_bbar_afterFSR_from_tbar",
            "Ttz_MC_Wdecay1_afterFSR_from_tbar",
            "Ttz_MC_Wdecay2_afterFSR_from_tbar",
        ],
        "leptonTruthRoles": [
            "Ttz_MC_Wdecay1_afterFSR_from_t",
            "Ttz_MC_Wdecay2_afterFSR_from_t",
            "Ttz_MC_Wdecay1_afterFSR_from_tbar",
            "Ttz_MC_Wdecay2_afterFSR_from_tbar",
            "Ttz_MC_Zdecay1_afterFSR",
            "Ttz_MC_Zdecay2_afterFSR",
        ],
    },
    "tth": {
        "jetTruthRoles": [
            "Tth_MC_b_afterFSR_from_t",
            "Tth_MC_Wdecay1_afterFSR_from_t",
            "Tth_MC_Wdecay2_afterFSR_from_t",
            "Tth_MC_bbar_afterFSR_from_tbar",
            "Tth_MC_Wdecay1_afterFSR_from_tbar",
            "Tth_MC_Wdecay2_afterFSR_from_tbar",
            "Tth_MC_Hdecay1_afterFSR",
            "Tth_MC_Hdecay2_afterFSR",
        ],
        "leptonTruthRoles": [
            "Tth_MC_Wdecay1_afterFSR_from_t",
            "Tth_MC_Wdecay2_afterFSR_from_t",
            "Tth_MC_Wdecay1_afterFSR_from_tbar",
            "Tth_MC_Wdecay2_afterFSR_from_tbar",
            "Tth_MC_Hdecay1_decay1_afterFSR",
            "Tth_MC_Hdecay1_decay2_afterFSR",
            "Tth_MC_Hdecay2_decay1_afterFSR",
            "Tth_MC_Hdecay2_decay2_afterFSR",
        ],
    },
    "tttt": {
        "jetTruthRoles": [
            "FourTop_MC_b_afterFSR_from_t1",
            "FourTop_MC_Wdecay1_afterFSR_from_t1",
            "FourTop_MC_Wdecay2_afterFSR_from_t1",
            "FourTop_MC_bbar_afterFSR_from_tbar1",
            "FourTop_MC_Wdecay1_afterFSR_from_tbar1",
            "FourTop_MC_Wdecay2_afterFSR_from_tbar1",
            "FourTop_MC_b_afterFSR_from_t2",
            "FourTop_MC_Wdecay1_afterFSR_from_t2",
            "FourTop_MC_Wdecay2_afterFSR_from_t2",
            "FourTop_MC_bbar_afterFSR_from_tbar2",
            "FourTop_MC_Wdecay1_afterFSR_from_tbar2",
            "FourTop_MC_Wdecay2_afterFSR_from_tbar2",
        ],
        "leptonTruthRoles": [
            "FourTop_MC_Wdecay1_afterFSR_from_t1",
            "FourTop_MC_Wdecay2_afterFSR_from_t1",
            "FourTop_MC_Wdecay1_afterFSR_from_tbar1",
            "FourTop_MC_Wdecay2_afterFSR_from_tbar1",
            "FourTop_MC_Wdecay1_afterFSR_from_t2",
            "FourTop_MC_Wdecay2_afterFSR_from_t2",
            "FourTop_MC_Wdecay1_afterFSR_from_tbar2",
            "FourTop_MC_Wdecay2_afterFSR_from_tbar2",
        ],
    },
}


def _serialize_truth_role(role):
    if not isinstance(role, str):
        raise TypeError("Each PartonMatch truth role must be a source string")
    if not role:
        raise ValueError("Each PartonMatch truth role requires a non-empty source")
    return role


def _matched_branch_name(prefix, source):
    return f"{prefix}_dRmatched_to_{source}"


def _count_branch_name(prefix, source):
    return f"n_{prefix}_matched_to_{source}"


def _validate_unique_truth_roles(truth_roles):
    seen = set()
    duplicates = []
    for role in list(truth_roles):
        if role in seen and role not in duplicates:
            duplicates.append(role)
        seen.add(role)
    if duplicates:
        duplicate_string = ", ".join(sorted(duplicates))
        raise ValueError(
            "PartonMatch truth role names must be unique under jetTruthRoles "
            f"and leptonTruthRoles. Duplicates: {duplicate_string}"
        )


def _warn_alias_override_once(alias, jet_truth_roles, lepton_truth_roles):
    global _ALIAS_OVERRIDE_WARNING_EMITTED
    if _ALIAS_OVERRIDE_WARNING_EMITTED:
        return

    overridden_lists = []
    if jet_truth_roles:
        overridden_lists.append("jetTruthRoles")
    if lepton_truth_roles:
        overridden_lists.append("leptonTruthRoles")

    if not overridden_lists:
        return

    logging.getLogger(__name__).warning(
        "PartonMatch truthRolesAlias '%s' defines a pre-defined role list, "
        "but the user-provided %s override the corresponding alias entries.",
        alias,
        " and ".join(overridden_lists),
    )
    _ALIAS_OVERRIDE_WARNING_EMITTED = True


def _resolve_truth_roles(alias, jet_truth_roles, lepton_truth_roles):
    if not alias:
        return jet_truth_roles, lepton_truth_roles

    normalized_alias = alias.strip().lower()
    if normalized_alias not in _PARTON_MATCH_ALIAS_MAP:
        valid_aliases = ", ".join(sorted(_PARTON_MATCH_ALIAS_MAP.keys()))
        raise ValueError(
            "Unknown PartonMatch truthRolesAlias '"
            f"{alias}'. Supported aliases: {valid_aliases}"
        )

    alias_definition = _PARTON_MATCH_ALIAS_MAP[normalized_alias]
    _warn_alias_override_once(alias, jet_truth_roles, lepton_truth_roles)
    resolved_jet_truth_roles = (
        jet_truth_roles if jet_truth_roles else list(alias_definition["jetTruthRoles"])
    )
    resolved_lepton_truth_roles = (
        lepton_truth_roles
        if lepton_truth_roles
        else list(alias_definition["leptonTruthRoles"])
    )
    return resolved_jet_truth_roles, resolved_lepton_truth_roles


class PartonMatchBlock(ConfigBlock):
    """ConfigBlock for configurable truth-role matching"""

    def __init__(self):
        super().__init__()
        self.addOption(
            "jets",
            "AntiKt4TruthDressedWZJets",
            type=str,
            info="jet collection name for matching.",
        )
        self.addOption(
            "electrons",
            "",
            type=str,
            info="electron collection name for matching.",
        )
        self.addOption(
            "muons",
            "",
            type=str,
            info="muon collection name for matching.",
        )
        self.addOption(
            "taus",
            "",
            type=str,
            info="tau collection name for matching.",
        )
        self.addOption(
            "eventSelection",
            "",
            type=str,
            info="event selection for matching.",
        )
        self.addOption(
            "criticalDR",
            0.3,
            type=float,
            info=(
                "global maximum $\\Delta R$ used for matching jets, electrons, "
                "muons, and taus unless an object-specific threshold is set."
            ),
        )
        self.addOption(
            "criticalJetDR",
            -1.0,
            type=float,
            info=(
                "maximum $\\Delta R$ used for matching jets. If a negative value is provided"
                "it fallsback to `criticalDR`."
            ),
        )
        self.addOption(
            "criticalElectronDR",
            -1.0,
            type=float,
            info=(
                "maximum $\\Delta R$ used for matching electrons. If a negative value is provided"
                "it fallsback to `criticalDR`."
            ),
        )
        self.addOption(
            "criticalMuonDR",
            -1.0,
            type=float,
            info=(
                "maximum $\\Delta R$ used for matching muons. If a negative value is provided"
                "it fallsback to `criticalDR`."
            ),
        )
        self.addOption(
            "criticalLeptonDR",
            -1.0,
            type=float,
            info=(
                "compatibility maximum $\\Delta R$ used for matching electrons "
                "and muons when their object-specific thresholds are negative. "
                "A negative value uses `criticalDR`."
            ),
        )
        self.addOption(
            "criticalTauDR",
            -1.0,
            type=float,
            info=(
                "maximum $\\Delta R$ used for matching taus. A negative value "
                "uses `criticalDR`."
            ),
        )
        self.addOption(
            "truthRolesAlias",
            "",
            type=str,
            info=(
                "optional convenience alias expanding to predefined truth-role "
                "lists. Supported aliases: `wtb`, `ttbar`, `tth`, `ttbb`, `ttz`, `tttt`. "
                "If `jetTruthRoles` and/or `leptonTruthRoles` are set explicitly, "
                "they take priority over the alias on the corresponding side."
            ),
        )
        self.addOption(
            "jetTruthRoles",
            [],
            type=list,
            info=("ordered list of jet truth role source names."),
        )
        self.addOption(
            "leptonTruthRoles",
            [],
            type=list,
            info=(
                "ordered list of lepton truth role source names. The matching "
                "uses `<source>_pdgId` for the truth lepton PDG ID."
            ),
        )
        # Always skip on data
        self.setOptionValue("skipOnData", True)

    def makeAlgs(self, config):
        jet_truth_roles = [_serialize_truth_role(role) for role in self.jetTruthRoles]
        lepton_truth_roles = [
            _serialize_truth_role(role) for role in self.leptonTruthRoles
        ]
        jet_truth_roles, lepton_truth_roles = _resolve_truth_roles(
            self.truthRolesAlias, jet_truth_roles, lepton_truth_roles
        )

        if not jet_truth_roles and not lepton_truth_roles:
            raise ValueError(
                "PartonMatch requires at least one configured jetTruthRoles, "
                "leptonTruthRoles, or truthRolesAlias entry"
            )

        _validate_unique_truth_roles(jet_truth_roles)
        _validate_unique_truth_roles(lepton_truth_roles)

        alg = config.createAlgorithm("CP::PartonMatchAlg", "PartonMatchAlg", reentrant=True)

        def _read(name):
            container = name.split(".")[0]
            config.setSourceName(container, container)
            return config.readNameAndSelection(name)

        if self.jets:
            alg.jets, alg.jetSelection = _read(self.jets)

            for source in jet_truth_roles:
                branch_name = _matched_branch_name("jet", source)
                config.addOutputVar(
                    "EventInfo", branch_name, branch_name, noSys=True, auxType="int"
                )
                count_branch = _count_branch_name("jet", source)
                config.addOutputVar(
                    "EventInfo",
                    count_branch,
                    count_branch,
                    noSys=True,
                    auxType="int",
                )

        if self.electrons:
            alg.electrons, alg.electronSelection = _read(self.electrons)

        if self.muons:
            alg.muons, alg.muonSelection = _read(self.muons)

        if self.taus:
            alg.taus, alg.tauSelection = _read(self.taus)

        for source in lepton_truth_roles:
            for prefix in ("el", "mu", "tau"):
                branch_name = _matched_branch_name(prefix, source)
                config.addOutputVar(
                    "EventInfo", branch_name, branch_name, noSys=True, auxType="int"
                )
            count_branch = _count_branch_name("lep", source)
            config.addOutputVar(
                "EventInfo", count_branch, count_branch, noSys=True, auxType="int"
            )

        alg.eventSelection = self.eventSelection
        alg.jetTruthRoles = jet_truth_roles
        alg.leptonTruthRoles = lepton_truth_roles

        # Declare the truth decorations required for matching.
        extra_inputs = {
            ("xAOD::EventInfo", f"EventInfo.{source}_{variable}")
            for source in set(jet_truth_roles + lepton_truth_roles)
            for variable in ("pt", "eta", "phi", "m")
        }

        # Lepton matching additionally requires the truth PDG ID.
        extra_inputs.update({
            ("xAOD::EventInfo", f"EventInfo.{source}_pdgId")
            for source in lepton_truth_roles
        })

        config.setExtraInputs(extra_inputs)

        if self.criticalDR < 0:
            raise ValueError("PartonMatch criticalDR must be non-negative")

        alg.criticalDR = self.criticalDR
        alg.criticalJetDR = self.criticalJetDR
        alg.criticalElectronDR = self.criticalElectronDR
        alg.criticalMuonDR = self.criticalMuonDR
        alg.criticalLeptonDR = self.criticalLeptonDR
        alg.criticalTauDR = self.criticalTauDR
