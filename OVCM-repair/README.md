# OVCM Repair

Tags: DES, SCP, TST | Owner: `OVCM-repair/README.md` | Updated: 2026-12-31

**Status (2027-01-01):** Repair and Mode Converter remain separate executables in the fourth product deliverable, `ovcm-repair-x64.zip`. The standard Windows/Ubuntu Repair build+CTest matrix passed in [run 53093388381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53093388381). In that same run, the immutable-ACM interop job successfully generated test inputs using the exact legacy binary, ran Repair for Mode 1 WAVE, Mode 1+ WAVE, classic AVI, Mode 3 and Mode 3+, then decoded all five Repair outputs with the immutable ACM and passed common-prefix PCM fidelity checks. This is direct output-acceptance evidence for those five paths, not proof of every AVI variant or all product compatibility. The 528-cell MFT/CLI immutable Vorbis.acm oracle passed in [run 53120005637](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120005637); the earlier profile-11 crash did not reproduce. The canonical corpus and manifest were subsequently regenerated with schema-3 immutable-binary provenance. The package workflow's new archive-exclusion gate is being validated; no release or tag has been published. The independent C++17 project contains Mode 1 WAVE/classic AVI recovery, Mode 3 profile recovery, canonical profile-bundle output, packet-preserving Mode 2 WAVE reconstruction, bounded RIFF/Ogg parsing, and no-clobber output. Repair and Mode Converter are included together in `ovcm-repair-x64.zip`. Real multi-stream AVI corpus coverage and broader real-file compatibility remain incomplete.

## Product boundary


**Legacy ACM isolation:** `legacy/vorbis.acm` is a CI-only compatibility oracle. It is never linked into, installed with, or shipped in Repair or Mode Converter. The Repair interop job loads the exact immutable binary only inside a temporary GitHub Actions runner to author test inputs and decode Repair outputs. The release staging step copies only the two product executables, documentation, and license material; it now inspects the ZIP and fails if `vorbis.acm`, `acm_encoder_probe.exe`, or `acm_manager_probe.exe` appears. This is test infrastructure, not a product runtime dependency.

The Repair utility and Mode Converter are distinct executables under `OVCM-repair/`. They share common format/profile modules but keep their mode-specific command implementations separate. Both executables are included in the same `ovcm-repair-x64.zip` release package. Repair reads source files without modifying them and writes new outputs only.

```text
OVCM-repair/
├── CMakeLists.txt
├── cli/
│   └── main.cpp
├── common/
│   ├── repair_format.hpp/.cpp
│   └── repair_io.hpp/.cpp
├── mode1-repair/
│   ├── README.md
│   ├── mode1_wave.hpp/.cpp
│   ├── mode1_repair.hpp/.cpp
│   └── avi_repair.hpp/.cpp
├── tests/
│   ├── format_tests.cpp
│   └── avi_tests.cpp
├── mode3-repair/
│   ├── README.md
│   ├── mode3_profile_catalog.hpp/.cpp
│   └── mode3_profile_tables.hpp/.cpp
└── mode-converter/
        └── README.md
```

