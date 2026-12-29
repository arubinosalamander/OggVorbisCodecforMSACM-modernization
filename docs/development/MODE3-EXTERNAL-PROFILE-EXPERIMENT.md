# Mode 3 external profile experiment

Tags: DES, EXP, TST | Owner: `docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md` | Updated: 2026-12-30

**Status: approved design; implementation not yet present.** This document supersedes the identifier/provenance/assignment direction in [MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md](MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md) for the experimental file-I/O path. It does not change the existing fixed-table defaults.

## Goal and boundary

Keep the existing identifier/profile-table behavior as the default, while adding an explicitly selected experimental path for file encoding and decoding. The experiment must not affect DirectShow, MFT operation, or default FFmpeg/CLI behavior.

The external file carries the **selected Vorbis profile itself**: the raw Vorbis Setup Header packet (packet type 5, `vorbis` signature, and setup payload). It does not carry the complete profile table, a profile number, a generation identifier, or encoder-selection provenance. The sidecar is deliberately required for decoding in this mode; losing it means the encoded Mode 3/3+ file is not decodable through this experimental path.

This is a Mode 3/3+ feature. Mode 1 retains its in-band headers and Mode 2 retains its WAVEFORMATEX header mechanism.

## Two independent operating paths

| Area | Default path | Experimental external-profile path |
|---|---|---|
| Profile choice | Existing format identifier and fixed table | The active encoder selects a profile using its own current selection logic |
| Encode setup | Existing RC3/upstream behavior | Encode normally; export the exact Setup Header packet emitted by that encoder |
| Decode setup | Resolve profile through the matching fixed table | Read the Setup Header packet from the explicitly supplied file; do not consult a profile table |
| Failure fallback | Existing behavior | No fallback to a table if the file is absent, malformed, or incompatible |
| DirectShow | Existing fixed RC3 table | Not supported / no behavior change |

The product tree continues to default to the fixed RC3 table generated from `dump.inl`. The upstream workspace continues to default to its build-generated table from the vendored upstream libvorbis. The external-profile option bypasses either table only when explicitly requested. It must not silently change which encoder implementation is used.

## External profile file

The file contains one raw Setup Header packet, not an Ogg page and not the three-header Ogg stream currently exposed as `Encoder::headers`.

The encoder already obtains the three Vorbis header packets from `vorbis_analysis_headerout`. Capture the third packet (`setup`) at that point, before it is wrapped in Ogg pages, and write those exact packet bytes to the requested output file. Do not regenerate or reconstruct the packet from a profile index after encoding.

No project-specific profile ID, Vorbis-library version, table generation, or selection-algorithm ID is required in the file. A future container wrapper may add generic file framing (for example, a length or checksum) for robust I/O, but that framing must not become a profile identity scheme or a prerequisite for understanding the Setup Header packet.

The file is an explicit sidecar dependency. Documentation and CLI/FFmpeg errors must make that dependency clear. No automatic sidecar discovery or embedding into the media file is implied by this design.

## Encode behavior

1. The user explicitly enables profile export and supplies an output path.
2. The selected encoder performs its normal profile selection and initializes Vorbis.
3. Immediately after `vorbis_analysis_headerout`, capture the actual setup packet bytes.
4. Encode the audio normally.
5. Write the captured packet to the sidecar. A write failure fails the operation; do not report a successful export with a missing or partial profile file.

This path does not require the encoder to accept a Setup Header as an input. It exports the setup the encoder actually selected and used. This distinction matters because the current RC3 and upstream encoders select their profiles internally.

## Decode behavior

1. The user explicitly enables external-profile input and supplies the sidecar path.
2. Read the complete bounded file and validate its packet framing before allocating codec state.
3. Build the ordinary Identification and Comment header context from the input stream format/decoder parameters, then submit the supplied Setup Header as the third Vorbis header packet through the normal libvorbis header parser.
4. Require successful completion of all three header stages and verify that the parsed Identification Header's channel count and sample rate match the actual input format.
5. Initialize synthesis using that parsed `vorbis_info`; do not call the Mode 3 fixed-table lookup or dynamic profile-selection helper.
6. Decode normally. Any validation or initialization failure is fatal for this selected mode. Never fall back to the RC3 or upstream table.

The existing decoder constructor accepts complete out-of-band header pages and parses three header packets. The implementation therefore needs a narrowly scoped way to provide a synthetic Identification/Comment context plus the external Setup Header packet, or an equivalent packet-level header initialization API. Do not treat the raw Setup Header packet as if it were already a complete three-header stream.

## Validation and rejection policy

Validation is required because the external file is untrusted input.

### Malformed profile rejection

Reject before or during header initialization when any of these applies:

