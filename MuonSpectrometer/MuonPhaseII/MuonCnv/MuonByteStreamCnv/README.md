# MuonByteStreamCnv

This area contains common tools for decoding and encoding of Muon ByteStream (`RAW`) data. It's a common project for all the systems (MDT, RPC, TGC, NSW) with the needed level of specialization.

The idea would be to have a common decoder for online and offline. For the online, this is made available via `DetCommon` releases (lighter, for P1 needs) so that it can be used in `MoonPy` (see [here](https://gitlab.cern.ch/kolos/MoonPy), the PhaseII online monitoring framework replacing GNAM) via built-in python bindings (via `ROOT`/`cppyy` logic). For the offline, the several decoder classes will be available for later filling of `RDO` containers (provided in another package).

Additionally, there will be an area with all the ingredients for performing the encoding: starting from `RDO` containers of data or simulated MC, the encoding will produce the `RAW` data, which can be used for testing and commissioning purposes. The encoding will be done in a common way, with the system-specific logic being implemented in the system-specific classes.

## Structure

The present area is structured in the following way (plus `MuonByteStreamNtuple`, the `RNTuple` output of the dumper applications) (decoding and encoding of a system share the data format description, so they live in the same package):
- `MuonCommonByteStream`: contains the common tools, for both decoding and encoding: the decoder and encoder base classes, the common interface for the eformat library, the way to slice, process and write bytestreams, handle the `ROB/ROD` fragments, errors, etc. This is the common part for all the systems, and it should be as much as possible independent of the actual system (MDT, RPC, TGC, NSW). This area will also contain a common algorithm for error counting/monitoring purposes as well, which can be used by all the systems.
- `Muon{NSW,MDT,TGC,RPC}ByteStream` (to come): will contain the specialization of the common tools for the `NSW`, `MDT`, `TGC` and `RPC` systems, respectively, including `L1` readout eventually. This is where the actual decoding and encoding of the bytestream data happens, and where the system-specific logic is implemented. Every system is supposed to come with a dedicated set of tests applications for debugging, exploring and converting in simple `RNTuple`s the `RAW` data for commissioning and calibration purposes, and with round-trip tests, i.e. encoding and decoding the same data.

The decoders are built both offline (Athena) and online (tdaq, e.g. for `MoonPy`); the encoders only offline. Both are plain C++ (no Athena dependency): the Athena algorithms/tools (RDO filling, encoding from RDOs) will wrap them in other packages.

The encoders start from the content of the `RDO`s (the electronics view: channels and values in counts, as decoded from `RAW` data), not from the digits (the detector view, in physical units). The digit -> RDO conversion (calibration, readout time window, ...) is the existing digitization step (e.g. `MM_DigitToRDO`/`STGC_DigitToRDO` for the NSW, which also follow the Phase-II digitization), so the encoder is the inverse of the decoding into RDOs.

Note: class names are still subject to change as this is still a WIP.

## Current status

Namespaces: `MuonR4::bs` for the common part, `MuonR4::bs::<system>` (e.g. `MuonR4::bs::nsw`) for the system-specific packages to come.
Every package has a `CMakeLists.txt_offline` (Athena) and a `CMakeLists.txt_online` (tdaq), with `CMakeLists.txt` being a symlink to the offline one.

### `MuonCommonByteStream`
- `BitSlicing.h`: `bit_slice`, `decode_and_advance`, `decode_at_loc`, `sumBits`, ... **Convention: bits are numbered MSB-first** (bit 0 is the MSB of the first word). Data formats are described as ordered lists of field sizes, read sequentially; `static_assert(sumBits({...}) == 32)` checks that a word is fully described.
- `BitWriter.h`: the inverse of `BitReader` (`write`, `skip`, `padTo`, `writeWords`), MSB-first, with the same field-size lists; values not fitting in their field throw.
- `BitReader.h`: sequential reader (`read`, `peek`, `skip`, `seek`) keeping the data span and the read pointer together; reading beyond the end throws `DecodeException(CommonError::OutOfRange)`.
- `Checksum.h`: parity, 8-bit one's-complement checksum (the carry is added back until none is left; the Run-3 code did it twice only, which is not enough for packets longer than 257 bytes), 16-bit xor CRC.
- `DecodeError.h`: errors are `std::error_code`s. The common part defines `CommonError` (FELIX header, ROB check, leftover words, ...); every system defines its own enum in its own package (see the example in the header). `DecodeError` holds the recorded errors/warnings, `DecodeException` is thrown by the elink decoders. std-only (no ERS).
- `FelixHeader`: the 2-word FELIX header; the length is in bytes for VMM data and in words for trigger processor data (`LengthUnit`).
- `ElinkBase : FelixHeader`: base for all FELIX-framed elinks (packet/payload spans, `nwords()`); the systems derive their elink types from it.
- `RobDecoderBase`: owns the loop over the ROD data. The derived decoder implements `decodePacket()`; errors are handled uniformly through `DecodeException::wordsToSkip()` (stop / skip the FELIX packet / skip N words) and collected in `errors()`.
- Encoding: `FelixHeader::encode`; `RobEncoderBase` (offline only, as `RobFragmentBuilder`), mirror of `RobDecoderBase`: the derived encoder holds the input of the event and adds its elink packets (`addPacket`, the base writes the FELIX header); only the ROD data words are produced, per ROD source id, also for RODs without data. Input anomalies the encoder can recover from (e.g. a value clamped to its field) are collected in `warnings()`, for the caller to report (the encoders do not log). In Athena they go to the `FullEventAssembler` (`getRodData`), which adds the ROB/ROD headers; `makeRobFragment` (`RobFragmentBuilder.h`) does the same for standalone use and round-trip tests.
- `ByteStreamFileLoop` and the `muon_bs_dump` example application (event/ROB headers and raw words of muon ROBs). With `-o out.root` it writes an `RNTuple` (`MuonBS`, one entry per event: event header, ROB and ROD headers with their status words, raw ROD words with `-r`); `-q` disables the printout.

### `MuonByteStreamNtuple`
- `NtupleFields.h`: header-only `RNTuple` field groups shared by the dumper applications of all the systems (`EventFields`, `RobFields` for the ROB and ROD headers, `ErrorFields` for the `DecodeError`s of any system); the system dumpers add their own groups next to them. **ROOT is only used by this package and by the applications**: the decoder/encoder libraries do not depend on it (online/`cppyy` use).

## Requirements for the systems

- When making changes to your `RAW` data format, make sure you are not breaking backward compatibility (at least during production!): ideally this is achieved by having versioning in your data format, so that the decoder can handle different versions of the data format. If this is not possible, make sure to update the decoder accordingly and to communicate the changes to the other systems and to the online/offline teams.