The executable target is `ovcm-repair` (Windows output name `ovcm-repair.exe`). The documented target CLI shape is `ovcm-repair -m MODE -i INPUT [-o AUDIO-OUTPUT] [OPTIONS]`. For Mode 3, `-o` is reserved for optional Mode 2 WAVE output; profile input and output use `--input_profile FILE` and `--output_profile DIRECTORY`, respectively. Without `-o`, Mode 3 only recovers the canonical profile bundle to the default destination beside the input (or the directory selected by `--output_profile`). `--input_profile` requires `-o`; `--input_profile` and `--output_profile` are mutually exclusive. Existing destinations are never overwritten. The CLI uses the shared `-m MODE -i INPUT [-o AUDIO-OUTPUT] [OPTIONS]` structure for Mode 1 WAVE, Mode 1 AVI, and Mode 3. Mode 1 uses `-m mode1 -i INPUT.wav -o OUTPUT.wav`; AVI uses `-m mode1-avi -i INPUT.avi -o OUTPUT.wav`, with optional `--stream N`. Both Mode 1 modes accept optional `--output_profile DIRECTORY` (or `-op DIRECTORY`); the exact profile bundle is written as `output_profile.vorbis` inside that existing directory. The former `--profile-out FILE` spelling remains accepted as a compatibility alias. Mode 3 reserves `-o` for optional Mode 2 WAVE output and separates profile input/output with `--input_profile` and `--output_profile`. Existing destinations are always rejected; no overwrite option is available. Mode 1 retains the no-overwrite output policy; `--overwrite` is not supported. The Mode 3 command requires `OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON`; ACM/V1 candidates are included when the ACM table provider is enabled. Mode 3 profile-catalog foundation and opt-in providers for the preserved 176-entry ACM/V1 table and generated 88-profile upstream libvorbis table are implemented. Mode 3 WAVE metadata/Ogg-page inspection is implemented, including `fact` comparison. An optional upstream-libvorbis candidate decoder is now implemented; enable it with `-DOVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON`. It records decoded sample count and comparisons with terminal granule/`fact`. The assessor reports structural consistency only (successful decode plus decoded sample count matching terminal granule); it does not rank duration clues as profile identity. ACM/V1 is the default table family; V2 is selected with `--table search v2`, and `ALL` searches both families. Without `--input_profile`, the Repair workflow writes the recovered canonical three-header profile bundle as `output_profile.vorbis` beside the input or in the directory selected by `--output_profile`. A sole exact-rate ACM/V1 candidate may be selected automatically as a table-prior choice; this does not prove exact profile identity. Mode 2 WAVE conversion is opt-in through `-o OUTPUT-mode2.wav`; without `-o` no Mode 2 WAVE is generated. The provider-enabled real-fixture test verifies profile output by default and Mode 2 output only when requested.

## Supported input containers

| Repair path | RIFF/WAVE | RIFF/AVI |
|---|---|---|
| Mode 1 | In scope | In scope |
| Mode 3/3+ | Initial scope | Not in initial scope |

The shared RIFF reader must understand bounded chunk traversal, word padding, nested `LIST` chunks, and multiple data-bearing chunks. Container-specific interpretation remains separate: WAVE uses `fmt `, optional `fact`, and `data`; AVI uses `hdrl`, `strl`, `strh`, `strf`, `movi`, and classic `idx1` index structures.

## Canonical external profile bundle

The canonical reusable profile artifact is the exact byte sequence already emitted by `vorbis.exe --profile-out` and FFmpeg `-profile_out`. It contains the complete three-header Ogg-page bundle: Identification, Comment, and Setup. It is not a new Repair-specific format.

- Existing CLI/FFmpeg `profile-out` files are valid inputs to the Repair common profile-bundle reader when their Ogg framing and headers pass validation.
- Repair exports the same raw bundle bytes for a recovered or selected profile. It must not prepend a private wrapper, table identifier, or provenance field.
- Existing CLI `--profile-in` and FFmpeg `-profile_in` consume the same raw bundle representation.
- Mode 2 WAVE stores the same bundle inside its WAVEFORMATEX extension after the 8-byte legacy version prefix. The prefix belongs to the WAVE container representation, not to the external sidecar file.
- The common layer converts between the raw bundle and container-specific storage; the canonical in-memory object is the validated three-header Ogg-page bundle.

This provides interoperability between CLI, FFmpeg, Mode 1 Repair, and Mode 3 Repair without duplicating serializers or inventing another profile format. Interoperability still requires matching sample rate/channel count and successful decoder validation; sharing the same file format does not prove that a profile belongs to a particular audio stream.

## Current implementation boundary

The shared RIFF/Ogg primitives live in `common/repair_format.*`; Mode 1-specific WAVE/AVI parsing and Mode 2 construction live in `mode1-repair/`:

