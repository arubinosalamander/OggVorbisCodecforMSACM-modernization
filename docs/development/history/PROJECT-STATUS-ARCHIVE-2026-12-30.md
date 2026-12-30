# Project status

Updated: 2026-12-30  
Active branch: `development`  
Review batch base: `dee6032e430026e991a00504eca128ae29372e66`  
`master` has not been modified.

## Mode 3 profile handling

The default behavior remains identifier-based fixed-table lookup:

- Product/RC3 path: fixed RC3 table generated from `src/vorbisacm/dump.inl`.
- Upstream path: build-generated table from the vendored libvorbis 1.3.7 snapshot.
- The dynamic-header comparison switch remains optional and decoder-side.

An explicitly selected experimental file-I/O path is implemented in the shared bridge, `vorbis.exe`, and FFmpeg 9.1 codec adapters:

- Encode exports the exact complete three-header Ogg-page bundle used by the encoder.
- Decode reads that bundle and bypasses profile-table lookup.
- CLI options: `--profile-out FILE` and `--profile-in FILE`.
- FFmpeg private options: `profile_out=FILE` and `profile_in=FILE`.
- Sidecars are bounded to 1 MiB, validated as exactly the three Vorbis headers, and have no table fallback.
- DirectShow and MFT do not expose the sidecar options; their behavior remains unchanged.
- A syntactically valid but different same-rate/channel profile may not always be detectable because Mode 3 audio packets carry no independent setup fingerprint. The bridge test probes this boundary.

For default Mode 3/3+ encoding, the requested bitrate maps to the nearest supported quality index and the output WAVE metadata uses that profile's canonical average-bytes-per-second table key. The FFmpeg adapter obtains the canonical key from the bridge and updates output bitrate metadata. This prevents a high requested bitrate from becoming an unresolvable fixed-table lookup key.

Design and evidence: [MODE3-EXTERNAL-PROFILE-EXPERIMENT.md](../development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).

## Mode 1 AVI and seeking

The canonical `0x674f` AVI retains two Ogg header pages (BOS sequence 0 and sequence 1) concatenated in one unindexed `JUNK` chunk. A separate JUNK chunk contains a padding-stream page and must remain unindexed. The first indexed audio page is sequence 2.

The AVI Splitter does not deliver the unindexed BOS/header pages to the DirectShow transform. The decoder correctly rejects the original AVI rather than synthesizing setup from WAVEFORMATEX, which contains only the Mode 1 version prefix.

A test-only fixture utility, `test-data/tools/restore_mode1_avi_headers.py`, validates the header pages and CRCs, promotes the header bundle into an indexed audio chunk, and leaves the canonical corpus untouched.

