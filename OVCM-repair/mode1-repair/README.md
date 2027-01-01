# Mode 1 Repair

**Legacy ACM acceptance status:** structural and upstream-decoder tests are not proof of old-ACM compatibility. The dedicated process-local old-ACM test now covers Mode 1 WAVE and classic AVI to Mode 2 output, but the initial run stopped at pre-refresh test-data validation; the actual output decode is still pending. The canonical test corpus must first be regenerated from immutable `legacy/vorbis.acm`.

Tags: DES, SCP, TST | Owner: `OVCM-repair/mode1-repair/README.md` | Updated: 2026-12-31

**Status (2027-01-01):** Mode 1 WAVE/classic AVI recovery and its CLI handler are implemented. Standard Repair build+CTest passed all four Windows/Ubuntu configurations in [run 53089972525](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972525). The immutable-ACM Mode 1 WAVE/AVI output-decode job has not yet reached the decoder: its initial preflight used a faulty PLUS `fact` assumption, now corrected, and the schema-3 corpus refresh remains pending. Old-ACM acceptance is not yet verified.

## Purpose

Recover the original in-band Vorbis headers from legacy Mode 1 RIFF/WAVE and RIFF/AVI files and create a new Mode 2 WAVE file. The source is never modified. The repair tool does not use DirectShow or another media playback graph to discover headers; it parses the container and Ogg bytes directly.

## Canonical profile-bundle interoperability

The headers recovered from Mode 1 are exported internally as the same raw three-header Ogg-page bundle used by `vorbis.exe --profile-out` and FFmpeg `-profile_out`. The Mode 1 repair path may optionally write this exact bundle as an external sidecar for inspection or reuse. It must not add a Repair-specific wrapper or Mode 2's 8-byte version prefix to the sidecar.

For Mode 2 WAVE output, the writer stores the same bundle after the required 8-byte legacy version prefix in the WAVEFORMATEX extension. The prefix is not part of the external profile file. A bundle is accepted only after the common Ogg/ Vorbis validation and stream-format compatibility checks.

## Input and output

- Mode 1 WAVE tags: `0x674f` and `0x676f`.
- Mode 1 AVI: audio `strf` must identify one of the Mode 1 tags.
- Output WAVE tags: `0x6750` and `0x6770`, preserving the base/plus family.
- Output Mode 2 `fmt ` extension: the 8-byte legacy version prefix followed by the exact complete Ogg pages carrying the Identification, Comment, and Setup packets, with the required single zero alignment byte if the extension length is odd.
- Output `data`: the original compressed audio pages after the header pages. Do not decode/re-encode.

## WAVE recovery

The Mode 1-specific WAVE parser and Mode 2 builder are implemented in `OVCM-repair/mode1-repair/mode1_wave.cpp`. Shared RIFF/Ogg parsing primitives remain in `OVCM-repair/common/repair_format.cpp`:

- Parses the bounded RIFF/WAVE chunk tree and requires one 26-byte Mode 1 `fmt ` chunk with the two known legacy version DWORDs.
- Concatenates top-level `data` chunks in file order, validates the Ogg logical stream and exact three ordered Vorbis header packets, and matches Identification Header sample rate/channels against WAVEFORMATEX.
- Requires a terminal Ogg EOS page. A `fact` chunk must be structurally valid (single 4-byte value), but Mode 1+ (`0x676f`) treats its legacy count as advisory because canonical files contain a stale constant. The primary Ogg EOS granule is authoritative; the Mode 2 writer normalizes a representable output `fact` value to that granule. Base Mode 1 (`0x674f`) retains strict `fact`/granule agreement.
- Separates complete header pages from the first non-header page onward. Header/audio cohabitation on one Ogg page is rejected.
- Builds a Mode 2 WAVE in memory, preserving the version prefix, profile bundle, audio-page bytes, and top-level ancillary RIFF chunks. No compressed packet is re-encoded.