- RIFF parser: validates RIFF/WAVE form, declared file size, chunk bounds, odd-byte padding, nested LIST boundaries, and checked 64-bit offsets.
- Ogg parser: validates capture/version/flags, CRC, serial, sequence, continuation, page boundaries, and the ordered Identification/Comment/Setup packet signatures. It preserves exact header pages and identifies the first non-header page.
- Mode 1 WAVE path: accepts the two Mode 1 tags, the exact 8-byte legacy version prefix, one fmt chunk, one or more data chunks, and supported PCM metadata. It checks sample rate/channel identity against the in-band Identification Header, requires a terminal EOS page, treats Mode 1+ `fact` as advisory and uses the primary EOS granule as authoritative duration, and constructs a Mode 2 WAVE in memory.
- Mode 2 writer: embeds the exact raw profile bundle after the 8-byte version prefix, adds only the WAVEFORMATEX alignment byte when needed, and preserves every post-header Ogg page byte-for-byte and in original order, including the auxiliary Mode 1+ padding stream, without re-encoding.
- Mode 1 AVI path: reads one trailing classic `idx1`, identifies `auds`/`strf`, validates ordinary chunk entries and `AVIIF_LIST` (`LIST 'rec '`) entries against real `movi` descendants, resolves both supported classic offset bases (relative to the `movi` fourcc or the first chunk after it), scans bounded JUNK candidates for a two-page sequence-0/1 header carrier, and concatenates those pages with indexed audio chunks. It preserves codec average-byte-rate from `strf`; AVI stream timing fields are not substituted.
- Mode 1 output preflight: when a Mode 2 WAVE and optional profile sidecar are both requested, both destinations are checked before the first output is written. All existing destinations are rejected, including directories. This prevents known partial-output cases caused by invalid sidecar destinations. Publication of two separate files is still sequential and is not crash-atomic as a pair.

The CMake project is standalone and C++17. Configure with `cmake -S OVCM-repair -B build-repair`, build with `cmake --build build-repair`, and run focused tests with `ctest --test-dir build-repair --output-on-failure`. The CLI reads the input read-only, writes a unique temporary sibling, flushes it, reopens and structurally validates the Mode 2 WAVE and Ogg framing, then atomically installs the destination without replacing an existing file. Existing destinations are always refused. There is no overwrite option; output installation is atomic and no-clobber, and the input is always read-only. Same-file input/output is rejected. These commands have been built and exercised by the standalone Repair CI matrix on Windows and Ubuntu. Mode Converter is implemented as a separate executable target and is included beside Repair in the same `ovcm-repair-x64.zip`.

The Mode 3 WAVE parser reads Mode 3/3+ WAVE metadata, concatenates bounded `data` chunks, validates Ogg page CRC/sequence/serial/continuation/EOS framing, and records fact agreement as advisory evidence. It uses only the legacy eight-byte WAVEFORMATEX version prefix and the ordinary `nAvgBytesPerSec` profile selector. The Mode 3 catalog validates and searches supplied profile records. Configure with -DOVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON to load the preserved 176-entry RC3 table, and -DOVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON to build vendored upstream libvorbis and generate/load its 88 profiles. Both providers remain opt-in. With the upstream option enabled, candidates are decoded using their external header bundle; the CLI defaults to ACM/V1 and accepts `--table search [ALL|acm|v1|v2]`. ACM and V1 are aliases for the same table. `--candidate N` addresses the zero-based index in each selected table; with `ALL`, tables that do not contain N are skipped. `--max-delta N` searches all profiles within the requested average-byte-rate distance; `--allow-neighbor` requires both `--candidate N` and `--max-delta N`; `--candidate N --max-delta N` without `--allow-neighbor` is rejected. A sole exact-rate ACM/V1 candidate may be selected automatically as a table-prior choice; this does not prove exact profile identity. Mode 3 Repair writes the selected canonical profile bundle by default; `-o OUTPUT.wav` optionally requests packet-preserving Mode 2 conversion. The current AVI reader deliberately supports one classic `movi`, one top-level `idx1` followed only by ancillary `JUNK` or `LIST INFO` metadata, the two validated classic offset bases (the `movi` fourcc and the first chunk after it), and `AVIIF_LIST` entries for `LIST 'rec '` records. AVI `strf` sample rates are restricted to the same supported set as the WAVE path (11,025, 22,050, 44,100, and 48,000 Hz). It rejects missing/ambiguous indexes, empty or duplicate `idx1` chunks, duplicate index references, inconsistent LIST flags/types/sizes, unsupported index bases, other structural top-level chunks after `idx1`, OpenDML markers, and multiple `movi` segments. Header JUNK candidates are associated with the selected indexed audio stream by Ogg serial; unrelated carriers for other streams are ignored, while duplicate carriers matching the selected serial are rejected. It validates nested `LIST 'rec '` chunk boundaries but does not yet qualify every real-world index variation.

