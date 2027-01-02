# Legacy ACM compatibility contract and four-product qualification matrix

Tags: DES, STS, SCP, TST, CI | Owner: `docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md` | Updated: 2027-01-01

## Normative compatibility rule

The observable behavior of the preserved original `legacy/vorbis.acm` is the compatibility oracle. A modern component is correct only when it reproduces the relevant legacy behavior for the same format/profile/input contract. A modern implementation's internal consistency, its own encoder/decoder round-trip, or agreement with another modern component is not a substitute for this oracle.

The historical ACM driver and source are immutable reference material. Never modify, rebuild, patch, install, register, or package them as part of product remediation. Build only isolated process-local probes that load the exact checked-in binary. Do not modify `master`, publish a release, or create/move tags without separate authorization.

Binary identity:
- File: `legacy/vorbis.acm`
- Git blob SHA-1: `b3cbe91134df92b67f1201000778f98724c098a9`
- Size: 1,359,872 bytes
- Historical source references: `src/vorbisacm/codec.cpp`, `src/vorbisacm/encode.cpp`, `src/vorbisacm/decode.cpp`; these are read-only behavioral evidence, not a build target.

## Confirmed behavior from source inspection

### Profile selection

`oggFormatToIndex()` in `src/vorbisacm/codec.cpp` scans the 88-entry `aOggFormatIndexToDetail` table. It first filters by sample rate, channel count, and bits per sample, then chooses the entry with the smallest absolute difference between the input `nAvgBytesPerSec` and the table entry. An exact match stops the scan. Equal-distance ties retain the first matching entry in table order. If no entry matches the rate/channel/bit-depth tuple, the initialized index-zero fallback remains; callers must not treat unsupported tuples as valid.

The selected table entry supplies the Vorbis quality value used by `COggVorbisEncode::Create()`. The encoder calls `vorbis_encode_init_vbr()`; the nominal average byte rate is a profile-selection key, not an ABR target and not a measurement of the resulting payload.

Consequences for compatibility:
- Preserve the nominal profile selector wherever a legacy ACM consumer uses it.
- Do not replace it with `ceil(compressed_bytes * sample_rate / pcm_frames)` merely because that value estimates duration.
- When recovering a Mode 3 profile, implement the historical nearest-entry and first-on-tie rule if the goal is to reproduce ACM selection. A Repair tool may reject ambiguous/corrupt cases conservatively, but must not silently claim that a neighboring profile is the original one.
- The exact selected profile identity, not a modern codec's computed bitrate, determines Mode 3 setup reconstruction.

### Header layouts and decode initialization

The normal PCM-to-ACM encoder path sets its mode flags from the PCM source tag. Therefore the apparent Mode 2/Mode 3 header-suppression branch in `encode.cpp` is not activated by the normal encode call. Historical binary observations and source control flow agree that all six tags emit in-band Vorbis headers.

- Mode 1/1+: decoder initializes from the in-band Ogg stream.
- Mode 2/2+: decoder seeds Ogg sync from the WAVEFORMATEX extra bytes (the legacy version prefix plus the duplicated header pages); the in-band headers are also present and consumed/skipped through the normal stream path.
- Mode 3/3+: decoder copies the incoming legacy WAVE format fields, changes the tag to Mode 2/2+, calls `oggFormatMakeupExtraByte()`, and seeds the generated header pages. That reconstruction uses the legacy format fields, including `nAvgBytesPerSec`.
- PLUS variants are pseudo-CBR: Vorbis audio remains VBR; a separate padding logical stream may be emitted. Padding is not audio and must not be passed to Vorbis synthesis.

### Limits and source-level caveats

Source inspection explains intended paths but does not prove every runtime edge case. The old decoder's state machine, partial-buffer handling, stream-reset behavior, and seeking limitations require separate oracle experiments. In particular, do not claim arbitrary-time seek correctness from header availability or a successful sequential decode.

## Product scope: four products

The four supported product deliverables are:

