# Development hand-off

Updated: 2027-01-01  
Active branch: `development`  
Snapshot checked against code head `ccf66c65d03047ae63cc963539ce121283947dbb` before this hand-off update; documentation-only updates followed. Re-check the live branch HEAD before resuming.  
`master` remains unchanged. No PR merge, tag, or GitHub Release is authorized.

## Normative objective

The immutable `legacy/vorbis.acm` binary and preserved `src/vorbisacm/` source behavior are the compatibility oracle. Modern implementations must be judged against relevant legacy behavior, not their own round trips or assumptions. Never modify, rebuild, patch, install, register, or package the historical ACM. The immutable binary Git blob SHA-1 is `b3cbe91134df92b67f1201000778f98724c098a9`.

The normative contract and acceptance matrix are [LEGACY-ACM-COMPATIBILITY-MATRIX.md](LEGACY-ACM-COMPATIBILITY-MATRIX.md). The matrix owns detailed per-product evidence; this hand-off owns the immediate next actions.

## Four product deliverables

1. **MFT/CLI** — `mf-transform/`
2. **DirectShow** — `directshow/`
3. **FFmpeg 9.1** — `ffmpeg/`
4. **OVCM Repair package** — one `ovcm-repair-x64.zip` containing distinct `ovcm-repair.exe` and `mode-converter.exe`. Repair and Converter have independent acceptance scopes.

`experiments/` is the historical behavior/oracle track, not a product. `upstream/` is the successor codec migration track, not a fifth product.

## Confirmed profile and format rules

- 88 historical profiles. `oggFormatToIndex()` filters sample rate, channels and bits per sample, then selects the smallest absolute difference from nominal `nAvgBytesPerSec`; exact match stops; equal-distance ties keep the first table entry.
- The selected table quality is passed to `vorbis_encode_init_vbr()`. Nominal `nAvgBytesPerSec` is a profile selector, not an ABR target or measured payload byte clock.
- Preserve the selected profile rate in legacy-compatible WAVE metadata. The canonical corpus wrapper uses `fact=529200` for non-PLUS and the legacy `fact=9792` for PLUS (not the actual 12-second count); Ogg EOS granules/source PCM are the duration authorities.
- Normal PCM-to-ACM encoding emits in-band BOS and all three Vorbis headers for all six tags. Mode 2/2+ additionally duplicates two header pages in WAVEFORMATEX extra data.
- Mode 2/2+ decode initializes from WAVEFORMATEX extra data. Mode 3/3+ rebuilds Mode 2/2+ setup from ordinary WAVEFORMATEX fields and the selected legacy profile; old ACM does not read OVM3.
- PLUS is pseudo-CBR padding in a separate logical stream, not audio.

## Immutable decoder observation: do not conflate binaries

- Actual immutable-binary run [53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110): profile 10 (48-kHz stereo, Q=1.0), Mode 1, one-second input had Ogg EOS granule 48,000; the old ACM returned 45,632 PCM frames (−2,368), while MFT/CLI returned 48,000. The run failed because the test incorrectly required the old ACM output to equal the Ogg granule; the decoder did return PCM.
- Actual immutable-binary run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990): in the 12-second 44.1-kHz stereo corpus, non-PLUS old-ACM decode returned 526,912/529,200 frames; PLUS returned 529,200/529,200.
- Run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) used the immutable binary for 528 encodes, but the 1,056 exact-frame decodes used a separately source-built `OVCM_ACM_EOF_DRAIN` variant. Do not cite those decode results as immutable-binary behavior.
- The cause and duration/tag/buffer dependence of the immutable decoder's EOF output remain open. Oracle tests now compare common decoded prefixes and report frame deltas separately; do not silently normalize away the difference.

## Latest product/CI snapshot — 2027-01-01

- **MFT/CLI and Vorbis.acm cross-compatibility:** [oracle run 53120005637](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120005637) passed all 528 Vorbis.acm encode → MFT/CLI decode cases, 528 Vorbis.acm self-decode attempts, and 528 MFT/CLI encode → Vorbis.acm decode attempts. The Vorbis.acm self-decode returned zero PCM in 10 cells; Vorbis.acm returned zero for 8 MFT/CLI outputs, and every one of those 8 cells was also a zero-output self-decode cell. The workflow now enforces this per-profile/per-tag baseline and fails if the product is worse. Profile 11 / 48-kHz mono / Mode 1 (`0x674f`) encoded successfully; the earlier access violation did not reproduce.
- **DirectShow:** [run 53121623520](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623520) passed Windows build, package creation, and all 58 graph tests; artifact `vorbis-directshow-x64` is 18393549847. The eight prior seek/A/V-sync failures were fixed by normalizing a private AVI test copy: duplicate Mode 2/3 in-band setup pages are made unindexed JUNK and excluded from the AVI VBR byte clock. The committed test-data binaries and product implementation are unchanged. Segment-stop under-run is now 18–41 ms, within the test tolerance.
- **Mode 3 experiment CI — resolved:** [run 53120761906](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120761906) passed both the isolated MFT/codec job and the separate DirectShow graph job. Its DirectShow suite passed 49/49 graph tests plus 12/12 A/V-sync tests after the experiment CMake was updated to use the same private AVI normalization. The Mode 2+/3+ fixture extension also passed in [run 53121623522](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623522) (49/49 graph tests plus 12/12 A/V-sync tests). Experiment release packaging [run 53120761874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120761874) also passed and uploaded `experiments-vorbis-directshow-x64`.
- **Repair / Mode Converter package:** [run 53119699171](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53119699171) passed the combined Repair package job. The standalone Repair matrix [run 53117665561](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53117665561) also passed.
- **FFmpeg 9.1:** Linux runtime integration [run 53120761907](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120761907) passed. Windows FATE and FFmpeg package jobs in coordinated release run 53119699171 also passed.
- **Coordinated package validation:** [run 53119699171](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53119699171) passed MFT/CLI, Repair, FFmpeg FATE and FFmpeg package jobs, but DirectShow used the pre-fix setup and failed. In [run 53119718982](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53119718982), all 59 DirectShow CTest cases passed; the job then failed in the extra Mode 3 OVM3 probe because the workflow hard-coded the Visual Studio `build-dshow/Release/` path while the Ninja executable was at `build-dshow/`. The path resolver was fixed in `ccf66c65d03047ae63cc963539ce121283947dbb`. Full matrix [run 53121623536](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623536) is running with all product jobs selected but has the pre-fix workflow: MFT/CLI, Repair and FATE passed, DirectShow passed all 59 CTest cases but failed in the subsequent hard-coded path lookup, and the FFmpeg package build remains in progress. [Run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104) is queued with the path fix and full package selection.
- Vorbis.acm decoder frame-count differences remain observations; non-empty output is compared over the common PCM prefix. Do not claim exact frame-count parity for every profile.
- No release was published; `master`, tags, and `legacy/vorbis.acm` remain untouched.