The current parser is deliberately strict. Mode 1 WAVE inputs with header/audio packets sharing an Ogg page, unsupported fmt layouts, malformed fact structure, incomplete primary streams, or malformed Ogg framing are rejected. For Mode 1+ (0x676f), the legacy fact count is advisory; the primary EOS granule is authoritative and a representable output fact value is normalized.

## Shared architecture

### 1. RIFF/container layer

- Use 64-bit checked offsets and lengths before every seek, allocation, or addition.
- Enforce parent-chunk boundaries and RIFF-declared file bounds; never scan arbitrary bytes outside a validated chunk.
- Handle odd-sized RIFF chunks and their pad byte without including the pad in payload data.
- Preserve unknown chunks when a format-specific writer can safely carry them; otherwise report which metadata is not retained.
- Keep AVI stream byte-clock metadata separate from the codec's WAVEFORMATEX average-byte-rate field.

### 2. Ogg/Vorbis layer

- Parse Ogg capture pattern, version, header flags, granule position, serial number, page sequence, lacing table, and page body.
- Validate Ogg CRC and page boundaries before accepting any page.
- Reassemble packets across continued pages and identify the three ordered Vorbis header packets by packet type and signature.
- Track each logical stream independently. A valid auxiliary padding stream is not the target Vorbis stream.
- Reject ambiguous serial selection, discontinuous page sequences, malformed continuation, missing header packets, and unsupported multiplexing rather than guessing.
- Retain exact header-page bytes when they can be separated cleanly from audio pages. If a header and audio packet share a page, either repaginate packet payloads with regenerated Ogg framing under a separately tested path or reject it in the first implementation. Never silently discard an audio packet.

### 3. Validation and output layer

- Source files are opened read-only. Input and output paths must be distinct.
- Build output in a temporary sibling file, flush/close it, reopen and validate it, then atomically replace/rename to the requested destination where supported.
- Never report success for a partial output. Never overwrite or delete the source.
- Validate the new Mode 2 WAVE structure and decode it through the ordinary Mode 2 decoder path.
- Compare decoded PCM against an independent reference where available; packet-byte preservation alone does not prove correct stream reconstruction.

## Mode 1 recovery

Mode 1 tags are `0x674f` and `0x676f`. Their authoritative Identification, Comment, and Setup headers are in-band. The repair tool must recover those exact headers; it must not synthesize a replacement profile from sample rate, channels, or average byte rate.

### WAVE input

1. Parse the WAVE `fmt ` and `data` chunks with strict bounds.
2. Confirm a supported Mode 1 tag and the expected version-prefix format.
3. Parse the leading Ogg logical stream and extract the complete three-header packet sequence.
4. Separate the header pages from the remaining audio pages without changing compressed Vorbis packet payloads.
5. Write a new Mode 2 WAVE with the matching Mode 2 tag (`0x6750` or `0x6770`), the original sample rate/channel/codec average-byte-rate metadata, and the exact header pages in the WAVEFORMATEX extension.
6. Place every post-header Ogg page in the output `data` chunk, including primary audio and validated auxiliary padding pages, preserving the original byte sequence and interleaving order. Mode 2 stores primary headers out-of-band; do not duplicate those header pages in the output data.

### AVI input

The canonical `0x674f` AVI provides a concrete recovery case: two primary-stream Ogg header pages (sequence 0 and 1) are preserved in one unindexed `JUNK` chunk inside `movi`; the first indexed audio page is sequence 2. A separate JUNK chunk contains an unrelated padding-stream page and must not be treated as a header.

