# xAODMuonRawData

xAOD event data model of the Phase-II muon raw data objects (RDOs). **Draft.**

It replaces the legacy RDO classes (`MuonRDO`: `Muon::MM_RawDataContainer`, `Muon::STGC_RawDataContainer`,
`MdtCsmContainer`, `RpcPadContainer`, `TgcRdoContainer`) and, eventually, the RDOs of the legacy
`Event/xAOD/xAODMuonRDO` package (`xAOD::NRPCRDO`). The package name differs from that one only to avoid
the clash: the naming follows `xAODMuonPrepData` (PrepRawData -> PrepData, RawData -> RawData).

## Content

| Class | Container (StoreGate) | Status |
|---|---|---|
| `xAOD::MuonRDO` | `xAOD::MuonRDOContainer` (views only) | common base of all RDOs |
| `xAOD::MuonRobHeader` | `xAOD::MuonRobHeaderContainer` + aux | per-ROB information |
| `xAOD::MmRDO` | `xAOD::MmRDOContainer` + aux | draft, content fixed |
| `xAOD::sTgcRDO` | `xAOD::sTgcRDOContainer` + aux | draft, content fixed |
| `xAOD::MdtRDO`, `xAOD::RpcRDO`, `xAOD::TgcRDO` | none | placeholders, format to come |

## Design

### What is an RDO

One RDO = one hit of one readout channel, as sent by the readout, **in counts** (no calibration, no
time in ns or charge in electrons: that is the RDO -> PRD step). It is the input of the bytestream
encoding (RDO -> RAW) and the output of the decoding (RAW -> RDO) and of the digitization (digit -> RDO).
The legacy dual mode (`timeAndChargeInCounts()`) is dropped.

### Common base: `xAOD::MuonRDO_v1`

Abstract (`technology()` is pure virtual, implemented by the concrete classes, not stored). Common fields:

- `identifierHash()`: offline detector element hash (`MuonIdHelper` detector element hash, i.e. the
  readout element, as `identifierHash()` of the Phase-II PRDs). The channel inside the element is given
  by the technology fields (e.g. MM: `gasGap()` + `channel()`). Full `Identifier`s are not stored.
- `status()`: 16 quality flags. Bits 0-7 common (`MuonRDO::Flag`: `ParityError`, `DecodingError`,
  `Saturated`, `Masked`, `BadRob`), bits 8-15 technology specific (e.g. the NSW `neighbor()`).
  `isGood()` = no parity/decoding error, not masked and from a valid ROB.

The ROB of a hit is **not stored**: like the online coordinates of the channel, it follows from the
offline identifier through the cabling (and the readout configuration), which is what the encoding
(RDO -> RAW) uses. The seeded access does not need it either: the ROBs to decode come from the region
selector, the hits are then accessed by `identifierHash()`. The decoding flags the hits of a ROB that is
not valid with `BadRob`, so the per-ROB quality is available on every hit without a lookup.

A `xAOD::MuonRDOContainer` (`DataVector<MuonRDO_v1>`) can be a **view** over the RDOs of all the
technologies (`DATAVECTOR_BASE` is declared for each concrete class), e.g. for common monitoring. It
has no aux container: the RDOs are owned by the technology containers.

### Per-ROB information: `xAOD::MuonRobHeader_v1`

An xAOD container cannot hold persistent container-level fields (only per-element aux variables), so
the information common to a ROB/event (source ID, ROD L1ID/BCID, ROB/ROD status words, decoding
outcome) is **not** repeated per hit nor put on the container: it is a separate container with one
element per ROB, written next to each technology RDO container (e.g. `MmRDOs` + `MmRobHeaders`).

- `sourceId()`, `technology()`, `l1Id()`, `bcId()`, `robStatus()`, `rodStatus()`, `nRDOs()`
- `flags()`: bits 0-15 common (`MuonRobHeader::Flag`: `Missing`, `BadRobStatus`, `BadRodStatus`,
  `L1IdMismatch`, `BcIdMismatch`, `Truncated`, `DecodingError`, `ChecksumError`), bits 16-31
  technology specific. `isValid()` = no flag set.
- The event validity of a technology = all its ROB headers valid (and none `Missing`).

### MM and sTGC

The VMM content does not change for Phase-II, so the classes are already filled:

- `MmRDO`: `gasGap`, `channel` (strip), `tdo`, `pdo`, `relBcId`, `neighbor()` (tech flag 0)
- `sTgcRDO`: as MM + `channelType()` (`Pad`/`Strip`/`Wire`, same values as `sTgcIdHelper`)

Mapping from the legacy RDOs: MM `time()` -> `tdo()`, `charge()` -> `pdo()`, `relBcid()` -> `relBcId()`;
sTGC `tdo()` -> `tdo()`, `charge()` -> `pdo()`, `bcTag()` -> `relBcId()`, `isDead()` -> `Flag::Masked`;
the `Identifier` -> `identifierHash()` + `gasGap()` (+ `channelType()`) + `channel()`.
The online coordinates (elink, VMM, VMM channel) are not stored: they follow from the cabling.

### Container order and access (`MuonRawDataHelpers.h`)

Contract of every producer (digit -> RDO, RAW -> RDO), not checked at runtime:

- **RDO containers sorted by `identifierHash()`** (`xAOD::sortByIdentifierHash()` before recording).
  The hits of one detector element are then contiguous, and accessed with `xAOD::ChamberViewer`
  (`xAODMuonViews`), as for the PRDs (per detector element: the module mode needs `identify()`, not
  available on the RDOs):
  - `next()`: sequential loop over all the chambers
  - `loadView(hash)`: the hits of one element by binary search, O(log N). For random access to selected
    chambers (e.g. RoI-driven in the HLT).
- **ROB header containers sorted by `sourceId()`** (`xAOD::sortBySourceId()`):
  - `xAOD::findRobHeader(headers, sourceId)`: the header of a ROB (binary search, `nullptr` if absent)

`xAOD::isSortedByIdentifierHash()` / `xAOD::isSortedBySourceId()` check the order (a full pass: for
tests and debugging). Tests: `ut_xAODMuonRawData` (interface), `ut_xAODMuonRawDataHelpers` (sorting
with the aux data, `ChamberViewer` sequential and random access on the sorted RDOs, ROB header lookup).

### Aux variable names

`<prefix><name>`: `MuonRdo_` for the common `MuonRDO` variables (same name and type in every
technology, so they can be read through the base class), `MmRdo_` / `sTgcRdo_` for the technology
ones, `MuonRob_` for the ROB headers.

## To do

- `xAODMuonRawDataAthenaPool` (POOL converters) to write/read the containers
- MDT, RPC, TGC content when the Phase-II formats are defined (+ BI RPC from `xAOD::NRPCRDO`)
- NSW trigger processor RDOs (today `xAOD::NSWTPRDO`, `xAOD::NSWMMTPRDO`)
- Producers/consumers: digit -> RDO, RAW <-> RDO (`MuonByteStreamCnv` + `MuonNSW_CnvToolsR4`), RDO -> PRD
- HLT: if the RDOs are decoded inside EventViews with a shared cache (as the legacy
  `IdentifiableContainer` + `*_Cache`), a cache layer on top of the flat containers is needed
