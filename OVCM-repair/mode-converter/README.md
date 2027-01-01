# OVCM Mode Converter
**Vorbis.acm acceptance status:** all six directed packet-preserving conversions passed immutable Vorbis.acm decode and common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). This is representative 44.1-kHz stereo / profile 32 qualification, not exhaustive proof for every profile or arbitrary third-party WAVE input. The two Mode 1 outputs decoded by Vorbis.acm had a 2,288-frame EOF shortfall; see the status below and the [four-product compatibility matrix](../../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md).
**Legacy ACM acceptance status:** all six directed packet-preserving conversions have CTest and representative upstream-decoder coverage, but this does not establish that the immutable legacy ACM accepts every produced output. Old-ACM cross-decode qualification is tracked separately in Issue #76 and the [four-product compatibility matrix](../../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md).

Tags: DES, SCP, TST | Owner: `OVCM-repair/mode-converter/README.md` | Updated: 2026-12-31

**Status (2027-01-01):** all six directed WAVE conversion paths passed immutable Vorbis.acm output acceptance in [Repair CI run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). The workflow generated Mode 1, Mode 2 and Mode 3 source fixtures with the exact immutable binary, ran all six CLI directions, and decoded every resulting WAVE through the process-local Vorbis.acm probe. Common-prefix PCM fidelity checks passed. Mode 2 → Mode 1 and Mode 3 → Mode 1 decoded 526,912 of 529,200 source frames (−2,288 frames); this matches the known Vorbis.acm EOF truncation observation and is recorded separately from the successful PCM-prefix check. The other four directions decoded all 529,200 frames. Mode 3 outputs require `--output_profile DIRECTORY` (or `-op`); Mode 3 inputs restore profile identity from in-band Vorbis headers when present, otherwise from the legacy `nAvgBytesPerSec` profile selector. An exact raw three-header sidecar may be supplied via `--input_profile FILE` (or `-ip FILE`) to provide explicit profile evidence. The former `--profile-out FILE` and `--profile-in FILE` spellings remain accepted as compatibility aliases; new commands should use the canonical names. The output directory must already exist, and the sidecar is named `output_profile.vorbis`. The CLI uses shared validated temporary-file/no-clobber publication. Standard Repair/Converter build+CTest passed all four Windows/Ubuntu configurations in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). Fault-injection coverage verifies cleanup after post-write validation failure. The Mode 1+ input regression verifies auxiliary Ogg pages survive Mode 1 → Mode 2. The old unbuilt `converter.cpp` prototype is not used. The CLI remains separate from Repair's CLI and command handlers; it shares mode-neutral common components with Repair.

## Purpose

Provide directed conversion among Mode 1, Mode 2, and Mode 3 WAVE representations. The six directed pairs are Mode 1→2, Mode 1→3, Mode 2→1, Mode 2→3, Mode 3→1, and Mode 3→2.

Mode Converter is a separate executable from Repair within the fourth product package. Its commands, CLI dispatch, and conversion workflows remain separate; Repair does not gain conversion commands. Both products may use the same mode-neutral common implementations. A converter failure must not alter Repair output or process state.

## Product and code boundaries

- Repair and Mode Converter remain separate executables with separate CLI commands, dispatch, tests, and workflows. Mode Converter functionality is not added as a Repair command.
- This product separation does not prohibit internal code reuse. Both executables may link to and call shared mode-neutral common components; neither product owns a private duplicate of a shared decision rule.
- Shared common behavior covers detecting and validating in-band Vorbis headers, exact profile-bundle identity and duplicate-candidate collapse, and validated output publication including rollback of paired WAVE/sidecar outputs.
- Mode-specific WAVE transformations and each product's orchestration remain in their respective modules. Mode Converter does not call Repair command handlers, and Repair does not call Mode Converter command handlers.
- A defect fix in a shared component may affect both products, but Repair's established command behavior must otherwise remain unchanged.
- The Mode Converter target is included automatically when both ACM/V1 and upstream V2 profile-table providers are enabled (`OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON` and `OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON`). There is no separate Mode Converter build option.
- With both providers enabled, the common profile functions, profile-table provider library, Mode 1/Mode 2/Mode 3 adapters, Mode Converter CLI, and converter tests are part of the same CMake build as Repair. Mode 3 outputs write the exact selected profile sidecar as `output_profile.vorbis` inside the specified existing directory.