1. Parse `hdrl` and identify the audio stream from its `strh`/`strf` pair. If more than one audio stream exists, require explicit stream selection, even when only one of those streams uses a supported Mode 1 format.
2. Parse `movi`, including nested `LIST 'rec '` containers. Enumerate candidate JUNK payloads only within validated movi bounds.
3. Parse the AVI index and resolve the selected audio stream's chunk order. Cross-check every referenced offset, chunk ID, and size against the actual chunk.
4. Inspect unindexed JUNK chunks as possible header carriers. Associate each structurally plausible sequence-0/1 carrier with its Ogg serial, then select only the carrier whose serial matches the selected stream's indexed audio pages. Reject duplicate matching carriers; ignore carriers belonging to other audio streams or auxiliary padding streams.
5. Reassemble the target Ogg logical stream in page-sequence order: recovered header pages followed by indexed audio pages. Validate serial consistency, sequence continuity, packet boundaries, and the three Vorbis header packets.
6. Write a Mode 2 WAVE. Copy only the compressed audio pages to `data`; put the recovered header pages in the Mode 2 WAVEFORMATEX extension. Preserve the source codec average byte rate from AVI `strf`; do not substitute `strh.dwRate` or derive it from the AVI byte clock.
7. Validate the output and decode it. The AVI's `dwScale`, `dwRate`, and `dwLength` describe AVI stream timing/byte accounting, not the WAVE codec profile.

Classic AVI with `idx1` is the first implementation target. OpenDML/AVI 2.0 superindexes and standard indexes (`indx`/`ix##`), AVIX segments, and unusual index-offset conventions must be explicitly implemented and tested before they are claimed as supported. Until then, detect them and fail with a specific unsupported-layout diagnostic. Do not fall back to blind physical chunk concatenation when an index is absent or inconsistent.

### Mode 1 conversion invariants

- No Vorbis re-encoding.
- The three original Vorbis header packets must be byte-identical to the recovered source packets.
- Every compressed audio packet must be retained exactly once and in logical stream order.
- The output Mode 2 WAVE must decode successfully.
- For the canonical 674f AVI, decoded PCM must match the corresponding validated reference decode with zero frame shift and the established fidelity tolerance.
- The canonical corpus remains immutable; all generated Mode 2 files are derived test artifacts.

## Mode 3 recovery

Mode 3/3+ initially targets RIFF/WAVE. It uses the profile-recovery design formerly documented under the standalone `mode3-repair/` directory:

- Inspect Mode 3/3+ metadata and use the ACM/V1 table (176 profiles) by default. The current upstream Vorbis table (88 profiles) is exposed as V2 selected with `--table search v2 --candidate N`.
- Filter by format tag, sample rate, and channel count. Neighboring average-byte-rate candidates are never selected automatically; require both `--allow-neighbor` and an explicit `--candidate N`.
- If original Mode 3 `data` begins with the three Vorbis header pages, validate and retain that exact profile, then remove those pages from the audio payload before decode and Mode 2 reconstruction. Use table-based candidate recovery only for headerless inputs. A supplied `--input_profile` must match the in-band packet identity.
- Validate candidates by full external-profile decode and decoded PCM sample count against the terminal granule. Report `structurally-consistent` only; do not treat `fact`, file size, or decoder success as proof of exact profile identity.
- A sole exact-rate RC3 candidate may be selected automatically as a table-prior choice. Multiple candidates, upstream profiles, and neighboring-rate candidates require explicit selection.
- Default to writing a Mode 2 WAVE containing the selected complete three-header profile.
- Preserve compressed packet bytes exactly during Mode 2 reconstruction; never overwrite the source. Sidecar export is optional.

Mode 3 AVI recovery is deferred. It requires a separate design for extracting WAVEFORMATEX profile clues from AVI `strf`, selecting the correct audio stream, and reconciling AVI indexes before it can be included.

## Verification strategy

The test suite must separate parser correctness, stream reconstruction, output correctness, and decode fidelity.

- RIFF/WAVE: valid Mode 1 input, multiple/odd chunks, optional `fact`, malformed sizes, truncated data, duplicate chunks, and integer-overflow boundaries.
- RIFF/AVI: canonical 674f JUNK-header fixture, unrelated padding JUNK, already-indexed headers, interleaved video/audio, nested rec lists, multiple audio streams, malformed `idx1`, bad offsets/sizes, and missing indexes.
- Ogg: bad CRC, truncated lacing/body, wrong serial, page-sequence gaps, continued packets, malformed header order, extra header packets, and header/audio cohabitation on one page.
- Mode 1 conversion: source remains byte-identical; header and audio packet payloads are preserved; output WAVE tags and extension are correct; decode succeeds; PCM sample count and alignment match reference.
- Mode 3: both table families, exact/non-key/neighbor candidates, ambiguity, malformed WAVE, embedded Mode 2 profile validation, full decode/granule verification, byte-preserving conversion, and optional sidecar export.
- Fault injection: write/flush/reopen/validation/rename failures leave no destination reported as successful and never damage the source.
- Regression: all existing MFT/CLI, DirectShow, and FFmpeg behavior remains unchanged.