- DirectShow run [52596686316](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686316) passed the full graph suite, including both restored-fixture filter variants.
- FFmpeg Linux runtime run [52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed the restored AVI decode with exact PCM alignment. The original AVI was rejected and produced no valid PCM.

Mode 1 WAVE headers are in-band. A nonzero input-side seek before the decoder consumes BOS/header pages cannot initialize a fresh decoder. The FFmpeg adapter now resets the existing decoder with zero preroll on start-seek metadata, preserving cached in-band setup. Same-context seeks after priming, nonzero output-side trims, 22050 Hz mono/high-bitrate cases, and pipe decoding passed in the Linux runtime run. Nonzero pre-initialization input-side seeks remain unsupported.

Analysis: [MODE1-AVI-MISSING-BOS-ANALYSIS.md](../development/MODE1-AVI-MISSING-BOS-ANALYSIS.md).

## Independent repair product implementation

The independent [`OVCM-repair/`](../../OVCM-repair/README.md) C++17 project contains Mode 1 WAVE/classic AVI recovery and Mode 3 profile assessment. It remains separate from the three shipped products and is not included in release packaging or release-qualified.

- Mode 1 WAVE: parses bounded RIFF chunks, extracts in-band Vorbis headers, and writes a new Mode 2 WAVE without re-encoding compressed packets.
- Mode 1 AVI: source implementation parses one classic `movi` plus `idx1`, selects an `auds`/`strf` stream, validates all index references, matches a sequence-0/1 JUNK header carrier to the selected stream by Ogg serial, and appends indexed audio pages. Other audio streams' header carriers are ignored; duplicate carriers for the selected serial are rejected. The `strf` codec average-byte-rate is preserved. AVI sample-rate acceptance is aligned with Mode 1 WAVE (11,025, 22,050, 44,100, and 48,000 Hz); explicit selection is required whenever multiple audio streams exist.
- Mode 1 AVI currently supports one classic `movi`, one trailing `idx1`, and two validated `idx1` offset bases: relative to the `movi` type position or to the first chunk after the `movi` fourcc. OpenDML/AVI 2.0, AVIX, multiple `movi`, other index conventions, and indexless layouts are rejected.
- Mode 3 initially supports WAVE, searches both RC3 (176 Mode 3/3+ combinations) and upstream (88 profiles) table families, validates candidates by full decode, and exports a complete external profile bundle by default.
- Mode 3 ambiguity must be reported; decoder success alone is not proof of exact profile identity.
- Optional Mode 2 conversion preserves compressed packet bytes and never overwrites the source.
- Added `common/avi_repair.hpp/.cpp`, `mode1-avi` CLI dispatch, and a synthetic `tests/avi_tests.cpp` fixture. The tests are included in the standalone Repair CI suite; see the verified 2026-12-30 results below.
- Mode 3 now has a standalone in-memory profile-catalog foundation in `OVCM-repair/mode3-repair/mode3_profile_catalog.*`: validated three-header bundles, exact-match precedence, bounded neighboring-rate search, deterministic candidate ordering, and byte-identical bundle deduplication while retaining table provenance. An opt-in RC3 provider invokes the existing Python generator to load the preserved 176-entry product table; an opt-in upstream provider builds vendored libogg/libvorbis and uses the existing encoder-based generator to load 88 upstream profiles with a recorded library version. Each provider has a conditional cardinality/version test. Synthetic catalog and both table-provider tests passed in the provider-enabled Repair CI configuration; see the verified 2026-12-30 results below. A Mode 3/3+ WAVE parser now reads the 26-byte legacy fmt layout and the optional 34-byte `OVM3` profile-average extension, concatenates multiple `data` chunks, validates target Ogg page CRC/sequence/serial/continuation/EOS framing while allowing the serial-`0xffffffff` padding stream, and records optional `fact` agreement as evidence rather than hard rejection. Synthetic parser tests cover split Ogg pages across RIFF data chunks, terminal granule/fact matching and mismatch, OVM3 metadata, serial-`0xffffffff` padding pages, and CRC rejection. A Mode 3-to-Mode 2 builder test verifies differing header/audio serials, byte-identical compressed audio, corrected `fact`, and ancillary chunk preservation. These tests passed in the provider-enabled Repair CI configuration; see the verified 2026-12-30 results below. An optional upstream-libvorbis decoder path now initializes a candidate's complete external profile, feeds the entire Ogg data stream in bounded chunks, and records decoded PCM sample count plus terminal-granule and `fact` agreement. It is compiled with `OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON` and has a synthetic encoder/decoder round-trip test. A separate evidence assessor requires decoded sample count to match terminal granule for eligibility, ranks `fact` and exact average-rate agreement as clues, retains equal-scoring candidates as ambiguous, and never claims exact profile identity. The CLI now retries bounded neighboring-rate candidates only when every exact-rate candidate fails decode/granule qualification; exact candidates that remain eligible are not diluted by neighboring profiles. Ranking tests are authored but uncompiled/unrun. A Mode 3 CLI path now reads the WAVE, loads enabled table families, searches exact/bounded-neighbor candidates, decodes and reports evidence, requires explicit `--candidate N` when the best-supported results tie, and exports the selected canonical sidecar through the atomic profile writer. An explicit `--mode2-output FILE` path now builds a Mode 2 WAVE with the selected candidate's canonical average-rate key, exact header bundle, unchanged compressed Ogg data, preserved ancillary chunks, and corrected `fact` granule when representable. Mode 2 validation now validates the external profile and audio logical stream independently, allowing their Ogg serial numbers to differ as the decoder does. `--max-delta` defaults to 10,000 bytes/sec; if both the WAVE average-rate field and optional `OVM3` key are zero, the default search spans all profiles matching sample rate/channels. The source CLI and sidecar workflow are uncompiled/unrun; qualification against real legacy Mode 3 corpus files remains unimplemented. Package/release integration is deferred until implementation and qualification are complete.

## CI status

Passed:

- Windows x64 MFT/CLI package: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) — job passed.
- Windows x64 DirectShow package: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) — job passed.
- Windows x64 FFmpeg package: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) — job passed.
- Release assembly check: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) — passed. Release publication was skipped because this was not a release-tag event.
- Mode 3 bridge round-trip, external-profile validation, and canonical-rate tests: [run 52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) — passed.
- FFmpeg Linux runtime: [run 52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) — passed WAV/Wave64/AVI, sidecar, seek, high-bitrate, and pipe tests.
- DirectShow restored Mode 1 AVI and full graph suite: [run 52596686316](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686316) — passed.
- Upstream generated-table tests: [run 52576594448](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52576594448) — passed 12/12.
- Documentation validation: [run 52598784800](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52598784800) and [run 52599484425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52599484425) — passed.