1. **MFT/CLI** — Media Foundation Transform plus `vorbis.exe` command-line interface, under `mf-transform/`.
2. **DirectShow** — source/parser and decoder filters, under `directshow/`.
3. **FFmpeg 9.1** — external FFmpeg integration/patch set, under `ffmpeg/`.
4. **OVCM Repair package** — `ovcm-repair.exe` (two repair paths) and the distinct `mode-converter.exe`, shipped together in one `ovcm-repair-x64.zip`. Repair and Converter remain separate executables and acceptance scopes, but the combined package is the fourth product deliverable.

The repository-level `upstream/` codec migration is a successor implementation track, not a fifth product. `experiments/` is the specification-reproduction/oracle track, not a product. The historical ACM is not a product.

## Product qualification matrix

| Product | Supported responsibility | Legacy-oracle evidence required | Current evidence / limit |
|---|---|---|---|
| MFT/CLI | Encode/decode all six WAVE tags; MFT media-type negotiation and streaming; CLI WAVE I/O and profile options | Compare produced headers/profile metadata with Vorbis.acm; decode Vorbis.acm-produced fixtures; compare PCM over the common decoded prefix and report frame deltas separately; include fragmented buffers, EOS, reset, malformed/truncated input | [Oracle run 53120005637](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120005637) passed 528 Vorbis.acm encode → MFT/CLI decode cases, 528 Vorbis.acm self-decode attempts, and 528 MFT/CLI encode → Vorbis.acm decode attempts. Ten Vorbis.acm self-decode cells returned zero PCM; eight MFT/CLI outputs also returned zero, all within those same ten cells. The oracle now enforces that per-profile/per-tag baseline. Profile 11 / 48-kHz mono / Mode 1 encoded successfully. The MFT/CLI package job also passed in coordinated run [53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104); artifact 18394968284. Frame-count parity for every Vorbis.acm self-decode cell is not claimed. |
| DirectShow | Decode all six tags through graph/parser/filter path; AVI/WAVE source integration and seeking behavior | Use Vorbis.acm-authored canonical files; compare graph output PCM to Vorbis.acm decode over the common prefix; test each tag, PLUS padding, stream boundaries, graph stop/run, seeking/reposition and EOS | [Run 53121623520](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623520) passed Windows build, package creation, and all 58 graph tests; artifact `vorbis-directshow-x64` is 18393549847. The eight prior Mode 2/3 seek/A/V-sync failures were due to duplicate in-band setup pages being counted in the AVI VBR byte clock. A private test copy now moves those pages to unindexed JUNK and recalculates the byte clock; committed fixture binaries and product implementation are unchanged. Segment-stop under-run is 18–41 ms, within test tolerance. The separate Mode 3 experiment path also passed 49/49 graph tests plus 12/12 A/V-sync tests in [run 53121623522](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623522). The coordinated DirectShow package job passed in [run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104); artifact 18396036323. |
| FFmpeg 9.1 | Encode/decode all six tags and mux/demux WAVE, Wave64, AVI, pipes | Vorbis.acm fixture decode through FFmpeg; compare selected profile identity and WAVEFORMATEX fields; verify FFmpeg-created output is accepted by Vorbis.acm; verify WAVE/Wave64/AVI mux/demux preserve the legacy profile selector | Linux runtime [run 53136338301](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53136338301) passed. Windows [run 53136338346](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53136338346) built FFmpeg, decoded all six legacy WAVE fixtures, and passed immutable Vorbis.acm acceptance for all six FFmpeg-produced tags (0x674f: 527,936 frames; other five: 529,200 each; common-prefix PCM passed). The overall job failed later because the Windows fixture tests incorrectly treated the deliberately unplayable 0x674f AVI as playable in two duplicated test loops. Fixes are committed in 7bccdee and 41a6802; Windows retry [53307497834](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53307497834) and Linux retry [53307497990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53307497990) are running. Metadata gap: WAVE checks the allowed profile-rate table, but AVI only checks positivity and Wave64 has no dedicated selector check; explicit stream-copy selector preservation remains unproven. |
| Repair + Mode Converter | Mode 1 WAVE/classic AVI → Mode 2 WAVE; Mode 3/3+ WAVE → Mode 2 WAVE; Mode Converter's six directed WAVE transformations | Validate each output with the exact immutable Vorbis.acm decoder; compare PCM over the common decoded prefix and report frame deltas; confirm source immutability and output metadata | Standalone Repair matrix passed in [run 53117665561](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53117665561). All five Repair outputs and all six Mode Converter directions passed immutable Vorbis.acm decode and common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). For Mode Converter, Mode 2 → Mode 1 and Mode 3 → Mode 1 returned 526,912/529,200 frames (−2,288); the other four directions returned 529,200 frames. The combined package passed in [run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104), artifact 18394399780. This is one 44.1-kHz stereo / profile-32 qualification set, not exhaustive all-profile coverage. |

