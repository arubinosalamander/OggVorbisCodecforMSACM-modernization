# Experimental Mode converter

Tags: DES, SCP, TST | Owner: `OVCM-repair/experimental/mode-converter/README.md` | Updated: 2026-12-30

**Status: shared profile identification and header-page generation are implemented as opt-in common modules with focused tests. Full Mode conversion and CLI dispatch are not yet implemented.** The old Mode 2 → Mode 1 source prototype remains unbuilt and unqualified. This module is deliberately independent of the normative Repair core.

## Purpose

Provide opt-in directed conversion among Mode 1, Mode 2, and Mode 3 WAVE representations. The six directed pairs are Mode 1→2, Mode 1→3, Mode 2→1, Mode 2→3, Mode 3→1, and Mode 3→2.

This is an experimental convenience feature. It must not become a dependency of Mode 1 Repair or Mode 3 Repair, and its absence must not change either repair workflow.

## Isolation requirements

- Own source directory, command dispatch, tests, and build target. Shared profile identity and header-page generation primitives live in `common/profile/`; mode-specific WAVE adapters and converter CLI remain in `experimental/mode-converter/`.
- CMake option: `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER`, default `OFF`.
- When disabled, no experimental profile/converter target or converter-specific test is built; normative Repair targets remain unchanged.
- When enabled, the common profile foundation is built and focused tests run. Full conversion targets are added only as their mode-specific adapters qualify.
- Common profile functions depend only on bounded Ogg/Vorbis parsing and do not depend on either Repair command module.
- The converter may use stable low-level common facilities only: bounded RIFF access, Ogg/Vorbis packet validation, canonical profile-bundle handling, and atomic output.
- It must not invoke Repair command handlers or depend on Repair workflow implementation.
- A converter failure must not change Repair output, error handling, or process state.

## Conversion rules

- Prefer container/header transformation while preserving every compressed audio packet byte-for-byte and in order.
- If the target mode requires a different setup/profile and the original packets cannot be represented by it, reject the conversion. Do not silently re-encode.
- Any future decode/re-encode capability must be a separately named explicit operation, never an implicit fallback.
- Use the canonical raw three-header Ogg-page profile bundle shared with `vorbis.exe --profile-out` and FFmpeg `-profile_out`. Mode 2 WAVE embeds that bundle after its 8-byte legacy version prefix; external sidecars do not include the prefix.
- Initial output scope is WAVE. Mode 1 AVI may be read by the Repair path, but AVI writing is deferred from this experimental converter.
- Never overwrite the source. Use temporary output, reopen/validate, then atomic replacement where supported.

## Packet-level conversion design

The converter changes container placement and Ogg page framing only. It does not decode/re-encode audio packets.

