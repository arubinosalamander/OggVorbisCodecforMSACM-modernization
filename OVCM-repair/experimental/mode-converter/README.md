# Experimental Mode converter

Tags: DES, SCP, TST | Owner: `OVCM-repair/experimental/mode-converter/README.md` | Updated: 2026-12-30

**Status: design plus an unintegrated Mode 2 → Mode 1 source prototype; not built or tested.** This module is deliberately independent of the normative Repair core.

## Purpose

Provide opt-in directed conversion among Mode 1, Mode 2, and Mode 3 WAVE representations. The six directed pairs are Mode 1→2, Mode 1→3, Mode 2→1, Mode 2→3, Mode 3→1, and Mode 3→2.

This is an experimental convenience feature. It must not become a dependency of Mode 1 Repair or Mode 3 Repair, and its absence must not change either repair workflow.

## Isolation requirements

- Own source directory, command dispatch, tests, and build target. A first `converter.hpp/.cpp` source prototype exists for Mode 2 → Mode 1; CLI dispatch, converter target, and converter-specific tests are not yet present.
- CMake option: `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER`, default `OFF`.
- When disabled, no converter source, target, command, or converter-specific dependency is required.
- Repair core CI must configure, build, and pass with the option OFF.
- The converter may use stable low-level common facilities only: bounded RIFF access, Ogg/Vorbis packet validation, canonical profile-bundle serialization, and atomic output.
- It must not invoke Repair command handlers or depend on Repair workflow implementation.
- A converter failure must not change repair output, error handling, or process state.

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

1. Review and qualify the existing Mode 2 WAVE reader and Mode 2 → Mode 1 source prototype; then add Ogg page-rebinding and packet-byte identity tests.
2. Add Mode 1 → Mode 3 and Mode 2 → Mode 3 with mandatory profile sidecar output.
3. Add Mode 3 → Mode 2 by reusing only the stable low-level WAVE/Ogg writer primitives, not the Mode 3 Repair command handler.
4. Add Mode 3 → Mode 1 with explicit profile input/candidate selection and page rebinding.
5. Add CLI dispatch, atomic file output, malformed-input/fault-injection tests, and Windows x64 qualification for each pair.
6. Keep all converter targets and tests behind the OFF-by-default option; do not add package/release integration.

The first implementation milestone is Mode 2 → Mode 1 only. A source draft exists, but it is not in CMake's build graph and has not been compiled or tested. The remaining five directions stay unavailable until their own tests pass.

## Provisional command

```text
ovcm-repair experimental-convert INPUT.wav OUTPUT.wav --to mode1|mode2|mode3
```

The command is unavailable unless the experimental build option is explicitly enabled. It is not an alias for `mode1` or `mode3` repair commands.

## Independent qualification

Test each directed pair independently, including packet-byte preservation, decode validation, round trips where mathematically valid, malformed RIFF/Ogg input, ambiguous profile identity, output fault injection, and source immutability. A successful conversion must not be inferred merely from successful parsing or decoder initialization.

The converter is excluded from normal product packaging until implementation, independent Windows x64 qualification, and explicit approval are complete. Its work must not block delivery of Mode 1 and Mode 3 Repair.


## Current source qualification boundary

`converter.cpp` currently contains an initial in-memory/file conversion path for Mode 2 → Mode 1, including profile/audio serial rebinding and Ogg CRC regeneration. It is deliberately not listed in the CMake target: `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER=ON` still fails configuration as a guard. No claim is made that the prototype compiles, preserves every plus-mode auxiliary stream, or produces a decoder-qualified result. Before wiring it into the build, review the handling of padding logical streams, sequence-number overflow, ancillary chunks, `fact`, and the complete six-tag Mode 1/2 profile matrix; add packet-level and full decode/PCM tests.


## Known loss in the unintegrated prototype

The current Mode 2 → Mode 1 prototype does not preserve the Mode 1+ auxiliary padding logical stream (serial `0xffffffff`); it drops those pages while rebuilding the single target stream. Therefore it is not lossless for plus-mode files and must not be integrated or described as a complete Mode 2 → Mode 1 converter until auxiliary-page preservation, ordering, and decode behavior have dedicated tests. The normative Mode 1 Repair path now preserves those pages in Mode 2 output; this prototype has not yet been updated to match that behavior.