## Coordinated four-product package result — 2027-01-01

[Run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104) completed successfully on source commit `ccf66c65d03047ae63cc963539ce121283947dbb`. All four package jobs passed: MFT/CLI, DirectShow, FFmpeg 9.1, and the combined Repair + Mode Converter package. The release-assembly job downloaded all four artifacts, verified their SHA-256 digests, and passed `.github/scripts/verify_release_packages.py` for all four packages. It confirmed matching source commit/version metadata, required contents, package identities, architecture, and legal bundle content; exact inventory checks reject unlisted payloads. Artifacts: MFT/CLI `18394968284`, DirectShow `18396036323`, FFmpeg `18395668156`, Repair + Mode Converter `18394399780`.

This is successful development package assembly, not release publication or complete adapter-level compatibility acceptance. Repair's five supported output paths and Mode Converter's six directed conversions passed immutable Vorbis.acm decode validation in run 53128841340. Remaining adapter-level oracle work: FFmpeg-produced output acceptance through Vorbis.acm across the six supported tags. The MFT/CLI 528-cell oracle and the DirectShow graph suite are recorded separately above. No release was published; `master`, tags, and the immutable binary remain untouched.

## Repair behavioral assessment

### Mode 1 Repair

Implementation path:
- Parse RIFF/WAVE, require one 26-byte Mode 1 `fmt ` chunk, supported tag/rate/channel/16-bit format, `block_align=1`, and the legacy 8-byte version prefix.
- Concatenate top-level `data` chunks, validate Ogg CRC/page sequencing/serial/EOS and the three Vorbis headers, then split header pages from following pages.
- Construct Mode 2/2+ WAVE by embedding the exact header-page bundle in WAVEFORMATEX extra data and preserving compressed post-header pages.
- Mode 1+ treats the historical `fact` value as advisory and normalizes the output fact count to the primary audio EOS granule. Auxiliary padding pages are preserved in data and must not be decoded as audio.
- The filesystem path rejects overwrite/same-path destinations, writes a temporary sibling, reopens and validates it, then publishes without clobbering.

Classic AVI input path uses a single `hdrl`, one `movi`, and classic `idx1` layout with supported offset conventions. OpenDML indexes and multiple `movi` segments are rejected. This is not general AVI repair.

### Mode 3 Repair

Implementation path:
- Parse Mode 3/3+ WAVEFORMATEX, the legacy version prefix, and the Ogg data pages.
- If in-band headers are present, preserve and use that exact three-header bundle; otherwise enumerate candidate profile bundles from the selected table providers.
- Candidate assessment decodes audio and compares decoded frame count with terminal Ogg granule. This proves structural consistency, not exact profile identity.
- Ambiguous candidates are rejected rather than silently guessed. A single exact-rate ACM/V1 table candidate is a conservative table prior, not cryptographic/profile identity proof.
- Optional Mode 2 output embeds the selected profile bundle and sets `nAvgBytesPerSec` from the selected candidate, so a legacy Mode 2 decoder can reconstruct the same setup if the candidate is indeed the original one.
- The five supported Repair output paths passed actual immutable ACM decode and common-prefix PCM checks in run 53128841340 for the representative 44.1-kHz stereo/profile-32 corpus. This does not prove exact original profile identity for every ambiguous Mode 3 input or all table entries.