The documentation-only validation run [52667624587](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52667624587) passed. No Repair build or CTest workflow was triggered; the new AVI test cases remain uncompiled and unrun.

## Remaining limitations and follow-up

- Mode 1 nonzero input-side seeking before in-band headers have been read remains unsupported.
- Perfect detection of a different but well-formed same-format Mode 3 profile is impossible without independent stream identity evidence.
- Cross-libvorbis-version sidecar compatibility and filesystem fault-injection testing are not yet qualified.
- Mode 3 WAVE profile search, sidecar export, candidate assessment, and optional Mode 2 output are implemented and CI-tested. Broader corpus qualification and fourth-product release qualification remain to do.

## Experimental Mode converter design decision

Mode1/Mode2/Mode3 mutual conversion is assigned to a separate experimental module under `OVCM-repair/experimental/mode-converter/`; it is not part of the normative Mode 1 or Mode 3 Repair paths.

- The converter covers six directed pairs and is opt-in through `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER`, default OFF.
- Repair commands never call the converter, and the Repair core must build and pass its tests with the converter disabled or absent.
- Only stable low-level common facilities may be shared. Repair workflow logic is not a converter dependency.
- Lossless packet-preserving transformation is preferred. Re-encoding, if ever added, requires a distinct explicit operation.
- Initial converter output is WAVE only; AVI output is deferred.
- A first Mode 2 → Mode 1 source prototype exists, but no converter target, CLI dispatch, or converter-specific tests exist. The OFF-by-default CMake option remains guarded; explicitly enabling it currently fails configuration. The prototype is uncompiled and untested.



## Repair implementation progress

The independent `OVCM-repair/` C++17 project has initial Mode 1 WAVE and classic AVI source implementation on `development`.

- Added standalone `OVCM-repair/CMakeLists.txt`, defaulting the experimental converter option OFF.
- Added a bounded RIFF chunk parser with nested LIST traversal, parent bounds, odd-byte padding, and 64-bit checked arithmetic.
- Added an Ogg parser with CRC, little-endian field decoding, serial/sequence/continuation checks, exact header-page capture, and Vorbis Identification Header format extraction.
- Added an in-memory Mode 1 WAVE → Mode 2 WAVE path. It preserves the 8-byte legacy prefix, exact profile header pages, audio page bytes, and ancillary chunks; it does not re-encode.
- Added the `ovcm-repair mode1 INPUT.wav OUTPUT.wav` and `ovcm-repair mode1-avi INPUT.avi OUTPUT.wav [--stream N]` CLI paths with source/output path separation, exclusive temporary output, flush/reopen checks, Mode 2 RIFF/Ogg structural validation, and atomic replacement. Both Mode 1 commands now accept optional `--profile-out FILE`, exporting the exact recovered three-header bundle through the atomic sidecar writer; a focused test covers the WAVE path and output-path alias rejection.
- Added a classic AVI parser for `hdrl`/`strl`/`strh`/`strf`, nested `movi` chunks, `idx1` cross-checking, and recovery of two unindexed Ogg header pages from JUNK.
- Added focused C++ tests for RIFF bounds and nested LISTs, Ogg CRC/header parsing, WAVE reconstruction, byte preservation, stale `fact` rejection, source immutability, and same-path rejection.
- Expanded the synthetic AVI test source to cover unindexed JUNK-header recovery, exact indexed audio-page preservation, malformed `idx1`, invalid stream ordinals, nested `LIST rec ` traversal, OpenDML `indx` rejection, corrupt header-page CRC, header/audio packets sharing one Ogg page, and explicit selection between two audio streams with distinct Ogg serials and separate JUNK header carriers. The parser now associates candidates by selected-stream serial instead of rejecting every AVI with more than one plausible carrier; duplicate carriers for the selected serial are rejected. The fixture now also asserts each selected stream's profile serial, tests duplicate-carrier rejection, and covers a stream whose BOS/header pages are already present in indexed audio chunks. These tests passed in the core Repair CI configuration on Windows and Ubuntu; see the verified 2026-12-30 results below.
- Tightened the AVI `--stream` argument: only a non-negative decimal ordinal is accepted, overflow and trailing characters are rejected, and the parser rejects negative values other than its internal automatic-selection sentinel `-1`. Added a source-level regression case for `-2`.
- Static review found that AVI `strf` accepted arbitrary nonzero sample rates while the WAVE path restricted the supported set. The AVI parser now applies the same four-rate allowlist; documentation was corrected to match the actual multiple-audio-stream selection rule. The four-rate policy is now exposed as one shared helper used by Mode 1 WAVE, AVI `strf`, and Mode 2 output validation; a focused test covers all accepted rates and representative rejected rates. A second review found that the AVI parser rejected multiple plausible JUNK header carriers globally, even when they belonged to different audio streams. Header carriers are now matched to the selected indexed audio stream by Ogg serial, and the synthetic multi-stream fixture uses distinct serials and payloads.