## Conversion rules

- Prefer container/header transformation while preserving every compressed audio packet byte-for-byte and in order.
- If the target mode requires a different setup/profile and the original packets cannot be represented by it, reject the conversion. Do not silently re-encode.
- Any future decode/re-encode capability must be a separately named explicit operation, never an implicit fallback.
- Use the canonical raw three-header Ogg-page profile bundle shared with `vorbis.exe --profile-out` and FFmpeg `-profile_out`. Mode 2 WAVE embeds that bundle after its 8-byte legacy version prefix; external sidecars do not include the prefix.
- Initial output scope is WAVE. Mode 1 AVI may be read by the Repair path, but AVI writing is deferred from Mode Converter.
- Never overwrite the source. Use temporary output, reopen/validate, then atomic replacement where supported.

## Packet-level conversion design

The converter changes container placement and Ogg page framing only. It does not decode/re-encode audio packets.

| Direction | Required profile evidence | Planned transformation |
|---|---|---|
| Mode 1 → Mode 2 | In-band three-header bundle | Extract the exact header bundle into the Mode 2 `fmt ` extension; keep post-header Ogg pages unchanged, including auxiliary pages. |
| Mode 1 → Mode 3 | In-band three-header bundle | Remove header pages from `data`, write Mode 3 metadata, and export the exact selected profile with `--output_profile DIRECTORY`. |
| Mode 2 → Mode 1 | Embedded three-header bundle | Move headers into \`data\`. Rebind header-page serial/sequence/CRC to the audio logical stream when needed; preserve audio packet payloads. |
| Mode 2 → Mode 3 | Embedded three-header bundle | Remove the embedded bundle, retain audio pages, write Mode 3 metadata, and export the exact profile sidecar with `--output_profile DIRECTORY`. |
| Mode 3 → Mode 1 | Explicit exact profile sidecar | Validate sidecar identity and Ogg structure, then prepend generated/rebound header pages to `data`; independent decoder qualification covers the direction. |
| Mode 3 → Mode 2 | Explicit exact profile sidecar | Validate sidecar identity and Ogg structure, then embed the selected bundle in the Mode 2 `fmt ` extension; independent decoder qualification covers the direction. |

### Ogg page rebinding

A profile bundle may have a different Ogg serial number from the audio pages. When headers are moved in-band, the converter must:

1. Parse every page boundary and lacing table within the bounded bundle/audio regions.
2. Confirm the bundle contains exactly the three ordered Vorbis headers and ends on a packet boundary.
3. Select the audio logical-stream serial as the output serial.
4. Rewrite only Ogg page serial, page sequence, and CRC fields for header pages; number them from zero.
5. Renumber target audio pages immediately after the header pages if required. Preserve lacing, granule positions, continuation flags, and every compressed packet payload byte.
6. Preserve the recognized Mode 1+ auxiliary padding logical stream byte-for-byte; reject any other unexpected multiplexed stream.
7. Reparse the combined stream and require contiguous sequence, valid CRC, three headers, audio packets, and terminal EOS before writing.

If an audio page begins with a continued packet, or the header/audio boundary cannot be separated without changing packet payloads, reject the conversion. Do not silently drop or repaginate packet data in the first implementation.

### Metadata and identity rules

- Preserve sample rate, channels, legacy version prefix, codec average-byte-rate metadata, and safe ancillary WAVE chunks.
- A Mode 3 input with multiple equally supported candidates requires an explicit \`--candidate N\`; decoder success alone does not establish exact profile identity.
- A Mode 1/2 to Mode 3 conversion must export the original profile bundle. The Mode 3 WAVE alone cannot carry that setup identity.
- Mode 3 to Mode 1/2 first uses exact in-band header identity when available; otherwise it resolves the legacy `nAvgBytesPerSec` selector against the enabled profile table. An explicit exact profile sidecar may be supplied when stronger identity evidence is needed. If in-band headers exist, they are validated and stripped exactly once; malformed headers are rejected, not treated as absent.

## Implementation order

1. **Shared profile identification — implemented:** compare exact Identification/Comment/Setup packet payloads. Ogg serial, page sequence, and CRC are framing fields, not profile identity. Return every exact match; zero or multiple matches remain explicit outcomes.
2. **Shared header generation — implemented:** materialize a selected profile bundle for a target Ogg stream. Rebind serial/sequence/CRC fields; preserve packet payloads, lacing, granule positions, and flags.
3. **Mode 2 adapter — implemented:** extract the raw three-header bundle from Mode 2 WAVE and identify it against the ACM/V1 and upstream V2 profile tables. Both historical in-band-header data and normalized headerless data are accepted; in-band pages are checked against the external profile and stripped exactly once. Average-byte-rate metadata is not used as a profile fingerprint.
4. **Mode 1 adapters — implemented:** the output adapter generates selected profile header pages, binds them to the audio logical stream, renumbers only primary audio pages, and preserves auxiliary padding pages. The input adapter extracts the complete post-header Ogg suffix, including auxiliary pages, for Mode 1 → Mode 2/3.
5. **Mode 3 adapter — implemented:** strip the raw Mode 2 profile bundle, retain the legacy eight-byte WAVE extension, write the selected profile's average-rate metadata, and preserve compressed/auxiliary Ogg pages byte-for-byte.
6. **All six CLI directions implemented:** Mode 2 → Mode 1/3, Mode 1 → Mode 2/3, and Mode 3 → Mode 1/2. Mode 3 output writes the exact selected profile sidecar as `output_profile.vorbis` in the specified existing directory; Mode 3 input resolves from its in-band headers or legacy average-byte-rate profile selector; `--input_profile` remains optional for exact external evidence. All WAVE outputs are reopened and validated from temporary sibling files before no-clobber publication. The CLI integration test exercises all six directions, source immutability, existing-output protection, malformed-input rejection, and temporary cleanup. A separate upstream-decoder test runs all six conversions and checks decoded PCM frame counts against terminal Ogg granules.

## CLI commands

```text
mode-converter -m mode1 -i MODE2.wav -o MODE1.wav --table acm --candidate N
mode-converter -m mode3 -i MODE2.wav -o MODE3.wav --output_profile PROFILE-DIRECTORY --table acm --candidate N
mode-converter -m mode1-to-mode2 -i MODE1.wav -o MODE2.wav
mode-converter -m mode1-to-mode3 -i MODE1.wav -o MODE3.wav --output_profile PROFILE-DIRECTORY --table acm --candidate N
mode-converter -m mode3-to-mode1 -i MODE3.wav -o MODE1.wav --input_profile PROFILE-DIRECTORY/output_profile.vorbis --table acm --candidate N
mode-converter -m mode3-to-mode2 -i MODE3.wav -o MODE2.wav --input_profile PROFILE-DIRECTORY/output_profile.vorbis --table acm --candidate N
```

Mode 2 and Mode 1 inputs carry the profile evidence needed for forward transformations. Mode 3 WAVE metadata does not carry the setup bundle in its format extension, so both Mode 3 output directions export a sidecar and both Mode 3 input directions require it. Original ACM Mode 3 data may nevertheless retain the three setup pages in-band; when present, the converter validates them against the sidecar and strips them once. The sidecar is written as `output_profile.vorbis` inside the specified existing directory and must match an enabled profile table exactly. `--table` and zero-based `--candidate` resolve multiple exact profile matches. `mode-converter` is not an alias for either normative Repair command.

## Independent qualification

The CLI integration suite exercises all six directed pairs, malformed input, ambiguous profile selection, source immutability, no-clobber output, missing output-profile rejection, and cleanup. An injected post-write validation failure verifies temporary-file cleanup. The independent upstream decoder test runs all six directions and compares decoded PCM frame counts with terminal Ogg granules. The generated decoder fixture uses one upstream V2 44.1-kHz stereo profile; this is representative qualification, not exhaustive validation of all 88 upstream or 176 ACM/V1 profiles.

Mode Converter is a distinct executable from Repair. Both executables and their documentation are included in the same Windows x64 `ovcm-repair-x64.zip`.


## Current source qualification boundary

The common profile functions are present in `common/profile/`:
- `identify_header_profile` validates the canonical three-header bundle and compares exact Identification/Comment/Setup packet payloads against catalog entries. Ogg serial, page sequence, and CRC framing do not define profile identity; all matches are returned.
- `generate_header_pages` validates a selected profile bundle, rebinds Ogg serial/sequence, recalculates CRC, and preserves packet payloads, lacing, granule positions, and flags.

The profile-table adapter loads 176 ACM/V1 and 88 upstream V2 records through a separate low-level profile-catalog target. The Mode 2 adapter validates Mode 2 WAVE, extracts the raw three-header bundle without the legacy 8-byte prefix, preserves compressed audio pages, and invokes the common identity function.

The Mode 1 output adapter builds Mode 1/Mode 1+ WAVE from an explicitly selected exact match. It generates header pages for the audio stream serial, rebinds only primary-stream sequence/CRC fields, and preserves auxiliary padding pages and ancillary RIFF chunks. The Mode 1 input adapter extracts the complete post-header Ogg suffix, including auxiliary pages; a Mode 1+ regression test verifies that Mode 1 → Mode 2 preserves them byte-for-byte. The Mode 3 adapter removes the raw profile bundle, writes the legacy 8-byte WAVE extension and selected profile average-rate metadata, and leaves compressed/auxiliary Ogg pages byte-for-byte unchanged.

The six-job Windows/Ubuntu Repair CI matrix passed in [run 52906634052](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52906634052). Both converter-foundation configurations passed all 14 CTest cases, including real table catalog loading and Mode 2/Mode 1/Mode 3 adapter tests.

The CLI target `mode-converter` is built whenever both profile-table providers are enabled and dispatches all six directed transformations. Mode 3 output requires an exact profile sidecar; Mode 3 input requires one. All six paths are exercised by the CLI integration suite. The independent decoder qualification test generates an upstream Vorbis stream, runs all six transformations, and verifies that decoded PCM frame counts match the terminal Ogg granule. Windows and Ubuntu provider-plus-Converter configurations passed in the latest four-job Repair matrix [52973210395](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210395). The injected post-write validation failure test verifies temporary-file cleanup. The old `converter.cpp` prototype remains outside the build graph.


## Known loss in the unintegrated prototype

The old unintegrated `converter.cpp` prototype did not preserve the Mode 1+ auxiliary padding logical stream (serial `0xffffffff`). It remains outside the build graph and is not used. The current Mode 1 input and output adapters preserve auxiliary pages, with both input and output regression coverage.


## Progress tracking

Implementation and qualification were tracked separately from normative Repair in [Issue #76](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76), which is now closed. All six CLI directions, sidecar handling, validated no-clobber output, malformed-input and fault-injection coverage, packet preservation, and representative end-to-end decoder qualification passed the recorded Windows/Ubuntu CI. Mode Converter is included in the same Repair release ZIP. Qualification does not claim compatibility with every profile-table entry or arbitrary third-party WAVE/AVI input.

## Unified profile CLI options

Both Repair and Mode Converter use `--input_profile FILE` / `-ip FILE` for profile input and `--output_profile DIRECTORY` / `-op DIRECTORY` for profile output. The output directory must already exist; the sidecar is written as `output_profile.vorbis`. The former `--profile-in` and `--profile-out` spellings remain accepted by Mode Converter as compatibility aliases, but new scripts should use the unified names. Repair accepts the unified names and short aliases. In Mode 1 Repair, legacy `--profile-out FILE` continues to accept a file path; canonical `--output_profile DIRECTORY` / `-op DIRECTORY` writes `output_profile.vorbis` in an existing directory.

## Legacy ACM qualification boundary

The six directed transformations are currently qualified for packet/header preservation and representative upstream-decoder acceptance. This is not equivalent to proving that the immutable legacy ACM accepts every output. In particular, Mode 3 output must carry the legacy profile selector expected by the old decoder, and Mode 3 input requires exact profile evidence; a sidecar is not automatically proof that the old ACM would select the same setup.

The six conversion directions need old-ACM cross-decode checks wherever the resulting WAVE tag is supported by the historical ACM. Until those checks pass, retain the current bounded qualification statement. See [the four-product compatibility matrix](../../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md) and [Issue #77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77).
