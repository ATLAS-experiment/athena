#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Configuration test of ML particle flow (PF.Triton.model, PFMLAlgorithm).

TritonToolCfg only checks for a running server on port 8001, so this test uses
another port and needs no server.
"""
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.TestDefaults import defaultTestFiles, defaultConditionsTags
from eflowRec.PFRun3Config import PFCfg


def configure(model, classical):
    flags = initConfigFlags()
    flags.Input.Files = defaultTestFiles.ESD_RUN3_MC
    flags.IOVDb.GlobalTag = defaultConditionsTags.RUN3_MC
    flags.PF.Triton.model = model
    flags.PF.Triton.port = 18101
    flags.PF.useClassicalPF = classical
    flags.lock()
    ca = PFCfg(flags)
    algs = {alg.name: alg for alg in ca.getEventAlgos()}
    ca.wasMerged()
    return algs


def main():
    algs = configure("", True)
    assert "PFAlgorithm" in algs and "PFMLAlgorithm" not in algs, "default: classical chain only"

    algs = configure("glow", True)
    assert "PFAlgorithm" in algs and "PFMLAlgorithm" in algs, "with a model: both chains"
    tools = algs["PFMLAlgorithm"].BaseTools
    assert len(tools) == 1 and tools[0].__cpp_type__ == "PFMLTool", "the ML tool list is PFMLTool alone"
    triton = tools[0].TritonTool
    assert triton.ModelName == "glow" and triton.Port == 18101, "the Triton client gets the model and server"
    assert algs["PFMLAlgorithm"].ChargedFlowElementOutputName == "MLPFChargedParticleFlowObjects"
    assert algs["PFMLAlgorithm"].NeutralFlowElementOutputName == "MLPFNeutralParticleFlowObjects"

    algs = configure("glow", False)
    assert "PFMLAlgorithm" in algs and "PFAlgorithm" not in algs, "ML only: no classical chain"

    try:
        configure("", False)
    except RuntimeError:
        pass
    else:
        raise AssertionError("PF.useClassicalPF=False without a model must be a configuration error")

    print("PFMLConfig_test: all checks passed")


if __name__ == "__main__":
    main()