**Verification status (superseded by the 2026-12-30 CI record below):** standalone Repair now configures, builds, and passes CTest on Windows and Ubuntu. The provider-enabled suite performs full libvorbis candidate decode for Mode 3 real fixtures and exercises the CLI sidecar/Mode 2 output path. The AVI core tests include synthetic multi-audio-stream selection with distinct Ogg serials. This does not yet establish complete real-world AVI compatibility, broad independent PCM fidelity for arbitrary AVI inputs, or release readiness.


## Verified Repair implementation and CI update — 2026-12-30

This section supersedes earlier statements in this document that the Repair source/tests were uncompiled or that the Mode 3 search/CLI path did not exist.

### Current verified source state

- Mode 1 WAVE and classic AVI recovery are implemented in the standalone `OVCM-repair/` project.
- Mode 1 AVI stream selection requires `--stream N` whenever more than one AVI audio stream exists. The parser resolves selected indexed audio chunks, reads their Ogg serial, and matches only the JUNK sequence-0/1 header carrier with that serial. Header carriers belonging to other audio streams are ignored; duplicate carriers for the selected serial are rejected.
- `tests/avi_tests.cpp` includes a synthetic two-audio-stream AVI with distinct Ogg serials (`0x44332211`, `0x88776655`) and separate JUNK header carriers. It verifies explicit selection of each stream, automatic-selection rejection, exact per-stream audio-page recovery, and duplicate matching-carrier rejection.
- Mode 3 WAVE profile catalog, RC3/upstream providers, candidate assessment, upstream decoder validation, sidecar export, optional Mode 2 output, and real-fixture CLI integration tests are implemented.
- The experimental Mode 2 → Mode 1 converter has an initial source prototype in `OVCM-repair/experimental/mode-converter/converter.cpp`. It is not part of the CMake build graph; the experimental option remains guarded and enabling it still fails configuration. The prototype has not been compiled or tested.

### Repair CI evidence

Standalone Repair workflow [52678532770](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52678532770) completed successfully on source commit `bbf2d47caa4285b9b0af00820fee91222ba8bc76`.

| Configuration | Windows 2022 | Ubuntu |
|---|---:|---:|
| Core | 4/4 CTest passed | 4/4 CTest passed |
| RC3 + upstream Mode 3 providers | 10/10 CTest passed | 10/10 CTest passed |

The provider-enabled suite includes real Mode 3 WAVE fixtures and CLI integration. The core suite includes the multi-audio-stream AVI/JUNK-serial selection tests. These results establish that the current Repair core and provider-enabled configurations compile and pass their CI tests on the two listed platforms.

### Remaining Repair limitations

- The Repair executable is not included in existing product packages and is not release-qualified.
- Mode 1 AVI support remains limited to one classic `movi`, one `idx1`, and the `movi_type_pos` offset convention. OpenDML/AVI 2.0, AVIX, indexless files, and alternate index-offset conventions are rejected.
- The multi-audio-stream regression is synthetic. Additional real-world AVI fixtures and independent decode/PCM comparison across those selected streams remain required.
- Filesystem fault-injection, broader real-world malformed-container corpus coverage, and final Windows product qualification remain outstanding.
- The experimental converter prototype is unbuilt and untested. It must remain isolated and excluded from packages.

## Issue #38 completion record

