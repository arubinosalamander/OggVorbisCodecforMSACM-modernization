# Mode 3 external profile experiment

Tags: DES, EXP, TST | Owner: `docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md` | Updated: 2026-12-30

**Status: implemented in the shared bridge, `vorbis.exe`, and the FFmpeg 9.1 codec adapter.** The default fixed-table behavior is unchanged. Linux FFmpeg runtime, Windows MFT/CLI, and DirectShow regression workflows have passed. The Windows x64 release/package workflow has passed, including MFT/CLI, DirectShow, FFmpeg package, and release assembly checks.

This supersedes the identifier/provenance/assignment direction in [MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md](MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md) for the experimental file-I/O path.

## Goal and boundary

Keep identifier/profile-table lookup as the default, while providing an explicitly selected experimental path for file encoding and decoding. It must not affect DirectShow, MFT operation, or default FFmpeg/CLI behavior.

The external file carries **one selected profile's complete Vorbis header bundle**: Identification, Comment, and Setup Header packets serialized in Ogg pages. This is the per-profile bundle already returned by the current table lookup and held in `Encoder::headers`. It is not the complete profile table and contains no project-specific profile number, generation identifier, or encoder-selection provenance.

The sidecar is required for decoding in this mode. Losing it means the encoded Mode 3/3+ file is not decodable through this experimental path. The feature is limited to Mode 3/3+: Mode 1 retains in-band headers and Mode 2 retains its WAVEFORMATEX header mechanism.

## Operating paths

| Area | Default path | Experimental external-profile path |
|---|---|---|
| Profile choice | Existing format identifier and fixed table | Active encoder selects a profile using its current selection logic |
| Encode | Existing RC3/upstream behavior | Encode normally; export the exact header bundle actually used |
| Decode | Resolve profile through the matching fixed table | Load the selected profile's header bundle; do not consult a profile table |
| Failure fallback | Existing behavior | No fallback if the file is absent, malformed, or incompatible |
| DirectShow / MFT | Existing fixed-table behavior | Unsupported; no behavior change |

The product tree continues to default to the fixed RC3 table generated from `dump.inl`. The upstream workspace continues to default to its build-generated table from vendored libvorbis 1.3.7. The external option bypasses the product decoder's table only when explicitly requested and does not change the encoder implementation.

For default Mode 3/3+ encoding, the requested bitrate is mapped to the nearest supported quality index and output WAVE metadata uses that profile's canonical average-bytes-per-second table key. This prevents a high requested bitrate from being written as a lookup key that the fixed table cannot resolve. The FFmpeg adapter obtains the canonical key from the bridge and updates its output bitrate metadata; the MFT/CLI path already uses the same profile matrix.

## External profile file

This is the canonical interchange representation for the repair product as well. Mode 1 Repair and Mode 3 Repair must read and write this exact representation; no second profile file format is introduced. Mode 2 WAVE embeds the same bytes after its 8-byte legacy version prefix, while external sidecar files do not contain that prefix.

The file contains exactly one profile's complete three-header Ogg-page bundle, not the full profile table.

- `Encoder::headers` contains the complete header pages produced from the three packets returned by `vorbis_analysis_headerout`.
- Fixed Mode 3 table entries are also complete header bundles accepted by the existing `Decoder` constructor.
- Export `Encoder::headers` byte-for-byte and pass the loaded bytes to the existing out-of-band decoder initialization path.

Do not reduce the sidecar to only the Setup Header packet. The Identification Header carries essential stream parameters, including channels, sample rate, and block-size exponents; the Comment Header is also part of the three-header initialization contract. Keeping the complete bundle avoids synthetic headers and assumptions about values not carried in the Setup Header alone.

No project-specific profile ID, library version, table generation, or selection-algorithm ID is required. The sidecar is an explicit dependency; automatic sidecar discovery and embedding in the media file are not part of this design.

The loader enforces a 1 MiB maximum, validates Ogg page framing and the three Vorbis headers, and rejects malformed or mismatched input. Sidecar writes use a temporary file and replacement/rename where supported.

## Encode behavior

1. User explicitly enables profile export and supplies an output path.
2. The selected encoder performs its normal profile selection and initializes Vorbis.
3. The encoder creates its ordinary three-header Ogg-page bundle in `Encoder::headers`.
4. Audio is encoded normally.
5. Write the exact `Encoder::headers` bytes to the sidecar. A write failure fails the operation; never report successful export with a missing or partial sidecar.

The encoder does not accept a profile as input. It exports the exact profile it selected and used.

## Decode behavior