Mode 3 does not carry a separate profile identifier in its WAVE extension. The ordinary `nAvgBytesPerSec` field is the legacy profile selector. Repair must recover the profile through validated decode/granule assessment or explicit profile evidence; it must not infer exact identity from nearest-rate matching alone.

### Mode Converter

Mode Converter performs only packet-preserving container/header transformations among Mode 1, 2 and 3 WAVE forms. It does not decode/re-encode as an implicit fallback. All six directed paths have CLI and CTest coverage; representative upstream decoder qualification is not a substitute for ACM acceptance. Mode 3 input identity is recovered from in-band headers or the legacy nAvgBytesPerSec selector when unique; an input sidecar is an optional exact-header override. Mode 3 output requires the explicit output-profile directory to export the selected header bundle. Neither path changes the legacy profile-selector rule.

## Required test-data provenance

- `test-data/wav/input.wav` is deterministic PCM source material.
- Canonical compressed `test-data/wav/ovcm-<tag>.wav` files must be encoded by the exact immutable `legacy/vorbis.acm` through an isolated process-local ACM probe.
- Canonical `test-data/avi/ovcm-<tag>.avi` files must contain those exact compressed audio bytes via stream-copy muxing; do not re-encode audio during AVI assembly.
- Record source binary Git blob SHA, PCM input SHA-256, tag, ACM format index/profile, WAVE `nAvgBytesPerSec`, extra bytes, Ogg page inventory, terminal granule, fact count, output SHA-256, and probe/tool versions in the manifest.
- A fixture generated by modern FFmpeg/MFT is a modern-product test vector, not the legacy oracle corpus. Store it separately and label its provenance.
- Never overwrite the legacy oracle corpus with unverified generated files.

## Cross-product acceptance gates

A compatibility claim requires:
1. The fixture provenance is known and immutable.
2. The old ACM selection rule and selected profile are known.
3. Each product's output/input path is tested against the same oracle fixture.
4. Record decoded sample counts against the Ogg terminal granule and expected PCM frame count; report legacy decoder EOF differences explicitly rather than assuming exact frame-count parity.
5. PCM comparison uses documented tolerances and separately reports exact byte equality where expected.
6. Buffer fragmentation/EOS and malformed/truncated boundaries are covered for streaming products.
7. Container mux/demux tests verify the legacy profile selector is preserved rather than replaced by a duration-derived value.
8. Unsupported paths (for example OpenDML AVI) are explicitly rejected and documented.
9. CI evidence, commit SHA, fixture SHA, and issue state are linked in PROJECT-STATUS and the owning issue.

## Latest oracle and CI observations — 2027-01-02

- **Repair / Mode Converter:** all five Repair outputs and all six Converter directions passed actual immutable Vorbis.acm acceptance/common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340), representative 44.1-kHz stereo/profile-32. Repair CI [53299920075](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53299920075) and product/package validation [53299920062](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53299920062) passed after the Mode 3 → Mode 1 fact-chunk restoration. Issues #75 and #76 are closed.
- **FFmpeg output oracle:** [run 53136338346](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53136338346) passed actual immutable ACM acceptance for all six FFmpeg-produced tags. The job's later package test failed because canonical 0x674f AVI is intentionally unplayable without its unindexed BOS/header pages; the Windows test duplicated that negative fixture as a positive decode in two steps. Commits 7bccdee and 41a6802 correct both loops. Linux runtime retry [53307497990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53307497990) passed. Windows run 53308652499 exposed the same pre-initialization seek mismatch in Wave64 and 22.05-kHz mono paths for 0x674f/0x676f. Commit 4c3e7e7 aligns those cases with Linux output-side trimming; the corrected Windows retry is [53309564184](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53309564184).
- **FFmpeg profile metadata:** current explicit WAVE checks validate the legacy selector table. AVI only checks that the average byte rate is positive, and Wave64 has no dedicated profile-selector checker or stream-copy equality assertion. This remains an acceptance gap; do not claim WAVE/Wave64/AVI selector preservation complete yet.
- **CodeQL:** [run 53306462697](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53306462697) completed with zero SARIF results in C/C++, Python and Actions; obsolete findings #78–#80 are closed.
- **Packaging:** four-product assembly [run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104) passed. The release validator enforces exact MFT, DirectShow and Repair inventories plus exact FFmpeg root and constrained nested inventories; unlisted immutable ACM/probe executables are rejected.
- **Known limits remain normative:** Repair accepts only the documented classic AVI structure, not OpenDML/multiple movi; Mode 3 profile recovery rejects ambiguity and does not claim exact identity from rate/granule alone; arbitrary-time seek and broad real-file coverage are not established.
## Historical oracle and CI observations — 2027-01-01