- Empty file, truncated packet, oversized file, or read error.
- Wrong packet type/signature (must be the Vorbis Setup Header packet).
- Invalid packet framing or setup syntax.
- Invalid codebook, floor, residue, mapping, mode, or out-of-range references rejected by libvorbis.
- Header parser or synthesis initialization fails.
- Integer overflow, unreasonable allocation sizes, or malformed lengths occur while reading/parsing.

Apply a conservative documented maximum profile-file size. The limit must be comfortably above every supported generated Setup Header while preventing unbounded allocation. Do not trust a file-supplied length without checking it against the actual file size.

### Format incompatibility rejection

The parsed Identification Header must match the media stream's declared/actual sample rate and channel count. A mismatch is a hard error. Also reject malformed or unsupported PCM format parameters before profile initialization.

### Wrong-but-well-formed profile limitation

Mode 3/3+ omits the setup headers from the compressed audio stream. Consequently, the stream contains no independent setup fingerprint against which an arbitrary external Setup Header can always be compared. A syntactically valid Setup Header for the same channel count and sample rate may still be the wrong profile and may, in some cases, accept audio packets while producing incorrect PCM.

Therefore the implementation must:
- reject all detectable mismatches (format mismatch, invalid setup, synthesis/audio-packet errors, non-finite PCM, invalid granule/stream progression);
- fail immediately on a decoder error and never fall back;
- include negative tests using a different valid profile with matching channels/rate, recording whether libvorbis rejects it or whether the mismatch is intrinsically undetectable from this headerless stream.

Do not claim perfect detection of every wrong-but-well-formed same-format profile unless the media format is later extended to carry an independent profile digest. Adding such a digest is outside this experiment and must not be smuggled in as a profile identifier.

## Interfaces

The CLI and FFmpeg file workflows are the only intended front ends.

- CLI: add an explicit encode-side profile-output path and decode-side profile-input path. Exact option spelling is an implementation decision; the two directions must be mutually unambiguous.
- FFmpeg: expose equivalent encoder/decoder private options for file workflows. The decoder option supplies the profile sidecar; the encoder option writes the selected profile sidecar.
- Reject the options for Mode 1/1+/2/2+ rather than silently ignoring them.
- Reject simultaneous use of an external profile and any future table-selection override.
- DirectShow and MFT APIs remain unchanged. No DirectShow external file I/O is introduced.

Sidecar writes should use a temporary file followed by an atomic replace/rename where supported, so a failed encode does not leave a truncated profile file that appears valid. The media output and sidecar are a pair; the application should report failure if either required output cannot be completed.

## Verification plan

Add shared codec-level tests first, then front-end tests.

1. **Export fidelity:** for every supported Mode 3 and 3+ profile in the current RC3 matrix and upstream matrix, export the raw Setup Header and compare byte-for-byte with the third packet produced by `vorbis_analysis_headerout`.
2. **External decode parity:** encode using the normal encoder; decode once through the default fixed-table path and once through the exported Setup Header. Require identical PCM for profiles known to match the active table.
3. **No-table proof:** instrument/test the external decoder path so a missing table entry cannot be consulted; test with a valid exported profile while table lookup is disabled or deliberately unavailable in the test seam.
4. **Round trip across selection changes:** produce a profile sidecar with one encoder implementation and decode with the corresponding supported decoder implementation without relying on profile indices or selection-algorithm metadata.
5. **Malformed inputs:** empty, truncated, wrong signature, wrong packet type, oversized, invalid framing, invalid codebook/setup, and read failure must all fail cleanly without crash, hang, excessive allocation, or fallback.
6. **Format mismatch:** valid profile with different channel count or sample rate must be rejected.
7. **Different valid profile, same format:** deliberately pair a stream with another valid Setup Header having the same rate/channels. Record exact parser/synthesis behavior and ensure no false claim of guaranteed mismatch detection.
8. **Sidecar lifecycle:** missing file, unwritable output, interrupted write, replacement, and sidecar deletion behavior.
9. **Regression:** default fixed-table behavior remains byte-for-byte and PCM-identical to current behavior; all existing RC3 176-profile tests and upstream 88-profile tests remain green; DirectShow test matrix is unchanged.

## Implementation order

1. Add packet-level Setup Header export to the shared Encoder without changing its current Ogg header output.
2. Add a bounded raw Setup Header loader/parser and a Decoder initialization entry point that accepts the setup packet.
3. Add validation/rejection tests, including the same-format wrong-profile limitation test.
4. Wire CLI options.
5. Wire FFmpeg private options and file workflow tests.
6. Update user/component docs only after the interface and behavior are implemented and tested.

Until these steps land, this is a design decision, not an available CLI or FFmpeg feature.