1. User explicitly enables external-profile input and supplies a sidecar path.
2. Read the complete bounded file and validate Ogg page framing before allocating codec state.
3. Pass the loaded bundle to the existing `Decoder(sample_rate, channels, initial_headers)` initialization path.
4. Require successful parsing of exactly the three expected Vorbis headers and verify that the parsed Identification Header's channel count and sample rate match the media format.
5. Initialize synthesis from the parsed `vorbis_info`; do not call the Mode 3 fixed-table lookup or dynamic profile-selection helper.
6. Any validation or initialization failure is fatal. Never fall back to the RC3 or upstream table.

The existing decoder accepts complete out-of-band header pages and parses all three packets. The implementation uses a bounded sidecar loader and supplies those bytes instead of calling `decoder_headers`; no synthetic headers or new packet-injection API are required.

## Validation and rejection

The sidecar is untrusted input and must be bounded and validated.

### Malformed profile rejection

Reject empty, truncated, oversized, or unreadable files; invalid Ogg capture pattern/version/lacing/page bounds/CRC; invalid BOS or page sequence; header packets not ordered exactly Identification, Comment, Setup; invalid Vorbis header syntax; invalid codebooks/floors/residues/mappings/modes/references; and any libvorbis header-parser or synthesis-initialization failure. Guard integer arithmetic and allocation sizes.

### Format incompatibility rejection

The parsed Identification Header must match the media stream's declared/actual sample rate and channel count. A mismatch is a hard error. Reject unsupported PCM parameters before profile initialization.

### Wrong-but-well-formed profile limitation

In the explicit external-profile experiment, decoder initialization is supplied by the sidecar rather than relying on a profile-table lookup or an in-band header bundle. This is an opt-in extension and must not be generalized to the normal `Vorbis.acm` path: its PCM-to-codec encoder emits in-band Vorbis headers for all six tags. The sidecar-specific stream therefore has no independent profile fingerprint against which an arbitrary external bundle can always be compared. A syntactically valid profile with the same channel count and sample rate may still be wrong and may, in some cases, accept audio packets while producing incorrect PCM.

The implementation rejects all detectable mismatches (format mismatch, invalid headers/setup, synthesis/audio-packet errors, non-finite PCM, invalid granule/stream progression), fails on decoder errors, and never falls back. The bridge test pairs audio with a different valid same-rate/channel profile and records whether header initialization or audio decode rejects it. Perfect detection is not guaranteed without an independent digest in the media format; adding such a digest is outside this experiment.

## Interfaces

Only file workflows in `vorbis.exe` and FFmpeg are in scope.

- CLI: `--profile-out FILE` exports the selected profile; `--profile-in FILE` supplies it for decoding.
- FFmpeg 9.1: encoder/decoder private options `-profile_out FILE` and `-profile_in FILE`.
- Reject these options for Mode 1/1+/2/2+ rather than silently ignoring them.
- Do not allow simultaneous external-profile and future table-override options.
- DirectShow and MFT APIs remain unchanged; no external file I/O is added there.

## Verification evidence

1. **Export fidelity and parity:** bridge, CLI, and FFmpeg tests export the exact `Encoder::headers` bundle and verify external decode parity with the default table path.
2. **Table bypass:** the bridge test uses a requested average of 450000 bytes/s. The raw value is not a fixed-table key; the canonical selected key resolves through the table, while external-profile initialization succeeds using the original value without table lookup.
3. **Malformed and incompatible input:** bridge and front-end tests cover truncated bundles, invalid Ogg framing/signature, oversized sidecars, invalid setup, wrong header count/order, format mismatch, and use with unsupported modes.
4. **Same-format alternate profile:** the bridge test pairs a stream with a different valid same-rate/channel profile and records whether libvorbis rejects it. This is intentionally not treated as a guarantee of perfect mismatch detection.
5. **Default behavior and regression:** RC3 176-profile and upstream 88-profile tests remain green; DirectShow regression passes; fixed-table defaults remain unchanged.
6. **Runtime:** FFmpeg Linux runtime run [52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed sidecar, Mode 1/3 seek, 22050 Hz mono/high-bitrate, and pipe tests. Windows MFT/CLI and DirectShow workflows passed. Windows x64 release/package run [52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) passed MFT/CLI, DirectShow, FFmpeg package, and release assembly checks; release publication was correctly skipped because this was not a release-tag event.

Cross-libvorbis-version encode/decode runs and filesystem fault-injection tests for interrupted writes remain future validation. They are not prerequisites for the current same-build experimental path.

## Implementation status

1. Exact `Encoder::headers` export: implemented.
2. Bounded external header-bundle loader and strict three-header Decoder initialization: implemented.
3. Malformed, format-mismatch, oversized, wrong-mode, and same-format alternate-profile probes: implemented.
4. CLI `--profile-out` / `--profile-in`: implemented and tested.
5. FFmpeg `profile_out` / `profile_in` private options: implemented and Linux-runtime tested.
6. Component documentation: updated.

The default fixed-table paths remain the shipping behavior. The external-profile path is an explicit experimental alternative for file encode/decode only.