The `ovcm-repair -m mode1 -i INPUT.wav -o OUTPUT.wav` command reads the source without modification, writes a unique temporary sibling, flushes and reopens it, structurally validates the Mode 2 WAVE and Ogg framing, then atomically installs the destination. Existing destinations are always refused; no replacement option exists. It rejects identical input/output paths. When profile export requests a second output, both destination paths are checked before either output is written; all existing destinations, including directories, are rejected. This prevents an invalid sidecar destination from causing a newly written Mode 2 WAVE to be left behind. The two-file publication is still sequential rather than a fully atomic multi-file transaction, so a later I/O failure during publication can leave the first output installed. Focused tests cover synthetic RIFF/Ogg inputs, CRC rejection, profile/header preservation, audio-page preservation, Mode 2 tag/extension generation, Mode 1+ advisory `fact` normalization, source immutability, no-clobber output, same-path rejection, and preflight rejection of an existing sidecar and directory destination.

The in-memory writer preserves top-level ancillary chunks, normalizing a structurally valid `fact` value to the primary EOS granule when representable. The filesystem path uses exclusive temporary-file creation, flush-to-disk, reopen/byte comparison, Mode 2 structural/stream validation, and atomic no-clobber installation; existing destinations can never be replaced. Both `-m mode1` and `-m mode1-avi` accept optional `--output_profile DIRECTORY` (or `-op DIRECTORY`) to export the exact recovered three-header bundle as `output_profile.vorbis` inside an existing directory. The legacy `--profile-out FILE` spelling remains accepted for compatibility. Platform-specific Windows and POSIX output-installation paths are exercised by the Repair CI matrix.

## AVI recovery

### Known canonical layout

The canonical `0x674f` AVI stores two primary-stream Ogg header pages (sequence 0 and sequence 1) in one unindexed `JUNK` chunk within `movi`. A separate JUNK chunk carries an auxiliary padding-stream page (serial `0xffffffff`) and is not part of the target audio stream. The first indexed audio page is sequence 2.

This layout is documented in [MODE1-AVI-MISSING-BOS-ANALYSIS.md](../../docs/development/MODE1-AVI-MISSING-BOS-ANALYSIS.md). The existing `test-data/tools/restore_mode1_avi_headers.py` is a fixture-preparation utility, not the product implementation; it creates a derived AVI for decoder regression tests and does not create Mode 2 WAVE output.

### Implemented first-stage parser and current limits

1. Parse RIFF/AVI top-level chunks and the `LIST 'hdrl'` stream list.
2. Identify the audio stream using `strh.fccType == 'auds'` and its matching `strf`. Require explicit selection whenever multiple audio streams exist, including when only one stream is a supported Mode 1 candidate.
3. Parse `LIST 'movi'` recursively, including `LIST 'rec '` nesting, while preserving exact file offsets and chunk sizes.
4. Read `idx1` and validate the selected audio entries against actual chunks. Reassemble audio chunks in index order; do not assume physical file order is sufficient.
5. Scan unindexed JUNK chunks only as bounded candidates. Associate sequence-0/1 candidates with their Ogg serial and select the one matching the chosen stream's indexed audio pages. Ignore other streams' carriers; reject duplicate carriers for the selected serial. The common Ogg parser then validates CRCs, packet order, and continuity.
6. Verify that the first indexed audio page continues the same serial and next sequence number. Exclude unrelated padding-stream JUNK pages.
7. Create a Mode 2 WAVE with recovered header pages in `fmt ` and indexed audio pages in `data`.

### Index support

The source implementation supports one classic AVI `movi` and one `idx1`. It resolves two common classic offset bases by validating every index entry against the actual `movi` chunks: offsets relative to the `movi` fourcc and offsets relative to the first chunk after that fourcc. If neither base validates all entries, or if valid bases produce different mappings, the file is rejected rather than guessed. OpenDML/AVI 2.0 (`indx`, `ix##`, `odml`), AVIX/multiple `movi` segments, indexless files, and other offset conventions remain unsupported.

