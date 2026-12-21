# ML particle flow via Triton

eflowRec can run a machine-learned particle flow model (currently GLOW) in place
of its cell-level track–cluster matching and charged-shower subtraction. The
model runs in an [NVIDIA Triton](https://github.com/triton-inference-server/server)
inference server: Athena sends each event's tracks and topoclusters to the
server and turns the returned particles into charged and neutral FlowElements.

The ML particle flow runs in an algorithm of its own (`PFMLAlgorithm`) with its
own output containers, so it can run next to the classical particle flow in the
same job. It is **off by default**, and the classical particle flow is unchanged
whether or not it runs.

This page has three parts: **[Using it](#1-using-it)**,
**[What changes in the reconstruction](#2-what-changes-in-the-reconstruction)**
and **[The model contract](#3-the-model-contract)**.

---

## 1. Using it

Select the model by its Triton name:

```python
flags.PF.Triton.model = "glow"
```

or `PF.Triton.model=glow` on the command line of a script that calls
`flags.fillFromArgs()`, such as the standard
`PFRunESDtoAOD_WithJetsTausMET_mc21_13p6TeV.py`, or
`--preExec 'flags.PF.Triton.model="glow"'` with a transform. The AOD then holds
both the classical FlowElements (`JetETMiss*ParticleFlowObjects`, with jets, MET
and taus built from them) and the ML ones (`MLPF*ParticleFlowObjects`).

The job needs a Triton server serving the model at
`PF.Triton.url:PF.Triton.port` (default `localhost:8001`). On port 8001,
`TritonToolCfg` checks at configuration that the model is ready (over HTTP on
port 8000); on other ports it does not check, and a missing server shows up at
the first event. To start a server on this machine from the model's image (for
GLOW, currently in a development area:
`/cvmfs/atlas.cern.ch/repo/sw/database/GroupData/dev/eflowRec/MLPF/containers/glow-triton/2026-10-22/glow-triton-slim-20261022.sif`):

```bash
apptainer run --pid <image> --http-port 8000 --grpc-port 8001 --metrics-port 8002 &
curl -s -o /dev/null -w '%{http_code}\n' localhost:8000/v2/models/glow/ready   # 200 when ready
```

The server serves any number of jobs, one inference request per event. It runs
on CPU; `apptainer` is available on lxplus and inside `setupATLAS` containers.
GLOW is a hepattn MaskFormer trained on Run-4 zero-pileup dijets with clusters
at |η| < 3.0, under evaluation and **not** validated for production.

### Flags

| Flag | Default | Meaning |
|---|---|---|
| `PF.Triton.model` | `""` | Triton name of the model; `""` = no ML particle flow |
| `PF.Triton.url` | `localhost` | server host |
| `PF.Triton.port` | `8001` | server gRPC port |
| `PF.useClassicalPF` | `True` | `False` runs only the ML particle flow; this is a configuration error without a model. The consumers of `JetETMiss*` (jets, MET, taus, lepton links) are configured elsewhere and have to be switched off as well. |

### When it fails

| Message | Fix |
|---|---|
| `No running triton server found at http://host:8000/` | No server on that host and port; start one (see above). |
| `The glow model is not ready for inference on host` | The server is still loading, or serves another model; check its log. |
| `Input cluster … lacks CENTER_MAG or CENTER_LAMBDA, or EM_PROBABILITY on its LC-calibrated sister cluster` | The input topoclusters miss moments the model needs; check their reconstruction. |
| `Model output violates the PFML output contract: …` | The model's reply does not follow [the contract](#3-the-model-contract). |

---

## 2. What changes in the reconstruction

With a model selected, `PFCfg.getPFMLAlgorithmCfg` adds `PFMLAlgorithm` next
to the classical chain (`PFCfg.getOfflinePFAlgorithm`, which stays as it is):

| | classical | ML |
|---|---|---|
| tracks | `eflowRecTracks` (`PFTrackSelector`), shared | same, only read |
| clusters | `CaloTopoClusters`, copied by the cluster selector | the same originals, only read, no copies |
| PF algorithm | `PFAlgorithm`: matching, subtraction, split-shower recovery, moments, LC calibration | `PFMLAlgorithm`: `PFMLTool` |
| intermediate containers | `eflowCaloObjects`, `PFCaloCluster`, `eflowRecClusters` | none |
| output | `JetETMiss{Charged,Neutral,LCNeutral}ParticleFlowObjects` | `MLPF{Charged,Neutral}ParticleFlowObjects` |

The ML particle flow only reads what it shares with the classical chain, so
each chain's output is the same whether the other one runs or not.

`PFMLAlgorithm` runs the standard PF tools (`IPFBaseTool`) on the standard
`PFData`, like `PFAlgorithm`, but without the cluster selector: the model does
not modify clusters (it shares their energy between particles through
weights), so no copies are made. `PFData::tracks` are filled as in
`PFAlgorithm`; `PFData::inputClusters` points to the original clusters, and
`PFData::{charged,neutral}FlowElements` to the output containers, which
`PFMLAlgorithm` records, pt ordered, after the tools have run. Its tool list is
`PFMLTool` alone, one inference request per event: no moment calculator, no LC
(local hadron calibration) step. A calibration of the ML particles, if one is
needed, is one more tool after `PFMLTool`, working on the output containers.
`PFData::clusters` and `PFData::caloObjects` stay empty, so classical tools put
into this tool list by mistake (`PFMomentCalculatorTool`, `PFLCCalibTool`) fail
at the first event.

`PFMLTool` sends the clusters inside the model's acceptance (EM-scale energy
≥ 0 and |η| ≤ `ClusterEtaAbsMax`, 3.0 for GLOW), and makes one FlowElement per
returned particle: charged if the particle has at least one track, neutral
otherwise. The two containers have the layout of the classical ones, and
their fields keep the meaning they have there as far as the model allows. The
tables list all of them, and where they differ.

### Content of the ML FlowElement containers

**`MLPFChargedParticleFlowObjects`**, compared to
`JetETMissChargedParticleFlowObjects`:

| Variable | classical | ML |
|---|---|---|
| p4 | the track's pt, η, φ and mass | the model's pt, η, φ; mass = the pion mass for each linked track |
| charge | the track's | summed over the linked tracks |
| track links (`chargedObjectLinks`) | one track | the tracks the model gives the particle: one or more |
| cluster links and weights (`otherObjectLinks`) | the clusters the track's shower was subtracted from; weight = the energy subtracted from the cluster; highest weight first; the link is to the LC-calibrated sister cluster where there is one | the clusters the model gives the particle; weight = the fraction it gets × the cluster's EM-scale energy; same order and link |
| `TracksExpectedEnergyDeposit` | the energy the track is expected to deposit in the calorimeter: the reference E/p × the track momentum | the sum of the cluster weights: the EM-scale calorimeter energy the model gives the particle. It is the model's assignment for this event, not an expectation from a reference |
| `IsInDenseEnvironment` | set | not set: the model makes no such decision |
| `PFMLClassId`, `PFMLScore` | not set | the model's class index and score |
| `FE_ElectronLinks`, `FE_PhotonLinks`, `FE_MuonLinks`, `FE_TauLinks` | set by the association algorithms | not set: these algorithms do not run on the ML containers |
| `PF.addCPData` and `PF.EOverPMode` variables | optional | not available |

**`MLPFNeutralParticleFlowObjects`**, compared to
`JetETMissNeutralParticleFlowObjects`:

| Variable | classical | ML |
|---|---|---|
| p4 | the cluster after subtraction, at the EM scale | the model's pt, η, φ, mass 0: its estimate of the particle, not an EM-scale cluster energy |
| charge | 0 | 0 |
| cluster links and weights (`otherObjectLinks`) | one cluster, no weight; the link is to the LC-calibrated sister cluster where there is one | the clusters the model gives the particle; weight = the fraction of the cluster's energy it gets; highest weight first; same link |
| cluster moments `CENTER_MAG`, `CENTER_LAMBDA`, `SECOND_R`, `SECOND_LAMBDA`, `ISOLATION`, `N_BAD_CELLS`, `BADLARQ_FRAC`, `AVG_LAR_Q`, `AVG_TILE_Q`, and `TIMING` | of the cluster after subtraction | of the highest-weight cluster, as reconstructed |
| `LAYERENERGY_<sampling>`, `LAYERENERGY_TILE0`, `ENG_POS`, `ENG_BAD_CELLS` | of the cluster after subtraction | of the highest-weight cluster, multiplied by the fraction of it the particle gets, so that FlowElements sharing a cluster do not count its energy twice |
| `EM_PROBABILITY` | of the cluster after subtraction | of the highest-weight cluster's LC-calibrated sister (see below) |
| `PFMLClassId`, `PFMLScore` | not set | the model's class index and score; -1 for pass-through clusters |
| `FEShowerSubtractedClusterLink` | the cluster after subtraction (not written to the AOD) | not set: clusters are not modified |
| `FE_ElectronLinks`, `FE_PhotonLinks`, `FE_MuonLinks`, `FE_TauLinks` | set by the association algorithms | not set |
| calibration-hit truth moments, `PF.addCPData` variables | optional | not available |

For GLOW, `PFMLClassId` is 0 charged hadron, 1 electron, 2 muon, 3 neutral
hadron, 4 photon, and `PFMLScore` is the probability that the particle exists.
Whether a FlowElement is charged or neutral follows from its track links, not
from the class. Both containers are pt ordered, as the classical ones. There
is no ML counterpart of `JetETMissLCNeutralParticleFlowObjects`: the ML
neutral FlowElements exist at one scale, the model's.

Clusters outside the acceptance pass through as neutral FlowElements with the
content of classical ones (EM-scale p4, one link with weight 1, unscaled
cluster information) and `PFMLClassId` -1, so that the ML containers cover
the whole calorimeter, as the classical ones do: without them, jets and MET
built from the ML FlowElements would miss everything beyond |η| = 3.0. Clusters the model receives but assigns to
no particle get no FlowElement: that is the model's decision.

`EM_PROBABILITY`, the LC classifier's estimate that a cluster is
electromagnetic, is made by the LC classification, so `PFMLTool` reads it from
the cluster's LC-calibrated sister (`CaloCalTopoClusters`, via the sister link),
for the model input and for the neutral FlowElements. GLOW uses it, not
`ENG_FRAC_EM`, as its EM-fraction input, since its training data did.

**No jets, MET or taus from the ML particle flow yet.** These are built from
the classical containers only. Building them from the ML FlowElements needs a
jet-input configuration for ML particle flow, which is left to a follow-up;
that includes whether the charged-particle E/p weighting of
`CorrectPFOTool`/`WeightPFOTool` makes sense for a model that predicts the
charged kinematics itself.

---

## 3. The model contract

**One inference request is one event** (`max_batch_size: 0`). `PFMLTool` sends
(all float, one row per track or cluster; GeV, radians, mm):

- tracks: `TRACKS_PT`, `TRACKS_ETA`, `TRACKS_PHI`, `TRACKS_D0`, `TRACKS_Z0`,
  and the extrapolated position `TRACKS_EMB1_ETA`, `TRACKS_EMB1_PHI`,
  `TRACKS_EME1_ETA`, `TRACKS_EME1_PHI` (`-999` = layer not reached);
- clusters (EM scale): `TOPOCLUSTERS_E`, `TOPOCLUSTERS_PT`, `TOPOCLUSTERS_ETA`,
  `TOPOCLUSTERS_PHI`, `TOPOCLUSTERS_NUM_CELLS`, `TOPOCLUSTERS_CENTER_MAG`,
  `TOPOCLUSTERS_CENTER_LAMBDA`, `TOPOCLUSTERS_EM_PROBABILITY`.

These are the inputs GLOW uses. The contract is not frozen: a model that needs
more inputs means adding them to `PFMLTool` and to the `config.pbtxt` of every
model served with it (as `optional: true` where unused).

The reply is a list of particles and two edge lists (COO) linking them to the
input rows:

| Output | Type, shape | Meaning |
|---|---|---|
| `PFML_PARTICLES_P4` | float [nP, 4] | pt [MeV], η, φ, mass [MeV] |
| `PFML_PARTICLES_CLASS` | int64 [nP] | the model's class index, or -1 |
| `PFML_PARTICLES_SCORE` | float [nP] | confidence, or -1 |
| `PFML_TRACK_EDGES` | int64 [nEt, 2] | (particle, track) membership |
| `PFML_CLUSTER_EDGES` | int64 [nEc, 2] | (particle, cluster) |
| `PFML_CLUSTER_EDGE_WEIGHT` | float [nEc] | fraction of the cluster's energy given to the particle |

A particle with at least one track edge becomes a **charged** FlowElement, one
without a **neutral** one. Every particle needs at least one edge, the p4 must
be finite, and the weights fractions in [0, 1]; a reply that breaks the
contract fails the event (`PFMLOutput::parse`, unit tested in
`test/PFMLOutput_test.cxx`). Thresholding is the model's job: return only the
particles to reconstruct.

Another model with this contract is used by serving it and setting
`PF.Triton.model` to its Triton name; if its cluster acceptance differs, set
`PFMLTool.ClusterEtaAbsMax`. Make the model tree of its image world-readable
(`chmod -R a+rX`), and test the image standalone first:

```bash
apptainer run --pid my-model-image --http-port 18100 --grpc-port 18101 --metrics-port 18102 &
curl -s -o /dev/null -w '%{http_code}\n' localhost:18100/v2/models/<model_name>/ready   # 200
```

then run Athena with `PF.Triton.port=18101` (not checked at configuration, see
above).

### Where the code lives

| Piece | Location |
|---|---|
| Flags | `eflowRec/python/PFConfigFlags.py` (`PF.Triton.*`, `PF.useClassicalPF`) |
| Configuration | `eflowRec/python/PFCfg.py` (`getPFMLAlgorithmCfg`, `getPFTritonTool`), `eflowRec/python/PFRun3Config.py` |
| Algorithm | `eflowRec/src/PFMLAlgorithm.{h,cxx}` |
| Inputs, FlowElements | `eflowRec/src/PFMLTool.{h,cxx}` |
| Output contract | `eflowRec/src/PFMLOutput.h` |
| Tests | `eflowRec/test/PFMLOutput_test.cxx`, `eflowRec/test/PFMLConfig_test.py` |
| Triton client, health check | `Control/AthTriton/AthTritonComps` (`TritonTool`, `TritonToolCfg`) |
