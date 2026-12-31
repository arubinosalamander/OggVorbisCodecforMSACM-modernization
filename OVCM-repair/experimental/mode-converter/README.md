# Experimental Mode converter

Tags: DES, SCP, TST | Owner: `OVCM-repair/experimental/mode-converter/README.md` | Updated: 2026-12-31

**Status: shared profile identification, header-page generation, profile-table loading, Mode 2 identification, and Mode 1/Mode 3 WAVE output adapters are implemented. An experimental CLI currently supports Mode 2 → Mode 1 and Mode 2 → Mode 3 WAVE conversion, using the shared temporary-file validation and atomic no-clobber writer. CLI integration tests now cover both paths, source immutability, existing-output protection, malformed-input rejection, and temporary-file cleanup; Windows/Linux CI is pending. The other four directed transformations and full decoder-level qualification remain unfinished.** The old unbuilt `converter.cpp` prototype is not used. This module is deliberately independent of the normative Repair command modules.

## Purpose

Provide opt-in directed conversion among Mode 1, Mode 2, and Mode 3 WAVE representations. The six directed pairs are Mode 1→2, Mode 1→3, Mode 2→1, Mode 2→3, Mode 3→1, and Mode 3→2.

This is an experimental convenience feature. It must not become a dependency of Mode 1 Repair or Mode 3 Repair, and its absence must not change either repair workflow.

## Isolation requirements

- Own source directory, command dispatch, tests, and build target. Shared profile identity and header-page generation primitives live in `common/profile/`; mode-specific WAVE adapters and converter CLI remain in `experimental/mode-converter/`.
- CMake option: `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER`, default `OFF`.
- When disabled, no experimental profile/converter target or converter-specific test is built; normative Repair targets remain unchanged.
- When enabled, both ACM/V1 and upstream V2 profile tables are required; the common profile functions, isolated profile-table provider library, Mode 2 identification adapter, Mode 1/Mode 3 output adapters, and experimental CLI are built. The currently implemented Mode 2 → Mode 1/3 paths use the shared validated temporary-file writer; the other four directed transformations remain unfinished.
- Common profile functions depend only on bounded Ogg/Vorbis parsing and do not depend on either Repair command module.
- The converter may use stable low-level facilities only: bounded RIFF access, Ogg/Vorbis packet validation, the mode-neutral common profile functions, and the separate profile-table provider library. It must not link to the Mode 1 or Mode 3 Repair command targets.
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

1. **Shared profile identification — implemented:** compare exact Identification/Comment/Setup packet payloads. Ogg serial, page sequence, and CRC are framing fields, not profile identity. Return every exact match; zero or multiple matches remain explicit outcomes.
2. **Shared header generation — implemented:** materialize a selected profile bundle for a target Ogg stream. Rebind serial/sequence/CRC fields; preserve packet payloads, lacing, granule positions, and flags.
3. **Mode 2 adapter — implemented:** extract the raw three-header bundle from Mode 2 WAVE and identify it against the ACM/V1 and upstream V2 profile tables. Average-byte-rate metadata is not used as a profile fingerprint.
4. **Mode 1 adapter — implemented:** generate the selected profile's Ogg header pages, bind them to the audio logical stream, renumber only primary audio pages, and preserve auxiliary padding pages and compressed packet bytes.
5. **Mode 3 adapter — implemented:** strip the raw Mode 2 profile bundle, retain the legacy eight-byte WAVE extension, write the selected profile's average-rate metadata, and preserve compressed/auxiliary Ogg pages byte-for-byte.
6. **Partial CLI implemented:** `mode-converter -m mode1|mode3 -i MODE2.wav -o OUTPUT.wav [--table all|acm|v2] [--candidate N]` currently dispatches Mode 2 → Mode 1 and Mode 2 → Mode 3. It validates the completed output from a temporary sibling file before no-clobber publication. CLI integration tests cover these two paths and basic failure safety. **Remaining:** implement Mode 1 → Mode 2/3 and Mode 3 → Mode 1/2, then add fault-injection and independent decoder/PCM qualification for all six directed operations.