## Test and qualification status

The AVI test executable runs the synthetic classic AVI cases, the canonical real 0x674f AVI/WAVE byte-comparison case, the real-file repair/sidecar/source-immutability case, the unsupported-sample-rate case, and a real Mode 1+ Ogg padding-stream parser case. It prints the test name when a case fails.

Repair workflow [52687911066](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52687911066) passed on Windows 2022 and Ubuntu before the latest review changes: Core CTest 4/4 and RC3 + upstream Mode 3 provider-enabled CTest 10/10 on each platform. The latest Repair CI is green in [run 52973210395](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210395). The canonical real AVI and WAVE fixtures are compared byte-for-byte for the recovered profile bundle and primary audio pages; real-file output, sidecar, and source-immutability checks pass.

Mode 1+ uses an auxiliary Ogg logical stream with serial `0xffffffff`. The real `0x676f` fixture contains a BOS page followed by 18,188 sequential pages, each carrying one zero-length packet. The parser validates this stream's page sequence and CRCs and filters its pages from primary audio output. The provider-enabled test decodes the extracted primary stream with upstream libvorbis and confirms its decoded sample count matches the primary EOS granule.

The canonical `0x676f` WAVE fixture has a stale `fact` value (9,792 versus primary EOS granule 529,200). The current review change accepts this legacy advisory value and normalizes the Mode 2 output to 529,200; the corresponding new integration assertion is awaiting the post-change CI result.

The multiple-audio-stream AVI test remains synthetic. Real-world multi-stream AVI fixtures, independent decode/PCM comparison for each selected real stream, broader AVI index conventions, and full product qualification remain outstanding. Repair is not included in product packages.

## Acceptance tests

- Canonical 674f AVI: recover the two header pages from the correct JUNK chunk and ignore the padding-stream JUNK page.
- Derived Mode 2 WAVE: correct tag, sample rate, channels, version prefix, complete header bundle, and data pages beginning at sequence 2.
- Source AVI/WAVE checksum unchanged.
- All audio packet payloads preserved exactly once and in order.
- Output decodes through the ordinary Mode 2 path and matches the corresponding Mode 1 reference PCM in frame count and alignment.
- Malformed RIFF, malformed index, invalid Ogg CRC, serial mismatch, sequence gap, missing setup, and ambiguous JUNK candidates are rejected.
- No release/package integration until the Windows x64 and cross-platform parser/decoder tests pass.

## Boundary with experimental conversion

Mode 1 Repair has one normative output: a new Mode 2 WAVE file with the original compressed audio packets preserved. It does not expose Mode 1-to-Mode 3 conversion, Mode 2-to-Mode 1 conversion, or any other mode-conversion behavior.

General Mode 1/Mode 2/Mode 3 directed conversions belong to the separate `OVCM-repair/mode-converter/` executable. Repair does not dispatch conversion commands or depend on the converter CLI; both executables share mode-neutral common modules and are built together when both profile providers are enabled.



## Multiple AVI audio streams and validation

When an AVI contains multiple audio streams, `--stream N` is mandatory. The parser resolves the selected `NNwb` chunks through `idx1`, reads the first selected Ogg page's serial number, and accepts only a structurally plausible sequence-0/1 JUNK header carrier with that same serial. Header carriers for other audio streams are ignored. More than one matching carrier is an error. If the selected audio stream already contains its BOS/header pages in indexed chunks, those pages are used directly and a duplicate matching JUNK carrier is rejected.

The synthetic regression fixture contains two audio streams with distinct serials (`0x44332211` and `0x88776655`) and separate JUNK header carriers. It verifies automatic-selection rejection, explicit recovery of each stream's own profile/audio pages, and duplicate-carrier rejection. The Windows and Ubuntu core CTest configurations passed 4/4 tests each in [Repair workflow 52678532770](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52678532770).

