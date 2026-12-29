# Mode 3 external profile experiment

Tags: DES, EXP, TST | Owner: `docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md` | Updated: 2026-12-30

**Status: approved design; core bridge and CLI implementation added on development, FFmpeg codec options added, CI qualification pending.** This supersedes the identifier/provenance/assignment direction in [MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md](MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md) for the experimental file-I/O path. Existing fixed-table defaults are unchanged.

## Goal and boundary

Keep identifier/profile-table lookup as the default, while adding an explicitly selected experimental path for file encoding and decoding. It must not affect DirectShow, MFT operation, or default FFmpeg/CLI behavior.

The external file carries **one selected profile's complete Vorbis header bundle**: Identification, Comment, and Setup Header packets serialized in Ogg pages. This is the per-profile bundle already returned by the current table lookup and held in `Encoder::headers`. It is not the complete profile table and contains no project-specific profile number, generation identifier, or encoder-selection provenance.

The sidecar is deliberately required for decoding in this mode. Losing it means the encoded Mode 3/3+ file is not decodable through this experimental path. This feature is limited to Mode 3/3+: Mode 1 retains in-band headers and Mode 2 retains its WAVEFORMATEX header mechanism.

## Operating paths

| Area | Default path | Experimental external-profile path |
|---|---|---|
| Profile choice | Existing format identifier and fixed table | Active encoder selects a profile using its own current selection logic |
| Encode | Existing RC3/upstream behavior | Encode normally; export the exact header bundle actually used |
| Decode | Resolve profile through the matching fixed table | Load the selected profile's header bundle; do not consult a profile table |
| Failure fallback | Existing behavior | No fallback if the file is absent, malformed, or incompatible |
| DirectShow / MFT | Existing fixed-table behavior | Unsupported; no behavior change |

The product tree continues to default to the fixed RC3 table generated from `dump.inl`. The upstream workspace continues to default to its build-generated table from vendored upstream libvorbis. The external option bypasses either table only when explicitly requested and does not change the encoder implementation.

## External profile file

The file contains exactly one profile's complete three-header Ogg-page bundle, not the full profile table.

- `Encoder::headers` already contains the complete header pages produced from the three packets returned by `vorbis_analysis_headerout`.
- Fixed Mode 3 table entries are also complete header bundles accepted by the existing `Decoder` constructor.
- Export `Encoder::headers` byte-for-byte and pass the loaded bytes to the existing out-of-band decoder initialization path.

Do not reduce the sidecar to only the Setup Header packet. The Identification Header carries essential stream parameters, including channels, sample rate, and block-size exponents; the Comment Header is also part of the three-header initialization contract. Keeping the complete bundle avoids synthetic headers and assumptions about values that are not carried in the Setup Header alone.

No project-specific profile ID, library version, table generation, or selection-algorithm ID is required. A generic wrapper may later add length/checksum framing for robust I/O, but it must not become a profile identity scheme. The initial experiment should reuse the existing complete Ogg header bundle representation.

The sidecar is explicit. Automatic sidecar discovery and embedding in the media file are not part of this design.

## Encode behavior

1. User explicitly enables profile export and supplies an output path.
2. The selected encoder performs its normal profile selection and initializes Vorbis.
3. The encoder creates its ordinary three-header Ogg-page bundle in `Encoder::headers`.
4. Audio is encoded normally.
5. Write the exact `Encoder::headers` bytes to the sidecar. A write failure fails the operation; never report successful export with a missing or partial sidecar.

The encoder does not need to accept a profile as input. It exports the exact profile it selected and used. This matters because current RC3 and upstream encoders select profiles internally.

## Decode behavior

1. User explicitly enables external-profile input and supplies a sidecar path.
2. Read the complete bounded file and validate Ogg page framing before allocating codec state.
3. Pass the loaded bundle to the existing `Decoder(sample_rate, channels, initial_headers)` initialization path.
4. Require successful parsing of exactly the three expected Vorbis headers and verify that the parsed Identification Header's channel count and sample rate match the media format.
5. Initialize synthesis from the parsed `vorbis_info`; do not call the Mode 3 fixed-table lookup or dynamic profile-selection helper.
6. Any validation or initialization failure is fatal. Never fall back to the RC3 or upstream table.

The existing decoder already accepts complete out-of-band header pages and parses all three packets. Implementation therefore needs a bounded sidecar loader and an explicit selection path that supplies those bytes instead of calling `decoder_headers`. No synthetic Identification/Comment headers or new packet-injection API are needed.

## Validation and rejection

The sidecar is untrusted input and must be bounded and validated.

### Malformed profile rejection