## Provisional command

```text
mode-converter -m mode1 -i MODE2.wav -o OUTPUT.wav --table acm --candidate N
mode-converter -m mode3 -i MODE2.wav -o OUTPUT.wav --table acm --candidate N
```

The CLI currently accepts Mode 2 WAVE input and creates Mode 1 or Mode 3 WAVE output. A unique exact profile match can be selected automatically; otherwise use `--table` and `--candidate` to resolve the match. It is not an alias for either normative Repair command. The other four directed transformations are not implemented.

## Independent qualification

Test each directed pair independently, including packet-byte preservation, decode validation, round trips where mathematically valid, malformed RIFF/Ogg input, ambiguous profile identity, output fault injection, and source immutability. A successful conversion must not be inferred merely from successful parsing or decoder initialization.

The converter is excluded from normal product packaging. Its work must not block delivery of the separate Mode 1 and Mode 3 Repair utility.


## Current source qualification boundary

The common profile functions are present in `common/profile/`:
- `identify_header_profile` validates the canonical three-header bundle and compares exact Identification/Comment/Setup packet payloads against catalog entries. Ogg serial, page sequence, and CRC framing do not define profile identity; all matches are returned.
- `generate_header_pages` validates a selected profile bundle, rebinds Ogg serial/sequence, recalculates CRC, and preserves packet payloads, lacing, granule positions, and flags.

The profile-table adapter loads 176 ACM/V1 and 88 upstream V2 records through a separate low-level profile-catalog target. The Mode 2 adapter validates Mode 2 WAVE, extracts the raw three-header bundle without the legacy 8-byte prefix, preserves compressed audio pages, and invokes the common identity function.

The Mode 1 adapter builds Mode 1/Mode 1+ WAVE from an explicitly selected exact match. It generates header pages for the audio stream serial, rebinds only primary-stream sequence/CRC fields, and preserves auxiliary padding pages and ancillary RIFF chunks. The Mode 3 adapter removes the raw profile bundle, writes the legacy 8-byte WAVE extension and selected profile average-rate metadata, and leaves compressed/auxiliary Ogg pages byte-for-byte unchanged.

The six-job Windows/Ubuntu Repair CI matrix passed in [run 52906634052](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52906634052). Both converter-foundation configurations passed all 14 CTest cases, including real table catalog loading and Mode 2/Mode 1/Mode 3 adapter tests.

The CLI is now built as `mode-converter` when the experimental option is enabled. Its current Mode 2 → Mode 1/3 paths call the shared validated temporary-file writer, which reopens and validates the temporary output before atomic no-clobber installation. The CLI integration suite exercises these paths and checks source immutability, refusal to overwrite, malformed-input rejection, and cleanup after failure. The other four directions, injected write-failure coverage, and independent decoder-level qualification remain outstanding. The old `converter.cpp` prototype remains outside the build graph and is not the implementation of this path.


## Known loss in the unintegrated prototype

The current Mode 2 → Mode 1 prototype does not preserve the Mode 1+ auxiliary padding logical stream (serial `0xffffffff`); it drops those pages while rebuilding the single target stream. Therefore it is not lossless for plus-mode files and must not be integrated or described as a complete Mode 2 → Mode 1 converter until auxiliary-page preservation, ordering, and decode behavior have dedicated tests. The normative Mode 1 Repair path now preserves those pages in Mode 2 output; this prototype has not yet been updated to match that behavior.


## Progress tracking

Implementation and qualification are tracked separately from normative Repair in [Issue #76](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76). The shared profile primitives and three mode adapters have passed the recorded foundation CI; CLI dispatch, atomic output publication, malformed-input/fault-injection coverage, and end-to-end decoder qualification remain outstanding. The converter remains opt-in and excluded from the Repair release package.