Issue [#38](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/38) has been updated with its final source-vendoring and compatibility evidence. The selected libogg/libvorbis trees are ordinary tracked files under `upstream/libogg/` and `upstream/libvorbis/`; 125/125 libogg and 421/421 libvorbis file blobs matched their selected upstream trees by relative path and Git blob SHA. Upstream compatibility workflow 52451598138 and coordinated product workflow 52451598141 succeeded, including the six-tag MFT/FFmpeg PCM-fidelity gate. Issue #38 remains open for maintainer review; no production RC3 dependency migration is implied.

## Repository and branch safety

All changes in this continuation remain on `development`. `master` remains at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5` and was not modified.


## AVI real-fixture and Mode 1+ padding verification — 2026-12-30

Static review found that three existing AVI test functions were defined but not called by the AVI test executable: the canonical 0x674f AVI/WAVE byte-comparison test, the real-file atomic repair/sidecar/source-immutability test, and the unsupported-sample-rate rejection test. The AVI test entry point now invokes all three and reports the failing test name on error.

The real Mode 1+ WAVE fixture (`0x676f`) contains an auxiliary Ogg logical stream with serial `0xffffffff`: one BOS page followed by 18,188 continuation pages in the fixture, each carrying exactly one zero-length packet. These pages may be interleaved with primary audio pages and may continue after the primary stream's EOS. The primary parser now validates the auxiliary stream's BOS/sequence/lacing/granule/CRC constraints, permits only the documented empty-packet page shape, filters all auxiliary pages from the extracted primary audio-page sequence, and rejects primary pages after primary EOS. A real-fixture CTest exercises this parser behavior; the provider-enabled decode test confirms the extracted primary audio decodes and its sample count matches the primary EOS granule.

The checked-in `0x676f` WAVE fixture has a stale `fact` count of 9,792 while the primary Ogg EOS granule is 529,200. The review batch changes Mode 1+ handling so `fact` is advisory and the Mode 2 output normalizes it to the primary EOS granule. This source change was subsequently verified in Repair workflow 52690313073; the follow-up test requires successful Mode 2 construction and normalized fact output.

- Repair source/test commit: `809dbc37403886f215820105743f41196243e79b`.
- Repair workflow [52687911066](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52687911066) succeeded.
- Windows 2022: Core 4/4 CTest; RC3 + upstream Mode 3 providers 10/10 CTest.
- Ubuntu: Core 4/4 CTest; RC3 + upstream Mode 3 providers 10/10 CTest.
- The canonical real 0x674f AVI/WAVE byte-comparison and real-file repair/sidecar/source-immutability tests execute and pass.
- Real multi-audio-stream AVI corpus coverage and independent per-stream PCM comparison remain outstanding. The checked-in real AVI fixture is single-stream; multi-stream selection coverage remains synthetic.
- Repair remains excluded from product packages and is not release-qualified.


## Claude review follow-up — implementation and test corrections

The review batch based on `dee6032e430026e991a00504eca128ae29372e66` addresses the reported Mode 1 and Mode 3 defects:

- Mode 1+ auxiliary serial `0xffffffff` pages are validated as a separate empty-packet logical stream, including CRC, BOS, sequence, lacing, granule, and pages after primary EOS. They are excluded from the primary decoder-facing audio view but retained in the Mode 2 `data` chunk byte-for-byte and in original order; the original primary audio-page bytes remain unchanged.
- Mode 1+ `fact` is advisory because the canonical plus corpus stores a legacy constant. Mode 2 output rewrites a structurally valid `fact` count to the primary EOS granule. Mode 2 validation no longer treats a stale count as a fatal error.
- Mode 3 candidate assessment reports structural consistency rather than ranking duration clues as identity evidence. RC3 is the default source; upstream requires explicit `--source upstream` and `--candidate`. Neighbor-rate selection requires `--allow-neighbor` and explicit `--candidate`. Automatic selection is limited to one exact-rate RC3 candidate and still does not claim exact identity.
- Output writers now refuse existing destinations by default. CLI replacement requires explicit `--overwrite`; the no-overwrite install is atomic/no-clobber.
- The Repair directory is renamed from the typo `OCVM-repair/` to `OVCM-repair/`.

Follow-up test commit `505c88bfe597d68c31a684acc85bd459a0571ed5` corrected both findings. Repair workflow [52690313073](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52690313073) then passed core 4/4 and provider-enabled 10/10 on Windows 2022 and Ubuntu.


## Review-batch CI follow-up — 2026-12-30

The review implementation was committed as `1ad42a0e60f89ed74529fe2b8c74e0313342bf70`. Its first CI run `52690058191` found two test integration defects, not a source compile failure in the core configuration:

- Ubuntu core: 3/4 passed; the real Mode 1+ test still expected the old strict rejection of stale `fact` metadata.
- Ubuntu provider-enabled: build failed because `mode3_decode_tests.cpp` still referenced the removed `best_candidate_indices` API.

Follow-up test commit: `505c88bfe597d68c31a684acc85bd459a0571ed5`. It changes the Mode 1+ test to require successful Mode 2 conversion and normalized `fact`, and updates the Mode 3 decoder test to assert structural consistency. Repair workflow 52690313073 subsequently passed on Windows 2022 and Ubuntu, confirming both test corrections.

The directory rename, RC3/upstream candidate policy, no-clobber output default, and experiment/release-workflow documentation are present on `development` and the post-fix Repair matrix is green. The FAST_HYPOT concern was subsequently investigated and resolved on development; see the verification section below.


## Verified Claude review follow-up — 2026-12-30

Repair workflow [52690313073](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52690313073), testing source commit `505c88bfe597d68c31a684acc85bd459a0571ed5`, passed all four matrix jobs:

| Configuration | Windows 2022 | Ubuntu |
|---|---:|---:|
| Core | 4/4 | 4/4 |
| RC3 + upstream providers | 10/10 | 10/10 |

This verifies the reviewed Mode 1+ padding/fact changes, Mode 3 candidate-policy changes, output no-clobber tests, and the existing real-fixture regression set on the listed platforms. It does not establish release qualification or broad corpus compatibility. The auxiliary-page preservation follow-up was added in source commit `3daaacb0cc92999b4d672d96ac4a35c8551bb79c` and passed Repair workflow 52692086706.

At this review checkpoint FAST_HYPOT was still under investigation; the later implementation and verification are recorded below.


## Verified Mode 1+ auxiliary-page preservation — 2026-12-30

Repair workflow [52692086706](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52692086706), testing source commit `3daaacb0cc92999b4d672d96ac4a35c8551bb79c`, passed all four Windows 2022/Ubuntu matrix jobs: core 4/4 and RC3 + upstream provider-enabled 10/10 on each platform. The real `0x676f` WAVE test verifies that all post-header Ogg pages (primary audio and auxiliary serial-`0xffffffff` padding) are retained byte-for-byte and in original order in Mode 2 `data`; the provider-enabled decode test feeds the complete data sequence and confirms upstream libvorbis ignores the auxiliary serial while decoding the primary stream. Mode 1+ `fact` is advisory and output is normalized to the primary EOS granule. This does not qualify the experimental converter or the Repair product for release.


## Real Mode 1+ AVI verification — 2026-12-30

Repair workflow [52693154701](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52693154701), testing source commit `5861d7e2889967e80c6f78c705370371e7ca956e`, passed all four Windows 2022/Ubuntu matrix jobs: core 4/4 and RC3 + upstream provider-enabled 10/10 on each platform. The provider-enabled Mode 1 test now exercises the real `0x676f` AVI: AVI parsing, Mode 2 WAVE construction and structural validation, byte-identical `data` page retention, and upstream libvorbis decode with terminal-granule agreement. The real `0x676f` WAVE path also verifies auxiliary padding-page preservation and `fact` normalization. CodeQL scan [52693154702](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52693154702) succeeded. The subsequent FAST_HYPOT numerical and bitstream verification is recorded below.


## FAST_HYPOT numerical and bitstream validation — 2026-12-30

The proposed float-preserving coupling helper has now been applied on development to both
`src/libvorbis/lib/psy.c` and `experiments/src/libvorbis/lib/psy.c`. The two files remain
identical. Only the two `couple_point()` call sites were changed; neither `os.h` file
was modified. The helper retains the legacy Windows float sum and square-root path for
normal finite sums, and recomputes in double for zero, subnormal, or overflowing sums.
The non-Windows path retains the existing double-precision `hypot` behavior.

- Source implementation commit: `deff4b52218854a0ef14a35372ff5f422973087d`.
- Idempotent validation-harness follow-up: `7a30039df8e5b7af9d74348ea0b65356dd5a079e`.
- Pre-adoption A/B/C run [52698342781](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698342781) passed on Windows 2022 / MSVC 19.44. The v0.1.2 baseline (A), development source (B), and temporary candidate (C) produced identical Ogg packet payloads and decoded PCM bytes in all 120 cases.
- Post-adoption A/B/C run [52698898991](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698898991) also passed. All 120 cases were identical for packet payloads and decoded PCM across A/B/C.
- Each matrix covered four stereo PCM inputs (the repository input plus deterministic 44.1 kHz transient-heavy, high-level, and low-level fixtures), six modes (1, 2, 3, 1+, 2+, 3+), and five quality indices (0, 1, 5, 8, 10). This is exact cross-build parity, not a claim that lossy decoded PCM equals source PCM.
- The MSVC numerical probe passed 83,521 exponent-boundary pairs and 500,000 deterministic random pairs. It checked 289,846 normal-float-path and 293,675 double-fallback cases.
- CodeQL scan [52698739738](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739738) passed against the source commit containing the helper. No open CodeQL issue group was found for `src/libvorbis/lib/psy.c`.
- Product MFT build/test and CLI encode/decode matrix [52698739623](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739623), isolated experiments codec CI [52698739714](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739714), and libvorbis AddressSanitizer security regression [52698739847](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739847) all passed.

The result supports retaining the helper: no packet or decoded-PCM differences were found in the tested corpus, while the MSVC numerical probe confirms the double fallback behaves as intended outside the normal float range. The validation harness is under `fast-hypot-validation/`; it applies or verifies the candidate only in temporary copies. The implementation is on `development` only. No merge, tag, or release publication was performed.


## User-reported Repair verification and Mode 3 header limitation — 2026-12-30

The user reports a further local validation pass: both tables enabled, 10/10 tests passed; Mode 1 fixtures 0x674f and 0x676f repaired successfully in both WAVE and AVI (four cases); Mode 3 fixtures 0x6751 and 0x6771 automatically selected RC3 candidates. These are user-run results, not a new CI run performed by this assistant.

The same user test found a Mode 3 limitation: changing `nAvgBytesPerSec` to 8000 still resulted in automatic confirmation with a warning and output writing. Automatic selection is therefore a table-prior inference, not a reliable integrity check for this header field or proof of original profile identity. The Mode 3 user documentation now states this limitation and recommends independent verification for important files.

Mode 1 AVI still needs broader real-world coverage, especially multi-audio-stream inputs and alternate classic AVI index conventions. The existing canonical 0x676f AVI CI path verifies parsing, Mode 2 construction, byte retention, and upstream decode/granule agreement; it does not replace broad AVI/player playback qualification.


## Repair AVI parser design update — 2026-12-30

Implemented on `development`: classic AVI `idx1` resolution now tests two common offset bases (the `movi` fourcc and the first chunk after it) against all entries, validating exact chunk IDs/sizes and rejecting duplicates or ambiguous mappings. A synthetic regression covers the second base. This expands the supported classic AVI subset; it does not add OpenDML/AVIX support or establish broad real-world compatibility. Windows/Ubuntu CI must pass before this change is treated as verified.


## AVI idx1 whole-index validation follow-up — 2026-12-30

Repair workflow [52704571667](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52704571667) passed all four Windows 2022/Ubuntu core and Mode 3 provider-enabled jobs for commit `7d108e9798e18dc17d380e1eabcd5b369ec7d639`. The alternate classic `idx1` offset-base regression therefore passed on both platforms.

A further test was added in commit `75a98b530f3649431eb61f157006421a43e3641d`: it builds a two-audio-stream AVI using the alternate offset base, keeps the selected stream's index entry valid, corrupts only the unselected stream's index entry, and expects parsing to reject the file. This verifies that the parser validates the complete `idx1` table rather than silently ignoring malformed entries for an unselected stream. Repair workflow [52705176737](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52705176737) completed successfully: all four Windows 2022/Ubuntu core and Mode 3 provider-enabled jobs passed. CodeQL [run 52705176854](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52705176854) also completed successfully.

The supported scope remains one classic `movi` and one `idx1`, with the two documented offset bases. OpenDML/AVIX, multiple `movi` segments, and other index conventions remain unsupported. Synthetic regression success is not broad real-world AVI/player qualification.



## Legacy AVI corpus availability and interim qualification strategy — 2026-12-30

A broader real-world AVI muxer corpus is not immediately available. Development will therefore continue without blocking on external legacy-file collection.

Interim work will prioritize static review of the custom RIFF/AVI parser, synthetic positive and negative fixtures, regression tests against the repository's existing canonical Mode 1 AVI/WAVE fixtures, and Windows/Ubuntu CI. These checks validate implemented structures and known cases only; they do not establish compatibility with uncollected VirtualDub, VirtualDubMod, AviSynth, DivX/Xvid, x264vfw, capture-device, or other historical AVI outputs.

The current parser remains deliberately narrow: one classic movi, one idx1, and the two validated classic idx1 offset bases. OpenDML/AVIX and other unsupported layouts remain rejected. AVI output remains deferred and low priority.

A source review checkpoint inspected `common/avi_repair.cpp`, `common/avi_repair.hpp`, `tests/avi_tests.cpp`, and the shared RIFF parser. The review confirmed the existing bounded RIFF traversal, whole-index mapping checks, explicit multi-audio-stream selection, Ogg page validation, and canonical AVI/WAVE comparison test. No source change was made in this review checkpoint, and no new build or test execution is claimed.


## Deferred AVI container output — 2026-12-30

AVI container output is recorded as a low-priority future enhancement in `OVCM-repair/README.md`. Current Repair behavior remains Mode 1 AVI input to Mode 2 WAVE output; no AVI remuxing or source-AVI rewriting is implemented.

Any future AVI output should be a separate remuxing feature that copies compressed video chunks without decoding/re-encoding, reconstructs the repaired audio stream, and consistently updates AVI stream headers, RIFF/LIST sizes, interleaving, and indexes. It must write a new file and receive independent compatibility qualification.

Real-world AVI layout variation is an explicit risk: AVI 1.0 versus OpenDML/AVI 2.0, index offset conventions, chunk ordering, nested record lists, padding, and inconsistent legacy headers. Support should be declared per validated layout and muxer corpus; ambiguous or unsupported inputs must be rejected rather than guessed. This documentation change does not expand the current parser's supported formats or claim broad AVI compatibility.


## Classic AVI idx1 placement hardening — 2026-12-30

The classic AVI parser now requires the single `idx1` chunk to be the final top-level chunk, in addition to requiring it to follow the single `movi` list. This matches the documented AVI 1.0 form (`hdrl`, `movi`, optional `idx1`) and keeps the parser's declared scope explicit. Top-level chunks after `idx1` are rejected rather than silently accepted.

Synthetic negative regressions now cover an empty `idx1`, duplicate `idx1` chunks, and a top-level `JUNK` chunk after `idx1`. Existing malformed-offset and whole-index validation tests remain in place.

- Parser change: `638af74536b44724f165af9d26c12936730e4247`.
- Test change: `8269343e95b27f9d421ccecc072dcfdf244da78e`.
- The implementation and new tests have been committed to `development`. CI/build/test verification for these commits is pending; no pass is claimed yet.
- No changes were made to `master`; no merge, release, tag, package publication, or workflow dispatch was performed.


## AVIIF_LIST / LIST rec index-entry support — 2026-12-30

A second AVI 1.0 index review found that valid classic `idx1` tables can contain entries for interleaved `LIST 'rec '` records. Such entries set `AVIIF_LIST` (0x00000001), store the list type (`rec `) in the index FOURCC, and refer to the LIST chunk header. The previous whole-index validator treated every entry as a non-LIST chunk and would reject this documented layout.

The validator now interprets the `AVIIF_LIST` flag explicitly: LIST entries must resolve to an actual LIST chunk whose list type matches the index FOURCC; ordinary entries must resolve to a non-LIST chunk whose chunk ID matches. Both forms must still match the exact payload size and must not duplicate a physical chunk mapping. The selected audio stream is still extracted only from its `##wb` entries.

A synthetic fixture now places the selected audio chunk inside a `LIST 'rec '` record and indexes both the record and audio chunk. This complements the existing nested-record test, which did not previously include the record-list entry in `idx1`.

- Parser change: `a5d7c8b6abd90360c8972a7231f30d7237a053d4`.
- Regression test change: `55186d5137279571069cae04a3801a293e6b955d`.
- Windows/Ubuntu CI and CodeQL for this follow-up are pending; no pass is claimed yet.
- This is classic AVI 1.0 `idx1` support only; it does not add OpenDML/AVIX support or establish broad real-world corpus compatibility.


## Classic AVI index hardening verification — 2026-12-30

Repair workflow [52714518490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52714518490), testing source/test commit `55186d5137279571069cae04a3801a293e6b955d`, completed successfully on all four matrix jobs:

| Configuration | Windows 2022 | Ubuntu |
|---|---:|---:|
| Core | Passed | Passed |
| RC3 + upstream Mode 3 providers | Passed | Passed |

This run includes the new synthetic regressions for empty/duplicate `idx1`, a top-level chunk after `idx1`, and an indexed `LIST 'rec '` record using `AVIIF_LIST`, as well as the existing canonical AVI/WAVE and stream-selection tests.

CodeQL workflow [52714518542](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52714518542) completed successfully: Actions, Python, C/C++, and deduplicated issue processing all passed. Documentation workflow [52714765335](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52714765335) passed for the README scope update.

A further Repair workflow [52714765325](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52714765325) was automatically triggered by the README-only follow-up and remained in progress at this status update. The exact source/test commit above has already passed the full four-job matrix; no additional result is claimed for the README-triggered rerun.