Reject empty, truncated, oversized, or unreadable files; invalid Ogg capture pattern/version/lacing/page bounds/CRC; invalid BOS or page sequence; header packets not ordered exactly Identification, Comment, Setup; invalid Vorbis header syntax; invalid codebooks/floors/residues/mappings/modes/references; and any libvorbis header-parser or synthesis-initialization failure. Guard integer arithmetic and allocation sizes. Define a conservative maximum sidecar size above every supported generated bundle and check the actual file size before allocation.

### Format incompatibility rejection

The parsed Identification Header must match the media stream's declared/actual sample rate and channel count. A mismatch is a hard error. Reject unsupported PCM parameters before profile initialization.

### Wrong-but-well-formed profile limitation

Mode 3/3+ omits the header bundle from the compressed audio stream. Therefore the stream contains no independent profile fingerprint against which an arbitrary external bundle can always be compared. A syntactically valid profile with the same channel count and sample rate may still be wrong and may, in some cases, accept audio packets while producing incorrect PCM.

The implementation must reject all detectable mismatches (format mismatch, invalid headers/setup, synthesis/audio-packet errors, non-finite PCM, invalid granule/stream progression), fail immediately on decoder errors, and never fall back. Add negative tests pairing a stream with a different valid profile of the same rate/channels; record whether libvorbis rejects it or whether the mismatch is intrinsically undetectable.

Do not claim perfect detection of every wrong-but-well-formed same-format profile unless the media format is later extended with an independent profile digest. Such a digest is outside this experiment and must not be introduced as a hidden profile identifier.

## Interfaces

Only CLI and FFmpeg file workflows are in scope.

- CLI: explicit encode-side profile-output path and decode-side profile-input path. Exact option spelling is an implementation decision.
- FFmpeg: `profile_out=FILE` is the encoder private option; `profile_in=FILE` is the decoder private option. Select the `ovcm` codec explicitly when passing these options.
- Reject these options for Mode 1/1+/2/2+ rather than silently ignoring them.
- Do not allow simultaneous external-profile and future table-override options.
- DirectShow and MFT APIs remain unchanged; no external file I/O is added there.

Write sidecars through a temporary file followed by atomic replace/rename where supported. The media output and sidecar form a pair; report failure if either required output cannot be completed.

## Verification plan

1. **Export fidelity:** for every supported Mode 3 and 3+ profile in the RC3 and upstream matrices, export and compare byte-for-byte with `Encoder::headers`.
2. **External decode parity:** encode normally; decode through the default fixed-table path and through the exported bundle. Require identical PCM for profiles matching the active table.
3. **No-table proof:** use a test seam with table lookup disabled/unavailable and verify that a valid external bundle still initializes and decodes.
4. **Selection changes:** produce a sidecar with one encoder implementation and decode with the corresponding supported decoder without profile indices or selection-algorithm metadata.
5. **Malformed inputs:** empty, truncated, invalid Ogg capture/version/lacing/CRC, wrong header order, missing header, oversized file, invalid setup, and read failure must fail cleanly without crash, hang, excessive allocation, or fallback.
6. **Format mismatch:** a valid bundle with different channel count or sample rate must be rejected.
7. **Different valid profile, same format:** pair a stream with another valid same-rate/channel bundle and record exact parser/synthesis behavior; do not assume guaranteed mismatch detection.
8. **Sidecar lifecycle:** missing file, unwritable output, interrupted write, replacement, and sidecar deletion.
9. **Regression:** default behavior remains byte-for-byte and PCM-identical; existing RC3 176-profile and upstream 88-profile tests remain green; DirectShow tests remain unchanged.

## Implementation order

1. **Implemented in development:** expose/export existing `Encoder::headers` without changing its current Ogg header output.
2. **Implemented in development:** bounded external header-bundle loading and strict three-header Decoder initialization, with table lookup bypassed.
3. **Implemented in development:** bridge parity, truncation, signature, size-limit, format-mismatch, wrong-mode, and same-format alternate-profile probes.
4. **Implemented in development:** CLI `--profile-out` / `--profile-in` options.
5. **Implemented in development:** FFmpeg `profile_out` / `profile_in` private options and runtime test cases.
6. **In progress:** execute the MFT/CLI, FFmpeg Linux/Windows, and DirectShow regression workflows; resolve any failures before claiming the feature validated.

Current implementation status: the shared Decoder now rejects packets beyond the three supplied initialization headers; the C bridge can export the encoder's exact header bundle and create a decoder directly from an external bundle; `vorbis.exe` exposes `--profile-out`/`--profile-in`; the FFmpeg 9.1 adapters expose `profile_out`/`profile_in`. These changes are not qualified until the MFT/CLI, FFmpeg Linux runtime, FFmpeg Windows package, and DirectShow regression workflows pass. The default fixed-table paths remain the shipping behavior.