## Repair behavioral assessment

- Mode 1 WAVE -> Mode 2 preserves in-band header pages and compressed audio pages, adding the exact header bundle to WAVEFORMATEX extra data. Mode 1+ carries auxiliary padding; fact normalization uses the primary audio EOS granule.
- Classic AVI input is deliberately bounded to one `hdrl`, one `movi`, and classic `idx1` with supported offset conventions. OpenDML and multiple `movi` segments are rejected.
- Mode 3/3+ -> Mode 2 uses exact in-band headers when present; otherwise candidate-table recovery is structural evidence only. A successful decode and matching granule do not prove exact original profile identity. The output's ordinary WAVEFORMATEX `nAvgBytesPerSec` must identify the legacy profile.
- The old-ACM Repair interop workflow passed five output paths in run 53093388381. It generates temporary ACM-authored inputs on the CI runner; the product does not bundle or depend on the ACM. Mode Converter old-ACM output acceptance remains open.
- Mode Converter's six directed WAVE transformations have CLI/CTest and representative upstream-decoder coverage. That does not prove immutable old-ACM acceptance.

## Immediate work — execute in this order

1. Poll [Mode 3 experiment run 53120761906](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120761906) and confirm the DirectShow graph job completes after the experiment CMake fixture-normalization fix.
2. Poll [full matrix run 53121623536](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623536). Confirm MFT/CLI, DirectShow, FFmpeg 9.1/FATE, and combined Repair + Mode Converter package jobs complete in the same run.
3. Inspect each resulting product ZIP and verify it excludes `vorbis.acm`, `acm_encoder_probe.exe`, and `acm_manager_probe.exe`. The ACM binary and probes are CI-only and must never be shipped.
4. If a package or test fails, fix the failing component and rerun the relevant gate; do not stop at reporting the failure.
5. Update [PROJECT-STATUS.md](../project/PROJECT-STATUS.md), [CHMEMO.md](CHMEMO.md), the compatibility matrix, [CI-OPERATIONS.md](../project/CI-OPERATIONS.md), and Issues [#75](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75), [#76](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76), [#77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77) with actual run IDs, commit hashes and verified outcomes.
6. Keep unverified items pending. Do not release, merge, tag, modify `master`, or alter the immutable `legacy/vorbis.acm`.

## Tracking and references

- [Four-product compatibility matrix](LEGACY-ACM-COMPATIBILITY-MATRIX.md)
- [Issue #77 — legacy ACM oracle and four-product qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77)
- [Issue #75 — Repair package integration](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75)
- [Issue #76 — Mode Converter qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76)
- [Legacy ACM codec/WAVE behavior](LEGACY-ACM-CODEC-FORMAT.md)
- [OVCM codec design](OVCM-CODEC-DESIGN.md)
- [OVCM user-facing codec reference](../OVCM-CODEC-REFERENCE.md)
- [Japanese codec reference](../OVCM-CODEC-REFERENCE.ja.md)
- [OVCM Repair overview](../../OVCM-repair/README.md)
- [Mode 1 Repair](../../OVCM-repair/mode1-repair/README.md)
- [Mode 3 Repair](../../OVCM-repair/mode3-repair/README.md)
- [Mode Converter](../../OVCM-repair/mode-converter/README.md)
- [Local test commands](../project/LOCAL-TEST-COMMANDS.md)

### Product packaging boundary — legacy ACM

`legacy/vorbis.acm` is **not a product dependency and must never be distributed in any of the four product packages**. The only permitted use in product qualification is as a CI-only immutable oracle on an ephemeral Windows runner. `repair-ci.yml` uses isolated process-local probes to generate test inputs and validate Repair output; those probes and the ACM binary are not copied into product staging. The Repair package workflow now inspects `ovcm-repair-x64.zip` and fails if it contains `vorbis.acm`, `acm_encoder_probe.exe`, or `acm_manager_probe.exe`. Keep this exclusion invariant in every packaging workflow and verify each product archive independently.
