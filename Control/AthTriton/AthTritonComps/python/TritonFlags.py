# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.AthConfigFlags import AthConfigFlags

def createTritonFlags():
    # Configuration flags for running remote inference with Triton
    tcf=AthConfigFlags()

    # Master switch
    # The default values of this flag is False. This means running all iference locally
    # The flag can be set to True by either of the two ways
    # - By placing inference_service.json with the Triton server connection parameters
    #   in the run directory
    # - By setting it manually, e.g. using transform's preExec
    # When the switch is set to True, it is up to inference clients to decide whether
    # they want to run the inference with Triton or not. Some may still prefer to run
    # local inference. For example, when the model is small and inference fast, which
    # makes remote inferenece inefficient
    tcf.addFlag("Triton.Enable", False, help='Flag to enable remote ML inference with the Triton server')

    # Server connection parameters
    tcf.addFlag("Triton.Url", "", help='URL of the Triton server')
    tcf.addFlag("Triton.Timeout", 0.0, help='Timeout of Triton server requests')
    tcf.addFlag("Triton.Port", 0, help='Triton server connection port')
    tcf.addFlag("Triton.UseSSL", False, help='Flag for using SSL to connect to the Triton server')
    tcf.addFlag("Triton.Token", "", help='Authentication token for the Triton server')

    return tcf