| Direction | Required profile evidence | Planned transformation |
|---|---|---|
| Mode 1 → Mode 2 | In-band three-header bundle | Move exact header pages from \`data\` to the Mode 2 \`fmt \` extension; keep audio pages unchanged. |
| Mode 1 → Mode 3 | In-band three-header bundle | Remove header pages from \`data\`, write Mode 3 metadata, and require \`--profile-out\` for the exact sidecar. |
| Mode 2 → Mode 1 | Embedded three-header bundle | Move headers into \`data\`. Rebind header-page serial/sequence/CRC to the audio logical stream when needed; preserve audio packet payloads. |
| Mode 2 → Mode 3 | Embedded three-header bundle | Remove the embedded bundle, retain audio pages, write Mode 3 metadata and export the exact sidecar. |
| Mode 3 → Mode 1 | Explicit sidecar or uniquely selected candidate | Require full decode and terminal-granule qualification, then prepend validated/rebound header pages to \`data\`. |
| Mode 3 → Mode 2 | Explicit sidecar or uniquely selected candidate | Require full decode and terminal-granule qualification, then embed the selected bundle in the Mode 2 \`fmt \` extension. |

### Ogg page rebinding

A profile bundle may have a different Ogg serial number from the audio pages. When headers are moved in-band, the converter must:

1. Parse every page boundary and lacing table within the bounded bundle/audio regions.
2. Confirm the bundle contains exactly the three ordered Vorbis headers and ends on a packet boundary.
3. Select the audio logical-stream serial as the output serial.
4. Rewrite only Ogg page serial, page sequence, and CRC fields for header pages; number them from zero.
5. Renumber target audio pages immediately after the header pages if required. Preserve lacing, granule positions, continuation flags, and every compressed packet payload byte.
6. Exclude the auxiliary padding logical stream from the single-stream Mode 1 output; reject any other unexpected multiplexed stream.
7. Reparse the combined stream and require contiguous sequence, valid CRC, three headers, audio packets, and terminal EOS before writing.

If an audio page begins with a continued packet, or the header/audio boundary cannot be separated without changing packet payloads, reject the conversion. Do not silently drop or repaginate packet data in the first implementation.

### Metadata and identity rules

- Preserve sample rate, channels, legacy version prefix, codec average-byte-rate metadata, and safe ancillary WAVE chunks.
- Mode 3 \`OVM3\` average-rate metadata is a search hint, not a profile fingerprint. It never overrides full decode/granule validation.
- A Mode 3 input with multiple equally supported candidates requires an explicit \`--candidate N\`; decoder success alone does not establish exact profile identity.
- A Mode 1/2 to Mode 3 conversion must export the original profile bundle. The Mode 3 WAVE alone cannot carry that setup identity.
- Mode 3 to Mode 1/2 requires a supplied sidecar or an explicitly selected recovered candidate; never synthesize headers from average rate.

## Implementation order

1. **Shared profile identification:** build a mode-neutral catalog of profile records and compare the exact Identification/Comment/Setup packet payloads. Ogg serial, page sequence, and CRC are framing fields, not profile identity. Return every exact match; zero or multiple matches remain explicit outcomes.
2. **Shared header generation:** take a selected profile bundle and materialize its header pages for a target Ogg stream. Rebind only serial/sequence/CRC fields; preserve packet payloads, lacing, granule positions, and flags.
3. **Mode 2 adapter:** extract the embedded raw three-header bundle from Mode 2 WAVE and pass it to the shared identification function. Do not identify a profile from average-byte-rate metadata alone.
4. **Mode 1 adapter:** use the selected profile with the shared header generator, then construct the Mode 1 WAVE header/data layout. Preserve all supported auxiliary pages and compressed packets.
5. **Mode 3 adapter:** remove the Mode 2 profile bundle from the WAVE format extension, retain compressed Ogg audio pages, and write Mode 3 metadata from the selected profile. The Mode 3 WAVE itself does not carry the external setup bundle.
6. Add conversion operations, CLI dispatch, atomic output, malformed-input/fault-injection tests, packet identity/decode tests, and Windows x64 qualification independently for each operation.

The first implementation milestone now consists of the shared profile identity and header-generation primitives. Mode 2 extraction, Mode 1/Mode 3 WAVE adapters, and conversion CLI remain unavailable until their own tests pass.

## Provisional command

```text
ovcm-repair experimental-convert INPUT.wav OUTPUT.wav --to mode1|mode2|mode3
```

The command is not implemented yet. Enabling the experimental build option currently builds and tests only the shared profile foundation. It is not an alias for `mode1` or `mode3` Repair commands.

## Independent qualification

Test each directed pair independently, including packet-byte preservation, decode validation, round trips where mathematically valid, malformed RIFF/Ogg input, ambiguous profile identity, output fault injection, and source immutability. A successful conversion must not be inferred merely from successful parsing or decoder initialization.

The converter is excluded from normal product packaging. Its work must not block delivery of the separate Mode 1 and Mode 3 Repair utility.


## Current source qualification boundary

The common profile foundation is present in `common/profile/`:
- `identify_header_profile` validates the canonical three-header bundle and compares the exact three Vorbis packet payloads against catalog entries. It ignores Ogg serial, page sequence, and CRC framing, and returns every match so ambiguous identity is not hidden.
- `generate_header_pages` validates a selected profile bundle, rebinds Ogg serial and sequence fields, and recalculates page CRCs without changing packet payloads, lacing, granule positions, or flags.
- Both operations are compiled only when `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER=ON`; the OFF-by-default Repair build does not depend on them. Focused tests are included in the opt-in build.

The Mode 2 WAVE adapter, profile-table provider bridge, Mode 1/Mode 3 WAVE writers, and conversion CLI are not implemented yet. The old `converter.cpp` prototype remains outside the build graph and must not be treated as the implementation of the new common path.


## Known loss in the unintegrated prototype

The current Mode 2 → Mode 1 prototype does not preserve the Mode 1+ auxiliary padding logical stream (serial `0xffffffff`); it drops those pages while rebuilding the single target stream. Therefore it is not lossless for plus-mode files and must not be integrated or described as a complete Mode 2 → Mode 1 converter until auxiliary-page preservation, ordering, and decode behavior have dedicated tests. The normative Mode 1 Repair path now preserves those pages in Mode 2 output; this prototype has not yet been updated to match that behavior.