## Implementation order

1. Common bounded RIFF reader and Ogg page/packet parser with unit tests.
2. Mode 1 WAVE inspection and Mode 2 writer.
3. Mode 1 classic AVI `idx1` reader, JUNK header recovery, and Mode 2 WAVE writer.
4. Full Mode 1 fixture matrix and independent decode/PCM verification.
5. Mode 3 table-provider abstraction, candidate search, validation, and packet-preserving Mode 2 WAVE output.
6. Optional canonical sidecar export and external-profile interoperability.
7. OpenDML AVI support and any additional container layouts.
8. Windows x64 qualification and then package Repair as its own release product.

Repair and Mode Converter are separate executables included together in the same Repair ZIP package.

## Mode Converter (separate product from Repair)

Mode Converter and Repair remain separate executable products with separate command names, CLI dispatch, workflows, and product responsibilities. No conversion command is added to Repair. This separation does not prohibit code reuse: both products may call the same common implementation. Shared, mode-neutral components provide header-presence detection/validation, exact profile-bundle identity and candidate deduplication, and validated output publication with paired-file rollback. Mode Converter must not reimplement those shared decisions independently. Repair's existing commands and normal behavior remain unchanged except for fixes to defects in those shared guarantees.

### Product scope

- Six directed WAVE conversions: Mode 1→Mode 2, Mode 1→Mode 3, Mode 2→Mode 1, Mode 2→Mode 3, Mode 3→Mode 1, and Mode 3→Mode 2.
- Mode 1 AVI recovery remains in Repair. Mode Converter's current input/output scope is WAVE.
- Conversion changes container/header placement and Ogg framing; it does not re-encode compressed audio packets.
- If a target profile cannot represent the original packets, conversion is rejected rather than silently re-encoding.
- Mode 3 output exports the exact selected raw three-header profile sidecar. Mode 3 input resolves from in-band headers or the legacy `nAvgBytesPerSec` selector; an exact sidecar is optional.
- Mode Converter has its own executable target, command dispatch, and tests; both executables are included in the same Repair release ZIP.

### Shared profile functions

- `identify_header_profile` validates a canonical three-header bundle and compares the exact Identification, Comment, and Setup packet payloads with the profile catalog. Ogg serial, page sequence, and CRC are framing fields, not profile identity.
- `generate_header_pages` validates a selected profile bundle, rebinds Ogg serial and sequence, recalculates CRC, and preserves packet payloads, lacing, granule positions, and flags.
- The profile catalogs contain 176 ACM/V1 profiles and 88 upstream V2 profiles.

### Build and test

The separate `mode-converter` executable target is included in the same CMake build when both ACM/V1 and upstream V2 profile-table providers are enabled (`OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON` and `OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON`). There is no separate `OVCM_REPAIR_BUILD_MODE_CONVERTER` switch. The Repair release pipeline enables both providers, builds and tests both executables, and includes `mode-converter.exe` in `ovcm-repair-x64.zip`.

The converter CLI and qualification details are documented in [Mode Converter README](mode-converter/README.md).

## Verification update — 2026-12-30

The standalone Repair workflow [52687911066](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52687911066) configured, built, and passed CTest on both Windows 2022 and Ubuntu: Core 4/4 tests and provider-enabled 10/10 tests on each platform.

The AVI suite runs a synthetic two-audio-stream AVI with distinct Ogg serials and per-stream JUNK header carriers, the canonical real 0x674f AVI/WAVE byte comparison, the real-file repair/sidecar/source-immutability case, unsupported sample-rate rejection, and the real Mode 1+ padding-stream parser case. Explicit multi-stream selection and duplicate-carrier rejection remain covered synthetically.