### Immutable decoder versus source-built EOF-drain variant

The Windows run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) performed 528 encodes using the immutable binary, but its 1,056 exact-frame decode checks used a separately source-built opt-in OVCM_ACM_EOF_DRAIN variant. Those exact-frame decode results must not be attributed to the immutable binary.

Actual immutable-binary observations:
- Run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990): for the 12-second, 44.1-kHz stereo corpus, non-PLUS decode returned 526,912/529,200 frames; PLUS decode returned 529,200/529,200.
- Run [53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110): profile index 10 (48-kHz stereo, Q=1.0), Mode 1 (0x674f), one-second input. Old ACM emitted valid PCM but returned 45,632/48,000 frames (−2,368). The MFT/CLI decoder returned 48,000 frames. The CI failed because it incorrectly required the old ACM output to equal the Ogg granule; it did not fail because the old decoder rejected the stream.
- The observations show that old ACM EOF output depends on at least the tested tag/profile/duration and conversion call sequence. They do not establish one universal truncation rule. Every oracle report must record profile, tag, input frames, Ogg EOS granule, source/destination buffer sizes, decoded frames and common-prefix PCM metrics separately.
- The source-built EOF-drain variant is an experiment. It is not the immutable compatibility oracle and must not be used to claim the old binary fully drains every stream.

### Latest product gates

- MFT/CLI: [53089972480](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972480) passed its Windows build, tests, six-tag CLI matrix, COM smoke test and package step. This does not close the immutable-ACM decode-output difference above.
- DirectShow: [53089972462](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972462) compiled successfully; graph registration/integration was still running at last poll.
- FFmpeg: [53089972503](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972503) stopped at fixture validation because the existing ovcm-676f.wav has a noncanonical fact count. No FFmpeg runtime matrix ran.
- Repair: [53089972525](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972525) passed all four normal Windows/Ubuntu build+CTest configurations. The immutable-ACM Repair-output job subsequently passed in [run 53093388381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53093388381), validating five Repair paths as listed above.

### Corpus status

The committed test-data/manifest.json is schema 3 and records immutable Vorbis.acm provenance, profile/tag metadata, Ogg page inventory, granules and fixture hashes. The canonical compressed WAVE corpus is authored by the exact immutable binary through isolated process-local probes; AVI audio is stream-copy muxed from those WAVE fixtures. The legacy WAVE wrapper convention is tag-dependent: non-PLUS `fact=529200`; PLUS `fact=9792` (not the true 12-second frame count). The Ogg EOS granule/source PCM are the duration authorities.

## Live work tracking

- Umbrella compatibility qualification: [Issue #77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77)
- Repair/package scope: [Issue #75](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75)
- Mode Converter scope: [Issue #76](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76)

Do not close #77 until all four product columns have evidence or explicit accepted limitations. Do not infer Repair compatibility from its package build or a third-party decoder's success.

### Distribution boundary

The immutable `legacy/vorbis.acm` is an oracle for CI tests only, not a runtime component or redistributable product dependency. The isolated probe executables are also test-only. Product packaging must exclude the binary and probes. The coordinated package verifier in run 53122123104 downloaded all four ZIPs, checked their SHA-256 digests, and validated exact package inventories and required contents. Unlisted files such as `vorbis.acm`, `acm_encoder_probe.exe`, and `acm_manager_probe.exe` are excluded by the package inventory rules across all four archives.