This is a synthetic multi-stream regression, not evidence that every real-world AVI index convention is supported. The parser remains limited to one classic `movi` and one `idx1`. It supports the `movi`-fourcc and first-chunk-after-`movi` offset bases, but OpenDML/AVIX and other index bases remain rejected.


## Review follow-up verification

The updated Mode 1+ fact policy and real fixture conversion assertion passed in Repair workflow [52690313073](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52690313073): core CTest 4/4 and provider-enabled CTest 10/10 on both Windows 2022 and Ubuntu. The 0x676f input's legacy fact value is advisory; Mode 2 output is validated with fact normalized to the primary EOS granule. This is parser/conversion/decode regression evidence, not full Repair product qualification.


## Verified Mode 1+ auxiliary-page preservation — 2026-12-30

Repair workflow [52692086706](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52692086706), testing source commit `3daaacb0cc92999b4d672d96ac4a35c8551bb79c`, passed all four Windows 2022/Ubuntu matrix jobs: core 4/4 and RC3 + upstream provider-enabled 10/10 on each platform. The real `0x676f` WAVE test verifies that all post-header Ogg pages (primary audio and auxiliary serial-`0xffffffff` padding) are retained byte-for-byte and in original order in Mode 2 `data`; the provider-enabled decode test feeds the complete data sequence and confirms upstream libvorbis ignores the auxiliary serial while decoding the primary stream. Mode 1+ `fact` is advisory and output is normalized to the primary EOS granule. This does not qualify the experimental converter or the Repair product for release.


## Real Mode 1+ AVI verification

The real `test-data/avi/ovcm-676f.avi` fixture now passes Mode 1 AVI parsing, Mode 2 WAVE construction/validation with byte-identical recovered data pages, and upstream libvorbis decode/granule comparison. Repair workflow [52693154701](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52693154701) passed Core 4/4 and provider-enabled 10/10 CTest on Windows 2022 and Ubuntu. This does not expand the supported AVI index layout beyond the documented classic `idx1` convention.


## Destination preflight follow-up — 2026-12-31

The Mode 1 WAVE and AVI file workflows now preflight every requested output destination before writing the first output. In particular, if the requested sidecar destination already exists, whether it is a file or directory, the Mode 2 WAVE output is not created. The regression test also verifies that the existing sidecar bytes remain unchanged. This closes a known partial-output case; it does not make publication of two separate files crash-atomic. The behavior is covered by the passing Repair CI [52973210395](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210395).


## Module ownership

Mode 1-specific code is limited to Mode 1 WAVE interpretation, AVI stream/header recovery, and Mode 1 repair orchestration. RIFF parsing, Ogg validation, Vorbis header/profile-bundle handling, Mode 2 WAVE construction/validation, and safe file publication are shared modules. In particular, Mode 2 WAVE construction is not owned by Mode 1: both Mode 1 and Mode 3 call the common builder in `common/mode2`.

## Legacy ACM output verification boundary

Mode 1 Repair's Mode 2 output structurally embeds the exact recovered three-header Ogg-page bundle and preserves compressed post-header pages. The current tests also verify upstream libvorbis decode and granule agreement for representative fixtures. Those checks do not prove that the immutable historical ACM accepts the generated Mode 2 WAVEFORMATEX or produces the expected PCM.

Required legacy-oracle qualification remains open: decode the Mode 2 output using the exact `legacy/vorbis.acm` binary in a process-local probe; compare output PCM/sample count against the original ACM-authored source and Ogg EOS granule. Run this for Mode 1 WAVE and supported classic AVI input, including Mode 1+ auxiliary padding. The AVI parser supports only classic `idx1` layouts with one `movi`; OpenDML and multiple `movi` are intentionally rejected.

See [the four-product compatibility matrix](../../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md) and [Issue #77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77).