The real `0x676f` WAVE fixture contains an auxiliary Ogg stream (serial `0xffffffff`) with a BOS page followed by 18,188 sequential pages, each carrying one zero-length packet. The parser validates and filters these pages from the primary audio-page output. The provider-enabled Mode 1 decode test feeds the extracted primary stream to upstream libvorbis and verifies decoded sample count against the primary EOS granule. The legacy fact value (9,792) is advisory because the primary EOS granule is 529,200; the Mode 2 writer normalizes the output fact count to 529,200.

This is source/build/test qualification, not release qualification. The combined Repair + Mode Converter package still requires successful package/assembly validation. The AVI parser remains limited to one classic `movi`, one top-level `idx1` followed only by ancillary `JUNK`/`LIST INFO` metadata, two validated classic offset bases, and validated `AVIIF_LIST` entries for `LIST 'rec '` records; OpenDML/AVIX and other index conventions remain unsupported. Real multi-stream AVI corpus coverage and independent PCM comparison for each selected real stream remain outstanding. The active implementation is under `mode-converter/`.


## Claude review correction and verification — 2026-12-30

The Mode 1+ and Mode 3 review changes and subsequent test corrections are verified by Repair workflow [52690313073](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52690313073), on test-fix source commit `505c88bfe597d68c31a684acc85bd459a0571ed5`:

- Windows 2022 and Ubuntu core configurations: 4/4 CTest passed each.
- Windows 2022 and Ubuntu RC3 + upstream provider configurations: 10/10 CTest passed each.
- The real Mode 1+ WAVE fixture passes parsing, Mode 2 construction/validation, and upstream libvorbis decode/granule comparison. Its output fact is checked for normalization to the primary EOS granule.
- Mode 3 decoder and real-fixture CLI tests pass with structural-consistency assessment and upstream-without-explicit-candidate rejection.
- Existing output destinations are always refused; no overwrite option or API is available.

Repair and Mode Converter are included together in the Repair release ZIP; the unified Windows x64 package build and assembly validation passed in [run 52973210386](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210386). Real multi-stream AVI corpus validation and broader legacy Mode 3 profile coverage remain outstanding.


## Verified Mode 1+ auxiliary-page preservation — 2026-12-30

Repair workflow [52692086706](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52692086706), testing source commit `3daaacb0cc92999b4d672d96ac4a35c8551bb79c`, passed all four Windows 2022/Ubuntu matrix jobs: core 4/4 and RC3 + upstream provider-enabled 10/10 on each platform. The real `0x676f` WAVE test verifies that all post-header Ogg pages (primary audio and auxiliary serial-`0xffffffff` padding) are retained byte-for-byte and in original order in Mode 2 `data`; the provider-enabled decode test feeds the complete data sequence and confirms upstream libvorbis ignores the auxiliary serial while decoding the primary stream. Mode 1+ `fact` is advisory and output is normalized to the primary EOS granule. This historical Repair test predates the current combined Repair + Mode Converter release package.


## Real Mode 1+ AVI fixture verification

Repair workflow [52693154701](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52693154701), source commit `5861d7e2889967e80c6f78c705370371e7ca956e`, passed Core 4/4 and provider-enabled 10/10 CTest on Windows 2022 and Ubuntu. The provider-enabled Mode 1 decode test now parses the real `test-data/avi/ovcm-676f.avi`, constructs and validates its Mode 2 WAVE output with byte-identical `data` pages, and decodes the complete recovered page sequence with upstream libvorbis, matching the terminal granule. This supplements the real `0x676f` WAVE test and the canonical `0x674f` AVI/WAVE comparison.


## Mode 3 automatic-selection warning

A sole exact-rate ACM/V1 match is only a table-prior inference; it does not validate every WAVE header field or prove recovery of the original profile. A user test changed `nAvgBytesPerSec` to 8000 and the prior implementation still wrote output. Automatic selection remains a table-prior inference and does not validate every WAVE header field or prove exact setup identity. Treat it as provisional evidence. A successful decode and matching terminal granule still do not prove exact setup-profile identity.


## Classic AVI idx1 offset compatibility update

The Mode 1 AVI parser now resolves two classic idx1 offset bases: relative to the `movi` fourcc, and relative to the first chunk after that fourcc. It tests each base against every index entry, including chunk ID, size, and duplicate-reference checks. It rejects files when neither base is consistent or when two valid bases imply different chunk mappings. OpenDML/AVIX and other index layouts remain unsupported. A synthetic regression covers the alternate first-chunk base; real-world corpus qualification is still required.


## Deferred: AVI container output (low priority)

AVI output is a possible future enhancement, not part of the current Repair scope. The current Mode 1 AVI path extracts and validates the selected audio stream and writes a Mode 2 WAVE; it does not rewrite or remux the source AVI.

If implemented later, AVI output should be a separate remuxing responsibility: preserve compressed video chunks without decoding/re-encoding them, replace or reconstruct the repaired audio stream, and regenerate or consistently update stream headers, RIFF/LIST sizes, interleaving, and indexes. It must write a new file rather than modify the source in place.

Compatibility must not assume that real-world AVI files follow one uniform layout. AVI 1.0 and OpenDML/AVI 2.0 differ, and legacy muxers may vary in index offset conventions, chunk ordering, nested record lists, padding, and header consistency. The implementation should define explicit supported layouts, validate them against real-world samples from multiple muxers, and reject ambiguous or unsupported structures rather than guessing. AVI output is low priority and must not delay current Mode 1/Mode 3 repair work or be included in release packaging without separate qualification.


## Module boundaries

The implementation is divided by responsibility and build target:

- `common/riff`: bounded RIFF chunk tree parsing.
- `common/ogg`: Ogg page framing, CRC, sequence and audio-stream validation.
- `common/vorbis`: three-header packet/page extraction and profile-bundle validation.
- `common/mode2`: shared Mode 2 WAVE validation and construction. Both Mode 1 and Mode 3 adapters call this builder.
- `common/file`: bounded file reads, validated temporary writes, and no-clobber publication.
- `mode1-repair`: Mode 1 WAVE parsing, classic AVI recovery, and Mode 1 orchestration.
- `mode3-repair`: Mode 3 WAVE parsing, profile catalog/providers, candidate assessment, and Mode 3 orchestration.
- `cli`: command-line dispatch only.

Each low-level common responsibility has its own CMake target. The aggregate `ovcm_repair_common` interface target exposes those modules; the Mode 1 and Mode 3 implementations are separate targets that depend on it. The common layer does not depend on either repair mode.


## Module-boundary refactor verification — 2026-12-31

Repair workflow [52898991039](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52898991039) passed all four matrix jobs: Windows 2022 and Ubuntu, each in core and Mode 3 provider-enabled configurations. This verifies the module split and CLI relocation at source/build/test level; it is not release qualification.

## Legacy ACM compatibility status

The Repair package is the fourth product deliverable. It contains two separate executables: `ovcm-repair.exe` (Mode 1 and Mode 3 Repair) and `mode-converter.exe` (six directed WAVE transformations). They share common parsing/profile/output modules but have separate command surfaces and qualification criteria.

The normative reference is the immutable `legacy/vorbis.acm`, not a modern decoder. Current Repair CI proves bounded parser behavior, page/profile preservation, no-clobber output, and upstream decoder acceptance on checked-in fixtures. It does **not yet prove** that Repair-produced Mode 2 WAVE is accepted and decoded correctly by the actual legacy ACM binary. The new Windows process-local ACM interop job is wired into `repair-ci.yml`, but its first run stopped during corpus preflight because the validator incorrectly required PLUS `fact=529,200` instead of the fixture's correct legacy value `9,792`. No Repair output reached the old ACM decoder in that run. Canonical corpus regeneration and a passing rerun are required before this status changes. Do not describe Repair as fully legacy-compatible until a process-local ACM decoder probe verifies Mode 1 WAVE -> Mode 2, classic AVI -> Mode 2, and Mode 3/3+ -> Mode 2 outputs against legacy ACM PCM and sample counts.

Mode 3 candidate decode success and terminal-granule agreement establish structural consistency only; they do not prove exact profile identity. The historical ACM reconstructs setup from ordinary WAVEFORMATEX fields; Mode 3 has no private profile extension. The Mode 2 output must carry the selected legacy profile's `nAvgBytesPerSec` value. Ambiguous or unverified candidates must remain explicitly provisional.

See [the compatibility matrix](../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md) and [Issue #77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77).
