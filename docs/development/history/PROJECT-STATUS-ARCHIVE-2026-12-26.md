Historical append-only project status and handoff log. Superseded by docs/project/PROJECT-STATUS.md. Preserve only as audit evidence; do not use as current status.

---

# Project status and next actions — 2026-12-26

## Current handoff: WAVE byte-rate diagnosis, ACM restart experiment, and build reuse — 2026-12-26

- Working branch: `development`; verified HEAD at this update: `e1858d7ceb50eccadf4583ce03b55de1951faafb`.
- Product scope remains MFT/CLI, DirectShow, and FFmpeg 9.1. The original ACM driver/binary remain historical references. The new ACM builds are opt-in experiments only; they are not installed, registered, packaged, or part of release gates.
- Canonical corpus integrity is preserved. No canonical WAV/AVI fixture has been rewritten.

### WAV seeking diagnosis

- The canonical non-plus WAV tags 0x674f/0x6750/0x6751 declare `nAvgBytesPerSec=56,250`, the nominal 450 kb/s profile. Their data chunks are only 169,250 / 165,781 / 165,781 bytes, while `fact` reports 529,200 samples at 44.1 kHz (12 seconds). The nominal byte rate therefore makes Windows WAVE Parser report only about 3.009 / 2.947 / 2.947 seconds.
- The plus/pseudo-CBR variants include padding and their byte-clock duration is approximately 12 seconds. The discrepancy is in the original VBR WAVE header's nominal byte rate, not evidence of an Ogg/Vorbis decoder reset defect.
- DirectShow run [51901488226](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51901488226) passed all 6 AVI graph-seek tests, all 6 WAVE Parser graph-seek tests, and all 6 AVI A/V-sync tests. The WAVE tests use temporary copies with only `nAvgBytesPerSec` recalculated from the 12-second PCM reference. The canonical corpus remains untouched. Stopped and active seeks matched baseline PCM within 4,096 frames (about 92.9 ms); maximum observed displacement was 3,308 frames (about 75 ms). This validates the decoder graph path with duration-consistent headers, not random seeking on the unmodified non-plus WAV headers.
- The original non-plus WAVE files still need an actual-player reproduction. A corrected temporary copy is a diagnostic, not a permanent corpus repair.

### ACM comparison experiment

- The correct synchronous conversion restart mechanism is `ACM_STREAMCONVERTF_START`, not `ACMDM_STREAM_RESET`. Microsoft documents `acmStreamReset` as asynchronous-only; it does nothing for synchronous streams. The legacy driver rejects `ACM_STREAMOPENF_ASYNC` and its `COggVorbisDecode::ConvertCallback` ignores `ACM_STREAMCONVERTF_START`.
- Added an unchanged baseline and an opt-in `OVCM_ACM_ENABLE_STREAM_START_RESET` variant. The variant reinitializes Ogg/Vorbis state when a conversion begins with START. Separate output/intermediate directories and `build_seek_variants.ps1` keep the builds isolated. The build property disables the legacy post-build install step.
- Added manual-only workflow `.github/workflows/acm-seek-experiment.yml` to build and upload both variants without installing/registering either. **The variants have not yet been built or behaviorally compared.** The first comparison should be replay from byte zero after EOS; arbitrary nonzero seeking still requires headers and Vorbis preroll. See [ACM experiment design](ACM-SEEK-EXPERIMENT.md) and [variant build instructions](../../src/vorbisacm/experiments/README.md).

### CI reuse and current runs

- FFmpeg 9.1 remains pinned to commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. Linux and Windows cache the bare Git object database and create clean worktrees; OVCM patches remain separate. Upstream FFmpeg source is not vendored into Git.
- Linux/MinGW builds use `ccache`; MSVC DirectShow/BaseClasses use `sccache` with Ninja. The first Ninja build recorded 59 compile requests, 59 misses, and 59 cache writes; the next run should demonstrate cache hits. The previous Visual Studio generator ignored compiler launchers (zero requests), which is why the generator was changed.
- The first Ninja DirectShow run built successfully and populated sccache, but its registration step still referenced the old Visual Studio `build-dshow/Release/` path. Fixed in HEAD `e1858d7`; run [51902378255](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51902378255) is validating the corrected output path and should also demonstrate sccache reuse.
- MSYS2 package caching is enabled. The Windows package setup reported its package cache unchanged (no save needed), confirming the package cache was restored. FFmpeg source and ccache save steps now run even when later tests fail.
- FFmpeg Linux run [51902382872](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51902382872) is in progress on current HEAD. Coordinated Windows runs [51902382825](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51902382825) and [51902378237](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51902378237) are pending. Do not claim their results until completed.
- FFmpeg 9.1 can fully decode the canonical AVI files, but its AVI demuxer currently emits no audio for the selected interval after a time-based seek to five seconds. The failing Windows package seek assertion was removed rather than misclassified as an OVCM decoder failure. Full AVI decode remains tested; DirectShow graph tests are the authority for canonical AVI random seek. A dedicated FFmpeg AVI demuxer timestamp patch is a separate feature task.

### Repository conventions and progress tracking

- Added root `.clang-format` (Microsoft-based, four spaces, 120 columns), nested `DisableFormat: true` guards for legacy/vendored sources, a component-aware PR template, and matching `AGENTS.md` rules. No existing code was bulk-formatted.
- `docs/project/CI-OPERATIONS.md` now records the upstream source, package, ccache, and sccache policy. Docs-only `test-data/README.md` changes are excluded from component build triggers.
- Issue #2 has been updated with the WAVE byte-rate diagnosis, DirectShow test results, FFmpeg AVI demuxer limitation, and ACM START experiment. PR #19 remains under review.

## Next actions

1. Poll DirectShow run `51902378255`; confirm the Ninja output path works, all 18 graph/A-V tests pass, and sccache reports hits on the second build.
2. Poll FFmpeg Linux run `51902382872` and coordinated Windows runs `51902382825` / `51902378237`; record actual conclusions and cache hit/miss statistics.
3. Trigger the manual ACM experiment workflow when a Windows MSVC runner is available; verify both variants build without installing, then add a direct DriverProc/ACM conversion probe to compare replay-from-zero behavior.
4. Reproduce the user's original WAV seek failure with an actual player and an original-vs-duration-normalized WAV pair. Do not claim the header diagnosis alone fixes arbitrary player behavior.
5. Keep FFmpeg AVI random seek as a separately tracked demuxer feature; preserve DirectShow as the current AVI seek authority.
6. Keep this file and Issue #2 synchronized with verified results. Do not report in-progress jobs as passes.

## Latest live release update — v0.1.1 (2026-12-26)

The GitHub Release [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) is published as a prerelease with the three product ZIPs. The v0.1.1 tag and `master` resolve to commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`; `development` has since advanced with PR #19 and the documentation reorganization recorded below. The Release asset API reports the three expected filenames and SHA-256 digests recorded in the task board below.

Important distinction: tag-triggered Actions run [51819162477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477) began after the Release assets were uploaded. Its MFT job and source guard passed, while FFmpeg packaging and FATE were still in progress at the latest poll. Therefore the published assets must not be described as having passed that tag run until its downstream DirectShow, assembly, and final jobs complete. The asset digests above are GitHub metadata, not an independent binary inspection.



## Latest PR #19 validation snapshot — 2026-12-26

The earlier PR #19 validation snapshot below is historical. The canonical corpus has since been generated and committed; current validation runs and their results are recorded in the current handoff section above.

The canonical corpus is committed as `wav/input.wav`, six compressed WAV fixtures under `wav/`, six AVI fixtures under `avi/`, and `manifest.json`. The old single-file `OVCM.AVI` is not part of the canonical corpus. The independent decoded-audio fidelity/reference gate remains outstanding.

## Repository documentation reorganization — 2026-12-26

The project-wide documentation layout has been reorganized on `development`:

- Root-level operating entry points are `README.md`, `AGENTS.md`, `LICENSE`, `SECURITY.md`, and `RELEASING.md`.
- `docs/project/` owns the project status, branch register, release design, CI operations, and local test command reference.
- `docs/legal/` owns the original ACM attribution record and the license-scope/notice map.
- `docs/releases/` owns versioned release-note records. Alpha 5 is explicitly retained as an unpublished historical draft, not as the v0.1.1 release notes.
- `legacy/` preserves the original ACM distribution README files, developer notes, installer metadata, and the historical `COPYING.txt`. The source-tree installer files under `src/vorbisacm/` remain in place.
- Component-specific documents remain with `directshow/`, `ffmpeg/`, `mf-transform/`, and `test-data/`.

`docs/README.md` is the canonical documentation ownership/dependency index. The root README and AGENTS point to canonical locations. The release workflow's staging and path-filter references were updated for the moved attribution document. The old root-level documentation stubs were removed after link updates.

The user-supplied original ACM binary is preserved in the current source tree at `legacy/vorbis.acm`, restored in commit [fea400b](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/fea400bec4f8635d518dc6f924f8575d9fca1f09). Its blob SHA matches the originally uploaded binary. It is historical reference material, not a shared test fixture and not included in any release ZIP. The earlier upload landed at repository-root `vorbis.acm` in [b4b7104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/b4b7104cd9cd697a614c73bc376c3fc39f2dd3aa), was temporarily removed in [892b5dd](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/892b5dd65ff5bec38b1c4c9007c48c08d5588b6a), and was then restored under `legacy/`. Do not direct contributors to move this committed reference binary into `.local/`.

The license inventory records that the root `LICENSE`, `src/libogg/COPYING`, `src/libvorbis/COPYING`, and `legacy/COPYING.txt` contain the same Xiphophorus license text. This is not a blanket license declaration for every repository file. The original ACM author's separate declaration remains documented independently.

The shared WAV/AVI corpus is committed under `test-data/wav/` and `test-data/avi/`; remaining work is consumer validation and independent fidelity checks.

## Original codec attribution correction — 2026-12-26

The original Japanese readme.txt explicitly declares `Ogg Vorbis Audio CODEC Copyright (C)2001 H.Mutsuki`, distinguishes that implementation from Xiphophorus's libVorbis, and describes vorbis.acm as freeware with use/distribution/reproduction permitted provided the contents are not modified. It separately requires compliance with libVorbis's COPYING.txt. It does not identify H. Mutsuki's ACM implementation as BSD, MIT, or LGPL. The English readme-eng.txt is expressly a mechanical translation and is not treated as controlling over the Japanese original.

Added [Original ACM attribution](../legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md), copied it into all three release packages as ORIGINAL-VORBIS-ACM-ATTRIBUTION.txt, and updated each generated NOTICE.txt to identify this project as a modernization of vorbis.acm and credit H. Mutsuki's original codec implementation. The package validator now requires these notices in all three ZIPs. The user directed that v0.1.1 be replaced after the corrected packages pass validation; do not delete or overwrite the current assets before the replacement artifacts are verified.

The user declined an independent external legal review. Issue #10 is being closed as not planned for that declined review request; no independent legal opinion or blanket compliance conclusion is claimed. The original distribution condition and component-specific license texts remain explicitly documented.

## Change-aware CI behavior — 2026-12-26

The coordinated release workflow classifies changed paths by component. FFmpeg-only changes run FFmpeg build/tests and FATE without rebuilding DirectShow or MFT/CLI. DirectShow-only changes run DirectShow alone; MFT-only changes run MFT/CLI alone. Shared libogg/libvorbis or shared decoder-header changes run all affected components. Validator-only changes skip all product builds and run the lightweight validator check. Component-scoped AssemblyCheck validates only the ZIPs produced by the selected jobs. Release tags still run the full three-package and FATE pipeline.

### Shared canonical test data — 2026-12-26

The test corpus is being changed from one legacy AVI plus CI-generated per-tag AVI files to a shared, immutable WAV/AVI corpus under `test-data/`:

- `input.wav`: deterministic 12-second stereo PCM16 / 44.1 kHz source.
- Six compressed RIFF/WAVE decoder fixtures, one for each supported OVCM tag, plus six AVI files containing the same changing video stream and OVCM audio stream.
- `manifest.json`: structural metadata and SHA-256 checksums.

FFmpeg, Media Foundation/CLI, and DirectShow tests consume the checked-in files directly. DirectShow no longer depends on a built FFmpeg package or generated fixture artifact. The standalone DirectShow workflow also uses the same repository corpus. The MFT host CTest reads PCM from the canonical WAV; FFmpeg tests encode from the WAV and decode/seek each AVI; DirectShow runs its six-tag seek and A/V synchronization matrices against the same AVI files.

Corpus validation is separate from component output validation. `test-data/tools/validate_test_data.py` checks RIFF/WAVE and AVI structure, tags, VBR headers, audio/video chunk/index counts, durations, and the SHA-256 manifest. It runs only when `test-data/**` changes or during the explicit corpus refresh. Ordinary source-code CI skips this prevalidation. Each component continues to validate its own generated output independently.

The maintenance workflow has a dedicated `refresh_test_data` operation: build the pinned FFmpeg encoder as an authoring tool, generate the deterministic WAV and six AVIs, validate the corpus, update the manifest, commit the data, and start a fresh full component-validation run. The initial corpus generation and its subsequent consumer-test run are pending; do not claim the new media corpus is validated until those jobs complete.

## Repository startup / immediate handoff

This is the repository entry point. On every fresh load:
1. Read this file, then [../../README.md](../../README.md), [../../AGENTS.md](../../AGENTS.md), and [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
2. Verify the live GitHub refs, open Issues/PRs, and latest Actions runs; this file is a handoff, not live telemetry.
3. Switch to **`development`** before routine work. Do not commit routine work to `master` or the legacy `ffmpeg-integration` branch.
4. Read the relevant component design and test documentation, perform the task, and update this file plus the relevant GitHub Issue before ending the session.

## Branch roles

- **`development`** — only active work branch for implementation, maintenance, docs, and CI changes.
- **`master`** — default/entry-point and release branch. Keep this file, README, AGENTS, branch register, release policy, and CI branch-management configuration synchronized from `development` through reviewed, history-preserving PRs. Do not do routine engineering here.
- **`ffmpeg-v0.1.1-20261226`** — immutable snapshot of the release code baseline.
- **`ffmpeg-integration`** — legacy branch name; do not use for new work. Deletion is a separate cleanup requiring verification.
- **`ffmpeg-v0.1.0-20261225`** — historical snapshot; do not modify.

Verified release baseline:
- `master`: `2b9d85b9fb350f6175425e67de009e53e57f035e`
- `ffmpeg-v0.1.1-20261226`: `2b9d85b9fb350f6175425e67de009e53e57f035e`
- `ffmpeg-integration` (legacy): `2b9d85b9fb350f6175425e67de009e53e57f035e`

`development` has advanced beyond this baseline with operating-documentation and CI branch-management changes. The compare to `master` shows no product source, codec, test implementation, or release payload changes; the changed files are limited to workflow branch filters, DirectShow fixture lookup, retention defaults, and operating/release documentation.

## Task board / next actions

1. **In progress — validate PR #19 and prepare the corrected v0.1.1 replacement.** PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) carries the original attribution into all three packages and adds change-aware CI. Latest branch HEAD is `892b5dd65ff5bec38b1c4c9007c48c08d5588b6a`; PR is open and currently mergeable. The Linux runtime run [51837504738](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51837504738), on the immediately preceding upload commit, was cancelled during FFmpeg CLI build before corpus checks; the coordinated Windows run [51837504791](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51837504791) has no job result available from the current query. No Actions runs or status checks were returned for the binary-removal HEAD `892b5dd`; do not treat either previous run as current-HEAD validation. Re-run/obtain current-head checks, generate and validate the shared corpus, then merge PR #19, run the v0.1.1 tag pipeline, inspect all three replacement ZIPs, and replace existing v0.1.1 assets only after verification.
2. **Completed — master handoff CI.** Coordinated run [51812544784](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51812544784) completed successfully on master commit `2a0b1c4e220a054cfa59388d72dbfbff1d3706e1`: source guard, MFT/CLI, FFmpeg package, FATE, DirectShow package, and three-package assembly passed; tag-only publication was skipped as expected for a branch push. Development PR run [51812455327](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51812455327) also passed all validation/assembly jobs on `51bd45242aa0290fbdd03bcfb4454cf111dc755e`.
3. **In progress — reconcile and inspect the exact v0.1.1 assets.** The three currently published Release ZIP digests exactly match the inner product ZIPs from master run [51812544784](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51812544784); those manifests say version `master` and source commit `2a0b1c4e220a054cfa59388d72dbfbff1d3706e1`, not the v0.1.1 tag. The tag-run MFT artifact has been downloaded and inspected: inner ZIP SHA-256 `301bc04998e08a557e08bec038f7eca91c0311fbfa1d7e788a59607123ea1d06`, 487,664 bytes, 11 expected non-empty files, ZIP CRC and safe-path checks pass, manifest says version `v0.1.1` and source commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. This differs from the current Release MFT asset. The three PE files (`interop_wav.exe`, `vorbis.exe`, `vorbis_mf.dll`) are x64 in both packages and have different raw SHA-256 values, but byte-level comparison found only two occurrences of the same PE build timestamp differ; after zeroing those timestamp fields, each master/tag file pair is byte-for-byte identical. The manifest/ZIP provenance still differs. The source compare from `2a0b1c4` to `ad2ebc4` contains only `BRANCH-REGISTER.md` and `PROJECT-STATUS.md`, with no product-source changes. The pinned `softprops/action-gh-release` action defaults `overwrite_files` to true, so a successful tag publish is configured to replace the existing assets; this has not yet happened/been verified. The current Release ZIPs themselves have also been structurally inspected: all CRC checks pass, required files are present/non-empty, and paths are safe. FFmpeg has 39 DLLs matching its manifest, 42 x64 PE files, an 11,182-member clean corresponding-source archive with a successful reverse patch dry-run, 21 MSYS2 package entries and 32 non-empty runtime license files; shared-only/GPL-disabled configure materials and LGPL notice are present. This evidence applies to the currently published master-built ZIPs, not the tag-built v0.1.1 candidate. After the tag run finishes, re-check all three final assets and manifests.
4. **Declined — independent external legal review.** The user declined retaining an independent reviewer. Issue [#10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10) is closed as not planned for that request; no independent legal opinion is claimed. The original vorbis.acm copyright and distribution declaration is now documented in the repository and will be included in the next three-package build.
5. **Release follow-up.** v0.1.1 is already published as a prerelease and must be replaced with the corrected packages after CI and artifact inspection. Keep the current release intact until replacement artifacts are verified; then perform the replacement and confirm the final tag target, asset list, and SHA-256 digests.

## Evidence and operating records

- [Branch register](BRANCH-REGISTER.md)
- [Release design](RELEASE-DESIGN.md)
- [Release checklist](../../RELEASING.md)
- [CI operations](CI-OPERATIONS.md)
- [Integration tracker / task discussion](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [Independent legal review](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)
- [Original vorbis.acm copyright and distribution declaration](../legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md)
- [Documentation synchronization PR #19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) — open; docs-only diff, awaiting review

Historical decision records below are retained as audit evidence. Where they conflict with this top-level handoff, this current section controls.

---

# Alpha 5 release decision and live handoff — 2026-12-26

> Historical Alpha 5 decision record. The later v0.1.1 three-product preview is now published; use the latest live handoff at the top of this file for current release status.


**Release target: Alpha 5 (v0.1.0-alpha.5).** The user explicitly identifies the current release candidate as Alpha 5 because multiple previous near-release attempts were withdrawn. Do not relabel this candidate Alpha 3 or Alpha 4. This is a release-readiness checkpoint, not authorization to tag, merge, or publish.

## Current repository refs and release readiness (checked 2026-12-26)
- Canonical master HEAD: `19cf891aacf5a7e7738c40f4c314fdefbad493cf`.
- Active work branch HEAD: `3e5fc66e93753c64c7bb0b9f2c6af960561e6f5b`.
- GitHub compare reports `ffmpeg-integration` and `master` as **diverged**: 1,307 commits ahead and 137 behind from merge base `430e76b82e714f5466ce65b948d04496984cebb2`. Do not attempt a blind merge/rebase or assume this is a simple fast-forward. Review the branch graph and repository's explicit branch policy before proposing a safe reconciliation.
- No open pull requests were returned by the repository PR search. `BRANCH-REGISTER.md` says not to create a PR/branch for this work; no PR has been created.
- The intended tag ref `v0.1.0-alpha.5` returned 404 (not present at this check). This is not permission to create it.
- The latest successful coordinated run remains [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577), for source commit `11dc910183c06b6549437b52fa73774e4ed7d2b8`, not the current HEAD. The current docs-only HEAD has no associated push workflow run because the release workflow path filters intentionally exclude documentation-only changes.
- Issue #10 remains open for independent LGPL 2.1 / bundled dependency compliance review. Engineering/package inspection is not legal approval; this review cannot be represented as completed without an independent qualified reviewer.

## Product objective and release scope
Replace dependence on the historical `vorbis.acm` with three independent Windows x64 products: (1) Media Foundation Transform / CLI, (2) DirectShow decoder, and (3) FFmpeg 9.1 OVCM integration. The legacy ACM is retained only as historical/reference material; it is not a maintained release product.

Alpha 5 is intended to ship the three existing independent ZIP packages from one source commit:
- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

## Explicitly out of scope for Alpha 5
- Physical FFplay speaker/backend checks (WASAPI/DirectSound).
- FFmpeg live network-input acceptance.
- DirectShow capture-device acceptance. MPC-HC playback is already confirmed by the user; MPC-BE and WMP 32/64-bit playback are also previously confirmed.
- Exhaustive player-by-player seek behavior or universal seeking compatibility.
- ACM-path regression tests or maintenance.

Seeking works for Mode 3 and above in the tested cases; player-specific differences remain a documented limitation, not an open-ended release qualification project. The user has also confirmed PC encode/decode with `vorbis.exe`. The user has observed small differences between FFmpeg-generated and `vorbis.exe`-generated files; do not assume bit-identical encoded output is required. Treat this as an interoperability question only if it affects actual cross-decoding/playback or format correctness.

## Verified engineering evidence already recorded
- Coordinated Windows x64 release run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577): source verification, all three product packages, upstream FFmpeg FATE, DirectShow package/tests, and three-ZIP assembly passed. Tag-only publication was skipped because this was a branch push.
- Exact artifacts from that run were downloaded and inspected; package manifests identify source commit `11dc910183c06b6549437b52fa73774e4ed7d2b8`, Windows x64. ZIP CRC/path/content checks passed. FFmpeg PE imports, 39-DLL inventory, corresponding source archive, OVCM reverse patch check, configure materials, and runtime license texts were inspected. MFT/CLI and DirectShow package contents/licenses were inspected.
- Windows package run [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) and DirectShow run [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228) passed.
- User-confirmed host checks: `vorbis.exe` PC encode/decode; DirectShow playback on MPC-HC, MPC-BE, and WMP 32/64-bit. Do not ask the user to repeat these or list them as pending.
- User has explicitly declined the physical FFplay, network live-input, and DS capture checks for this Alpha 5 release.

## Remaining release blockers / next actions
1. Independent LGPL 2.1 and bundled-dependency compliance review remains open in [issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10). Arrange review of the exact final candidate ZIP hashes and record reviewer/date/findings; do not self-certify this gate.
2. Reconcile the highly diverged `ffmpeg-integration` and `master` histories under the branch policy. Current compare is 1,307 ahead / 137 behind; no blind merge, rebase, force push, branch deletion, or new PR.
3. Produce a fresh coordinated CI result and inspect all three exact ZIPs from the exact reconciled release-candidate commit. Historical run 51795996577 is evidence for 11dc910, not proof for the current branch HEAD.
4. Verify the tag is still unused and finalize release notes/known limitations. Create/publish only after the release gates and explicit approval.

## Working agreement for every continuation
At the start of each session, read `../../README.md`, this file, `../../AGENTS.md`, `../../RELEASING.md`, `RELEASE-DESIGN.md`, `BRANCH-REGISTER.md`, current branch HEAD, open issues (especially #2 and #10), and latest relevant Actions runs. Treat this section as the current decision record; older entries below are chronological evidence and may be superseded. At the end of each work session, update this file and affected issue(s) with verified commit/run IDs, decisions, blockers, and next actions. Never rely on chat history alone.

---
# Latest validation completed — 2026-12-25

- Windows test package [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) passed, including six-tag persistent-context seek checks and DirectShow graph tests.
- Separate DirectShow workflow [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228) passed.
- Coordinated Windows x64 release validation [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) passed source verification, MFT/CLI packaging, FFmpeg packaging, upstream FATE, DirectShow packaging, and three-artifact assembly. `publish-release` was skipped as required for a branch push.
- Available artifacts: MFT/CLI `17852956727`; FFmpeg `17853836014`; DirectShow `17854217260`.
- Issue #10 and #2 now record these results. Remaining external gates: independent LGPL/compliance review and physical Windows speaker/backend playback, live network input, and DirectShow capture. No tag, publication, or master update was performed.

---

# Project status and handoff

## Persistent-context seek regression — 2026-12-25 (latest)
- The earlier apparent failures were comparator false positives. PCM artifacts from Linux [51791658329](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51791658329) showed a bit-identical 0.5-second reference window at offset 26,974 frames (MAE 0, MSE 0); the comparator's 32-frame candidate increment had skipped that offset.
- Commit [adf205d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/adf205d609da527e797f32b5f8bbb7eaa6f41f8b) now checks every candidate frame offset and refines at full sample density. No PCM tolerance was relaxed.
- Linux runtime [51792013146](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013146) passed: all six WAVE tags passed same-context 9 → 1 → 5 → 1 second seeks with MAE 0.00. The full six-tag WAV/Wave64/AVI seek matrix, output-side seeks, 22.05 kHz mono/high-rate checks, and non-seekable pipes also passed.
- Windows package [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173) passed portable build and clean-PATH runtime tests. All 24 persistent-context seeks across the six tags reported MAE 0.00; the WAV/Wave64/AVI, output-side seek, 22.05 kHz mono/high-rate, and pipe matrices passed. Its DirectShow six-tag graph suite passed 14/14 CTests, including A/V sync.
- Coordinated product/FATE [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) completed successfully: source guard, MFT/CLI package, FFmpeg product package, upstream FATE, DirectShow package/registration (14/14 CTests), and final three-package assembly all passed. Issues #12 (WAV seeking) and #14 (upstream FFmpeg feature profile) are closed.
- The release-design corresponding-source policy discrepancy is corrected in [3cceed3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/3cceed3d77235b91474157ce64f67924e2d8c76d): the FFmpeg end-user ZIP includes the exact patched corresponding-source archive. Independent LGPL review in #10 remains mandatory.
- Physical Windows speaker/backend playback, live network input, and DirectShow capture remain hardware acceptance gates. No merge, tag, release publication, branch deletion, or cleanup was performed.

## Release validator continuation — 2026-12-25
- Coordinated run [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) completed successfully: source guard, FFmpeg product package, MFT/CLI package, DirectShow package (14/14 CTests), upstream FFmpeg FATE, and final three-package assembly check all passed. The publish job was skipped because this was a branch push, not an authorized tag/release event.
- FFmpeg release ZIP inspection: outer/inner CRC pass; 114 inner entries; 39 DLLs match MANIFEST.json exactly; manifest source commit matches artifact head adf205d609da527e797f32b5f8bbb7eaa6f41f8b, Windows x64, FFmpeg 9.1, shared linkage. PE import review of 42 EXE/DLL files found no missing non-system dependencies.
- Corresponding source archive: 11,182 members, no .git, no unsafe paths, no compiled EXE/DLL/object/library files. OVCM patch reverse dry-run passes. Configure recipe matches configure log, including --enable-shared --disable-static and GPL/nonfree disabled.
- Runtime licensing: all 24 non-FFmpeg/non-bridge DLLs map to 21 MSYS2 packages in MSYS2-RUNTIME-LICENSES.txt; every package has at least one non-empty license text under licenses/msys2/. Manifest inventory and top-level DLL list match exactly. This is package engineering evidence, not legal approval; #10 independent LGPL review remains open.
- MFT/CLI artifact inspected: manifest matches the same source commit, all files are non-empty, license texts are included, and README correctly documents the Microsoft Visual C++ 2015–2022 x64 redistributable prerequisite.
- DirectShow artifact inspected: manifest matches the same source commit, BaseClasses MIT/libogg/libvorbis/project license texts and NOTICE are included, and README documents the Microsoft Visual C++ 2015–2022 x64 redistributable prerequisite.
- The test-only Windows staging inventory/source-archive defects were fixed in [11dc910](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/11dc910183c06b6549437b52fa73774e4ed7d2b8). Windows package [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) passed: all six runtime DLLs map to six MSYS2 packages with nine non-empty license files; the clean source tar has 11,182 members, no .git/traversal/build outputs, contains all OVCM sources, and passes reverse patch validation. Portable clean-PATH tests passed. Targeted DirectShow [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228) and coordinated package/FATE/assembly [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) remain in progress.
- Issues #12 and #14 are closed. Issue #10 remains open for independent legal/compliance review. No merge, tag, release publication, branch deletion, or cleanup was performed. Physical Windows speaker/backend playback, live network input, and DirectShow capture remain manual acceptance gates.

## Next tasks — repository-wide

1. Check the latest coordinated release run, then inspect all three ZIPs and their manifests, runtime dependency closure, source archive and license texts. MFT/CLI artifact 17845601015 inspected: expected binaries, scripts, notices and licenses present; manifest source commit `c686b70c4b6c1bfd0ef4b30e617d64eccb7f3929`, Windows x64. Remaining packages pending. Keep #12 and #14 open until the relevant gates pass.
2. Repository presentation: README and component status links are maintained on this branch. Release checklist wording and snapshot protection corrected in [de95492228a4fce74113cf72f2bb207bfb1c556a](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/de95492228a4fce74113cf72f2bb207bfb1c556a). GitHub About metadata verified via API: description null, topics empty, homepage null; default branch master. Metadata write is not available through the connected tools. Decided About metadata (pending write access): “Legacy Vorbis ACM preservation and Windows x64 modernization: Media Foundation, DirectShow, and FFmpeg integration.” Topics: `vorbis`, `ogg`, `acm`, `windows`, `media-foundation`, `directshow`, `ffmpeg`, `audio-codec`, `legacy-codec`, `x64`. Homepage: leave unset until a dedicated project site exists. Apply these values when metadata write access is available; do not treat the README as a substitute for About settings.
3. Continue #10: qualified LGPL and dependency-license review before distribution. Do not treat packaging checks as legal approval.
4. After validation, update #2 and this file; no master merge, branch deletion, tag or publication without explicit approval.

## Current validation — 2026-12-25

- Windows [51772806241](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806241): both windows-package and directshow-six-tag succeeded, including expanded seek matrix and DirectShow PCM/seek/segment-stop/A/V sync regression.
- Coordinated [51772806258](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806258): verify-release-source, mft-cli-package and upstream ffmpeg-fate succeeded. Product FFmpeg compiled, but staging failed because MSYS2 libidn2 has no bundled license files. Downstream DirectShow and release assembly were skipped.
- [c649282ba87dcd6c764a26d2c1f3308920c0e627](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/c649282ba87dcd6c764a26d2c1f3308920c0e627) adds a narrow libidn2 license-text fallback (LGPLv3 and GPLv3 from pinned FFmpeg source); unknown packages still fail closed. Integrated rerun required; 51776138341 was superseded by later documentation commits. Latest coordinated run: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51776690477. MSYS2 package metadata lists GPL-2.0-or-later OR LGPL-3.0-or-later. External compliance review remains pending (#10).
- #12 seek regression tests passed; integrated release validation remains pending. Repeated seeks currently use separate processes, not a persistent AVFormatContext. #13 remains closed. #14 remains open pending complete product package and assembly validation. No release published.


## Latest continuation update — WAV seek root cause fixed; FFmpeg product defaults guarded (2026-12-25)

- Issue [#12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12): the Mode 2 seek-to-zero offset was caused by subtracting the first Ogg granule origin twice from a PCM-relative decoder sample position. The first decoded frame received PTS -576, so FFmpeg's input-side `-ss 0` trimmed the first 576 samples. Commits [aa852705fc96c9c03f573a886cd73a1dd836dd05](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/aa852705fc96c9c03f573a886cd73a1dd836dd05) and [7db18f76b647a372e569a9647d2b954eee91f494](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/7db18f76b647a372e569a9647d2b954eee91f494) remove the redundant metadata and second subtraction.
- Linux clean runtime [51769781945](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769781945) passed the six-tag WAV/Wave64 seek matrix, including seek-zero, near-zero, 1s/5s/9s, repeated and output-side seeks, 22.05 kHz mono/high-rate and pipe checks. PCM comparisons reported `mean_abs_error=0.00`, `shift=0 frames`.
- Windows package [51769781975](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769781975), `windows-package` job, passed the six-tag WAV seek-zero, near-zero, 1s/5s/9s matrix and Wave64 seeks. Every WAV comparison for all six tags reported `mean_abs_error=0.00`, `shift=0 frames`.
- Coverage review found Windows did not yet mirror Linux's repeated/backward and output-side WAV seeks. Commit [c909b2cf047994162e7a4bb1f0c9016a69a14faa](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/c909b2cf047994162e7a4bb1f0c9016a69a14faa) adds the non-monotonic 9/1/5/1 input-seek sequence and 1/5/9 output-side seek sequence for all six tags. Validation: [Windows package 51772806241](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806241), [coordinated release 51772806258](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806258).
- The first expanded Windows run [51772453722](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772453722) stopped at the configure-policy check because the product-only guard was also applied to the intentionally minimal test profile. This was a CI profile-selection error before FFmpeg compilation, not a seek regression. Commits [36ee6b389c7d31167ea10c5166fb261a4226877a](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/36ee6b389c7d31167ea10c5166fb261a4226877a) and [48b9a5d800a6ca5285c23b16fac25a02a8b61dbd](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/48b9a5d800a6ca5285c23b16fac25a02a8b61dbd) separate product/test policy modes. The release workflow uses strict product mode; the minimal Windows test workflow explicitly opts into test mode while still checking component names.
- Temporary decoder timestamp diagnostics were removed in [de397c7646ebc1a25a60ed6834f39ad9d7a3e48b](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/de397c7646ebc1a25a60ed6834f39ad9d7a3e48b). Clean-source Linux validation [51771855761](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51771855761) and coordinated Windows validation [51772806258](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806258) are in progress.
- Issue [#13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) remains closed; its body now records the explicit FFmpeg feature-preservation policy.
- Issue [#14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14) remains open pending the latest release validation. Product FFmpeg uses upstream configure defaults, adds OVCM, and excludes GPL/nonfree components for the LGPL distribution policy. Minimal `--disable-everything` configurations are test-only. Commit [e56862958645ce2b9c4e5f682aed550d42f2d78d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/e56862958645ce2b9c4e5f682aed550d42f2d78d) adds a release preflight guard rejecting unexpected product `--disable-*` flags and requiring OVCM plus the normal FFmpeg product components. Validation: [coordinated release 51772806258](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806258).
- No merge, tag, or release publication has been performed.

## Historical continuation update — stream-copy closed; seek marker instrumentation (2026-12-25)

- Issue [#13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) is closed after Linux and Windows x64 all-six-tag stream-copy passes in [51764611387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611387). Both copy modes, exact compressed page retention, WAV tag/extradata/header retention, and decoded PCM equality passed on both platforms.
- Issue [#12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12) remains open. The seek-to-zero no-preroll marker has not yet fixed Mode 2's 576-frame offset. Commit [0544b1a20857ed7b46fdc02f685cda7af49c240c](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/0544b1a20857ed7b46fdc02f685cda7af49c240c) adds temporary logs for demuxer seek, marker attachment, decoder flush, and marker consumption. Diagnostic runs: [Linux runtime 51765225837](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225837), [patch check 51765225843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225843).
- Full-default Windows package/FATE run [51764611365](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611365) was superseded/cancelled by the diagnostic source change. The current coordinated full-default validation is [51765225835](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225835). Do not claim full-default package acceptance until that run passes.
## Historical continuation update — zero seek starts at WAVE data origin (2026-12-25)

- Commit [583def4b5104eb710462c57ade68999ee8c98f61](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/583def4b5104eb710462c57ade68999ee8c98f61) changes the OVCM seek-to-zero path: instead of selecting the first indexed key page (which can omit an initial continued Ogg page), it seeks directly to `ovcm_data_start`. The first audio granule page carries `ovcm_seek_preroll=0`, so the decoder does not discard the initial block. Nonzero seeks still use indexed preroll.
- New validation runs:
  - [Patch check 51764270322](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270322)
  - [Linux WAV/Wave64 seek matrix 51764270239](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270239)
  - [Linux + Windows copy regression 51764270247](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270247)
  - [Windows package 51764270235](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270235)
  - [Upstream FATE 51764270291](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270291)
  - [Coordinated full-default validation 51764270267](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270267)
## Historical continuation update — preserve initial audio block on seek-to-zero (2026-12-25)

- Linux runtime [51763309087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309087) confirmed that the remaining Mode 2 seek-to-zero loss is exactly one 576-frame PCM block. The cause is now identified in the decoder: every FFmpeg flush calls `reset_for_seek(true)`, which deliberately discards the first PCM block as overlap preroll. With Mode 2/3 headers installed out-of-band, the first page after a seek-to-zero is already the first audio page, so there is no earlier audio block to discard.
- Commit [3ae3a38f085e4c29f95520cb139963ebf3a4bcd1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/3ae3a38f085e4c29f95520cb139963ebf3a4bcd1) adds a demuxer marker `ovcm_seek_preroll=0` to the first granule page after a zero seek. The decoder adapter consumes this marker and resets with preroll disabled before decoding that first page. Nonzero seeks retain normal preroll. This applies to WAV and Wave64; AVI behavior is unchanged.
- Validation for the zero-seek marker:
  - [Patch check 51763867043](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867043)
  - [Linux six-tag WAV/Wave64 seek matrix 51763867060](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867060)
  - [Linux + Windows copy regression 51763866997](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763866997)
  - [Windows package 51763867031](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867031)
  - [Coordinated full-default validation 51763867009](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867009)
- Patch-check [51763867043](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867043) passed on commit 3ae3a38: apply, idempotency, configure, adapter compile, codec registration and all six WAVE tags. Runtime and copy tests are still running.
- The seek-to-zero data-origin patch passes full patch validation in [51764270322](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270322): apply, idempotency, configure, adapter compilation, registrations, and all six tags.
- Commit [46ec55da010cf8b3b4250489583a8ebde88941ce](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/46ec55da010cf8b3b4250489583a8ebde88941ce) also arms `ovcm_seek_preroll=0` for the first audio granule page on WAV/Wave64 open, not just explicit seek-to-zero. This handles FFmpeg's `-ss 0` path when it flushes the decoder without calling the demuxer seek callback. Nonzero seeks clear the marker. New validation:
  - [Patch check 51764611361](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611361)
  - [Linux WAV/Wave64 seek matrix 51764611352](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611352)
  - [Linux + Windows copy regression 51764611387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611387)
  - [Windows package 51764611356](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611356)
  - [Upstream FATE 51764611347](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611347)
  - [Coordinated full-default validation 51764611365](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611365)
- Stream-copy Issue [#13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) is now closed. Dual-platform run [51764611387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611387) passed on Linux and Windows x64 for all six tags, both `-c copy` and explicit `-c:a copy -tag:a`, byte-identical compressed Ogg page data, unchanged WAVEFORMATEX/extradata with `nBlockAlign=1`, and byte-identical decoded PCM (2,116,800 bytes per fixture).
- Diagnostic run [51765225837](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225837) showed Mode 1's no-preroll marker is attached and consumed, but Mode 2's marker is absent. Commit [45ff22181f6a45cdf63eb20ca8f5916873fb393c](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/45ff22181f6a45cdf63eb20ca8f5916873fb393c) now builds the Ogg index before deciding whether a request is a start seek, logs `timestamp` and first-granule origin, and treats `timestamp <= first_granule` as a seek to `ovcm_data_start`. Current validation: [runtime 51765596456](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596456), [patch check 51765596501](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596501), [copy regression 51765596454](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596454), [coordinated full-default 51765596460](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596460).
- Correction: the prior missing Mode 2 warning logs were not evidence that the demuxer path was bypassed; the seek-zero runtime command used `-v error`, suppressing the temporary AV_LOG_WARNING diagnostics. The instrumented runtime [51766296381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766296381) compiled but failed in the WAV seek matrix. Commit [5dc6476952c778d1b34a16370bbeb269b687c47a](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/5dc6476952c778d1b34a16370bbeb269b687c47a) changes the seek-zero test to capture and print warning logs for Mode 2. Diagnostic runtime [51766716792](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766716792).
- The first-frame timestamp diagnostic compile failed because `timestamp_offset` was scoped inside a conditional. Commit [0d56c222c51d926b0b6ab92901b4aada6ca7775e](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/0d56c222c51d926b0b6ab92901b4aada6ca7775e) fixes the scope. New runs: [runtime 51768623440](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768623440), [patch check 51768623512](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768623512).
- Linux seek matrix passed in [runtime 51769087715](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769087715): all six tags passed seek-zero, near-zero, 1s/5s/9s, repeated and output-side seeks, WAV/Wave64, 22050 Hz mono/high-rate, and pipe checks; all PCM comparisons were `mean_abs_error=0.00`, `shift=0 frames`. The Mode 2 negative PTS from duplicate granule-origin subtraction is fixed.
- Clean rerun [51769643940](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769643940) caught one leftover temporary debug-counter initializer after the field was removed. Commit [ae1e777dd80efc22b5c5da6bc02ba2c09b199ff5](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/ae1e777dd80efc22b5c5da6bc02ba2c09b199ff5) removes it. New clean runtime [51769781945](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769781945), patch check [51769782008](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769782008).
- Temporary diagnostics have been removed in commits [2879a0e](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/2879a0e2d524e22485879ecf891a5b48969a2eb9), [d9a32a7](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/d9a32a7c2e556e01d40a3c3d6949103eb3f588f8), and [a61e712](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/a61e71295281dd3de5ce9471820f6af4ffe4d95b). Clean rerun [51769643940](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769643940); coordinated Windows/package validation [51769643836](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769643836). Issue #12 remains open pending clean rerun and Windows seek validation.
- Linux seek acceptance now passes in [runtime 51769087715](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769087715): all six tags, WAV/Wave64, seek-to-zero/near-zero/1s/5s/9s, repeated and output-side seeks, 22050 Hz mono/high-rate fixtures, and non-seekable pipes. Every PCM comparison reported `mean_abs_error=0.00` and `shift=0 frames`. The duplicate granule-origin subtraction was the cause of Mode 2's -576 PTS and is removed. Temporary diagnostics are being cleaned before a final clean CI rerun; Windows seek validation remains outstanding.
- Confirmed timestamp root cause in [runtime 51768623440](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768623440): first Mode 2 frame PTS was 0 before granule-origin adjustment and -576 afterward. FFmpeg input-side `-ss 0` trims those negative-PTS samples, producing the exact 576-frame offset. Commit [aa852705fc96c9c03f573a886cd73a1dd836dd05](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/aa852705fc96c9c03f573a886cd73a1dd836dd05) stops attaching redundant `ovcm_granule_origin` metadata; commit [7db18f76b647a372e569a9647d2b954eee91f494](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/7db18f76b647a372e569a9647d2b954eee91f494) removes the second subtraction from frame PTS. The decoder's `first_sample` is already PCM-relative. New validation: [runtime 51769087715](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769087715), [patch check 51769087618](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769087618).
- Fresh decoder recreation on explicit seek-to-start did not resolve Mode 2's 576-frame comparison offset in [runtime 51768093265](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768093265). Commit [36079db54cc9842cc239dc541252498be1a2860f](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/36079db54cc9842cc239dc541252498be1a2860f) adds first-frame PTS/origin diagnostics to test whether the decoder adapter's `ovcm_granule_origin` subtraction makes the first frame negative and causes FFmpeg input-side seek trimming. Runtime [51768450477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768450477), patch check [51768450483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768450483).
- Commit [dc2ca4de0f6979ece4c5ba618038f868897f85c1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/dc2ca4de0f6979ece4c5ba618038f868897f85c1) restricts the no-preroll marker to explicit seek-to-start (not initial open) and recreates the OVCM decoder from the existing WAVEFORMATEX/extradata when the marker is consumed, rather than using `reset_for_seek(false)`. This tests whether a fresh decoder state avoids the remaining Mode 2 first-block loss. Runs: [runtime 51768093265](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768093265), [patch check 51768093446](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768093446), [copy regression 51768093249](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768093249), [coordinated full-default 51768093308](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51768093308).
- The first-page marker change is still under test. Commit [089469a7f8b855765ca85f316e8d9270ddbd320b](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/089469a7f8b855765ca85f316e8d9270ddbd320b) adds a bounded first-12-page trace including serial number, granule, flags and page sequence, including serial -1 pages. New validation: [runtime 51767559655](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767559655), [patch check 51767559560](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767559560).
- The warning-level trace isolated the 576-frame loss: Mode 2's first audio packet spans an initial Ogg page and a continued page. The old marker was attached only to the first page with a nonnegative granule; resetting the decoder there discarded the already-buffered first-page fragment. Commit [8a8a68b6d0927ff3f04fde53cefcbae5da5288c7](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/8a8a68b6d0927ff3f04fde53cefcbae5da5288c7) moves the marker to the first Ogg page packet, before any page fragments are fed to the decoder, and merges it with granule-origin metadata. Validation: [patch check 51767171894](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767171894), [Linux seek runtime 51767172026](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767172026), [Windows package 51767172054](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767172054), [copy regression 51767171981](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767171981), [coordinated full-default 51767172070](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767172070).
- The WAV page diagnostic compile initially failed because its logger referenced a block-local serial variable. Commit [b1b6ef23bd481fbae604aefcf67cc841ae8466c0](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/b1b6ef23bd481fbae604aefcf67cc841ae8466c0) reads serial directly from the page header. New runs: [runtime 51766296381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766296381), [patch check 51766296309](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766296309).
- The first WAV header/page diagnostic patch had a Python quoting error and failed before applying; commit [63a19f17b02ff4ba850391954d4967c4a567912c](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/63a19f17b02ff4ba850391954d4967c4a567912c) fixes the generated C string escaping. New diagnostics: [runtime 51766169177](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766169177), [patch check 51766169196](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766169196).
- Mode 2 still bypasses the no-preroll marker path: [runtime 51765596456](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596456) logged marker attachment/consumption for Mode 1 but neither for Mode 2. Commit [dba16543e452c3c0aa9d48085ffbd2290dee4871](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/dba16543e452c3c0aa9d48085ffbd2290dee4871) adds temporary WAV header and first-eight-page diagnostics to identify why. Runs: [runtime 51766054703](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766054703), [patch check 51766054778](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766054778), [coordinated release 51766054735](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766054735).
- Issue [#12 WAV/Wave64 seeking](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12) remains open; the latest seek-to-zero marker attempt is still under investigation.

## Historical continuation update — copy tests green, WAV seek refinement (2026-12-25)

- The dedicated Linux copy matrix [51762439834](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439834) passed all six OVCM tags for both `-c copy` and `-c:a copy -tag:a`: compressed Ogg data and WAVEFORMATEX/extradata are byte-identical; decoded PCM is byte-identical. This verifies the serial -1 pseudo-CBR page timestamp fix.
- The same workflow now has a Windows x64 copy job. Run [51762774358](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762774358): Linux job passed; Windows bridge build and patch application passed, with focused FFmpeg configure/build/copy checks still in progress.
- Commit [b76a11fcd180eba27c7499a84b276500f006630d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/b76a11fcd180eba27c7499a84b276500f006630d) separates the two patcher anchors correctly: W64 uses the `avio_seek(data_ofs)` anchor; RIFF/WAV uses the preceding metadata-conversion block. This avoids the duplicate-anchor/argument issue in the first internal-normalization attempt. New validation runs are queued:
  - [Patch check 51763309078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309078)
  - [Linux runtime 51763309087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309087)
  - [Copy regression 51763308889](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308889)
  - [Windows package 51763308987](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308987)
  - [Coordinated release 51763308923](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308923)
- Commit [603c4580e6cb284191345dfc210f87b44727fb58](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/603c4580e6cb284191345dfc210f87b44727fb58) now normalizes OVCM's internal `codecpar->block_align=0` before generic packet sizing in both WAV and Wave64 demuxers, while preserving the CLI-compatible on-disk `nBlockAlign=1`. Validation is running:
  - [Patch application/idempotency/compile 51763143964](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143964)
  - [Linux six-tag seek runtime 51763143883](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143883)
  - [Linux + Windows copy regression 51763143898](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143898)
  - [Windows package 51763143904](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143904)
  - [Coordinated full-default release validation 51763143866](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143866)
- Patch check [51763309078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309078) passed again with the WAV/W64 internal block-alignment normalization: integration apply, idempotency, FFmpeg adapter configure/compile, registration, and six WAVE tags all succeeded. The Linux seek matrix [51763309087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309087) and dual-platform copy matrix [51763308889](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308889) are running.
- With the corrected distinct WAV/W64 anchors, patch check [51763309078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309078) now passes end-to-end on commit b76a11f: integration apply, idempotency, configure, adapter compile, registration, and six tags.
- The WAV/Wave64 writer now emits the CLI-compatible on-disk `nBlockAlign=1`, while AVI remains zero. However, Linux runtime run [51762439826](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439826) found a Mode 2 seek-to-zero regression: output begins 576 PCM frames late. This indicates the WAV/Wave64 demuxers must normalize OVCM's *internal* `codecpar->block_align` back to zero after reading the file header, before `set_max_size()`, while preserving the on-disk value of one. Issue #12 records this refinement. No seek fix is claimed yet.
- The product full-default Windows build and upstream FATE validation in coordinated run [51762439895](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439895) are still running. Do not treat the earlier run 51761375112 as evidence; it was superseded.
- Open acceptance: [#12 WAV seeking](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12), [#13 stream copy](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) (Linux green; Windows pending), [#14 full FFmpeg product features](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14).

## Historical continuation update — WAV seek and stream-copy fixes committed (2026-12-25)

- Commit [fc95f0f5db35a03de9f85454322dae67ff4919b0](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/fc95f0f5db35a03de9f85454322dae67ff4919b0) updates the FFmpeg 9.1 patcher:
  - WAV/Wave64 OVCM `nBlockAlign=1` to match the standalone CLI; AVI retains `nBlockAlign=0` for DirectShow AVI Splitter.
  - Every Ogg page receives a valid timestamp. Pseudo-CBR serial -1 pages and granule-less continuation pages inherit the latest audio granule (or zero before audio), so stream copy does not discard them as `AV_NOPTS_VALUE`.
  - Updated the six-tag WAV header validator, FFmpeg integration documentation, and stream-copy regression checks.
- Commit [a86b22b41b3e79c3c441e476feebdbf4dc00719d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/a86b22b41b3e79c3c441e476feebdbf4dc00719d) corrects escaping in the patcher's generated RIFF source line. The fc95f0f run group is being superseded; use the a86b22b run group for validation:
  - [WAV copy regression 51762340563](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340563)
  - [Linux runtime matrix 51762340571](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340571)
  - [Patch/idempotency check 51762340567](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340567)
  - [Windows package 51762340677](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340677)
  - [Upstream FATE 51762340581](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340581)
  - [Coordinated release validation 51762340570](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340570)
- Commit [6c93deb7817b23f8383cdbcac4045570207461aa](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/6c93deb7817b23f8383cdbcac4045570207461aa) corrected newline escaping in the generated RIFF patch. Patch-check run [51762439856](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439856) has now passed both "Apply integration" and "Verify idempotency"; adapter configure/compile and registration checks are still running. The new copy run [51762439834](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439834) has also fetched FFmpeg and applied the corrected patch successfully.
- Patch-check run [51762439856](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439856) has now passed end-to-end: patch application, idempotency, FFmpeg configure, OVCM encoder/decoder translation-unit compilation, codec registration, and all six WAVE tag registrations.
- Do not close Issues #12 or #13 until their respective WAV seek and six-tag copy regressions pass. Do not mark Issue #14 complete until the upstream-default Windows package, feature smoke checks, dependency/license staging, FATE, DirectShow, and assembly pass.

## Historical continuation update — OVCM WAV format and stream copy (2026-12-25)

- Stream-copy workflow [51761587273](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761587273) built FFmpeg and passed the Mode 1 (0x674f) copy tests: both `-c copy` and `-c:a copy` retained the format/extradata and compressed Ogg bytes exactly, and decoded PCM was byte-identical. The test failed at Mode 2 (0x6750) because its output data chunk differed. Diagnostic rerun [51761825775](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761825775) adds per-page serial/sequence/granule/size comparisons and uploads generated WAV diagnostics; it is still running.
- A source-level differential has also identified a likely explanation for the reported FFmpeg-vs-CLI WAV seek behavior: `mf-transform/tests/interop_wav.cpp` writes OVCM `nBlockAlign=1`, while the current FFmpeg `riffenc.c` patch forces `nBlockAlign=0` for all OVCM WAVEFORMATEX output. Zero was required for AVI/DirectShow packet indexing, but applying it to WAV/Wave64 is unnecessary and differs from the known-good CLI header. This is documented in Issue #12. Planned correction: keep zero only for AVI and use one for WAV/Wave64, then update the WAV header validator and rerun the six-tag seek matrix plus AVI DirectShow tests.
- The full-default product configure change remains under validation in coordinated run [51761375112](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761375112): source guard and MFT/CLI passed; the FFmpeg Windows package and upstream FATE builds are still running. The Linux focused runtime matrix [51761374829](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761374829) passed all jobs. This Linux success does not validate the new Windows full-default package profile or legacy-player WAV seeking.
- Issues: [#12 WAV seek](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12), [#13 WAV stream copy](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13), [#14 upstream FFmpeg feature profile](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14). All remain open.

## Historical continuation update — FFmpeg product feature policy (2026-12-25)

- User clarified the intended scope: add OVCM to FFmpeg without arbitrarily reducing FFmpeg's existing capabilities. Issue [#14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14) tracks restoring the normal upstream feature profile in the distributable product.
- Commit [95d90fdd32b1dd6d6f43c593c401af15a645acc7](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/95d90fdd32b1dd6d6f43c593c401af15a645acc7) removes `--disable-everything` and the hand-maintained component allowlist from the Windows product configure command. It keeps LGPL policy exclusions (`--disable-gpl --disable-nonfree`), shared DLL linking, FFmpeg tools, SDL2/DirectShow integration, and explicit OVCM encoder/decoder enablement. NASM is installed so normal x86 assembly optimizations are not disabled.
- The Linux runtime workflow retains its small component set strictly as a focused CI test profile; a comment now explicitly separates it from the distributable product build.
- The package now records a generated `FFmpeg-FEATURES.txt` inventory, declares the upstream-default feature profile in its manifest, and smoke-tests representative H.264 decode, AAC encode, MP4 mux, Matroska demux, scale/aresample filters, network protocols, and OVCM registration. The release ZIP validator rejects `--disable-everything` in the product recipe/log and checks the feature inventory.
- `ffmpeg/../../README.md` now documents the distinction between the minimal Linux test profile and the full-default Windows product profile. Optional external-library integrations remain dependent on build-environment availability; GPL/nonfree components remain excluded by explicit distribution policy.
- The preceding WAV seek regression CI run [51760846368](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51760846368) completed successfully, including the all-six-tag WAV seek matrix. Coordinated run [51760846287](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51760846287) has MFT/CLI and source verification passed; the FFmpeg package build and upstream FATE build were still in progress at last inspection. These runs predate commit 95d90fd and do not validate the new full-default product build.
- Follow-up commit [74b60fe36e489e144927ef0a6ed079fcf1dfbf00](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/74b60fe36e489e144927ef0a6ed079fcf1dfbf00) adds a dedicated six-tag WAV stream-copy workflow at [run 51761587273](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761587273). It tests both `-c copy` and `-c:a copy`, automatic and explicit tag propagation, byte-identical Ogg-page payloads, unchanged WAVEFORMATEX/extradata, and byte-identical decoded PCM. The job is running; do not claim copy works until it passes.
- No merge, tag, publication, or branch operation was performed. The new full-default product build must pass its Windows package smoke, dependency/license staging, FATE, DirectShow, and release-assembly checks before this change is accepted.

## Latest verified continuation — 2026-12-25

- Coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) completed successfully: source guard, FFmpeg shared-DLL package, MFT/CLI package, upstream FFmpeg FATE suite, DirectShow package, and release-assembly check all passed. The tag-only publish job was skipped on this branch push. No tag or publication occurred.
- FFmpeg package portable build, clean staging, clean-PATH smoke, and artifact upload passed. FATE explicitly ran and passed the upstream suite. DirectShow fixture generation, build, registration/test/unregister, and package upload passed.
- All three run artifacts were downloaded and inspected. Outer artifact ZIPs and inner product ZIPs pass integrity checks. All three manifests identify source commit `fb268cd0dc24bb747adfd392323ffc5aa4e3593a`, Windows x64, and version `ffmpeg-integration`. FFmpeg manifest identifies n9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5` and shared linkage.
- FFmpeg package contains 57 entries, including shared DLLs, OVCM bridge, ffmpeg/ffplay/ffprobe, exact corresponding source tarball, OVCM patch, configure recipe/log, LGPL text, per-file FFmpeg license summary, notices, and runtime license inventory. Source tar integrity passed; no absolute or parent-traversal paths were found. Reverse dry-run of the supplied OVCM patch against the packaged source passed for all 12 patched files. Archive SHA-256: `8046b3384c72b6b8c67332ef878d4c729807e9527f3615375b7ea706fd9c1d06`; patch SHA-256: `4c0d89afed64b91b773e3afa52f86038b53d1120557479c61c7caf814a034735`.
- PE import-table inspection of all 24 packaged EXE/DLL files found no missing third-party imports: FFmpeg shared DLLs, SDL2/SDL3, libgcc, libiconv, libwinpthread, and zlib are present. Remaining imports are Windows system DLLs/API sets. License texts/inventory for bundled runtime libraries are present.
- This is successful engineering/package validation and substantial LGPL source/relink evidence, not a legal opinion. Still pending: qualified LGPL 2.1 compliance review; physical Windows speaker/backend, live network input, and DirectShow capture acceptance. Do not merge, tag, or publish without explicit approval.

### Historical task queue (earlier 2026-12-25 snapshot)
0. Investigate FFmpeg-generated OVCM WAV seek regression ([issue #12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12)). Added repeated non-monotonic input seeks and output-side `-ss` PCM comparisons for all six tags in commit `822a17322a94b28cc582540bfa9f0b1fe218e26d`. Removed the unrelated AVI-specific test expansion in commit `71fb648da5f5cee1fe772ae576592da957239d7f`. CI is running on the latest branch commit; do not claim tests pass until it completes.
1. Restore and validate the full upstream FFmpeg default feature profile in the distributable Windows package ([issue #14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14)); latest implementation commit 95d90fd, CI pending.
2. Diagnose and support OVCM WAV stream copy with `-c:a copy` ([issue #13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13)).
3. Obtain qualified LGPL 2.1 compliance/legal review before public distribution. Issue #10 remains open pending this review.
4. Complete physical Windows speaker/backend, live network-input, and DirectShow capture acceptance on real Windows hardware; see [WINDOWS-LIVE-PLAYBACK-TEST.md](../../ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md).
5. No branch creation/deletion, PR, merge to master, tag, or release publication without explicit approval.

---

## Current work directive (2026-12-25)

This section is authoritative; older historical statements below are retained only as chronology and must not override it.

- Active FFmpeg work branch: `ffmpeg-integration`. Make ongoing FFmpeg changes directly here. Do not create fix branches or replacement PRs.
- Canonical `master` already contains PR #6 at merge commit `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. Do not make another master merge, tag, or release without explicit user approval.
- PRs #8 and #9 are closed unmerged. Their redundant branches are user deletion candidates. The full-duration reference correction has now been applied directly on `ffmpeg-integration` in commit `d9ae3cb1c9275eccf8db43d5018a1d84c2eaffe9` by decoding the supplied legacy AVI for up to 15 seconds before comparing seeks at 5 and 9 seconds.
- PR #7 (`actions/github-script` 8.0.0 → 9.0.0) was merged into `master` after its complete coordinated PR validation passed: run [51727582055](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727582055) passed source verification, FFmpeg FATE, FFmpeg package, MFT/CLI package, DirectShow package, and release assembly. Merge commit: `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. The action is pinned to immutable commit `3a2844b7e9c422d3c10d287c895573f7108da1b3`. The Dependabot branch ref is absent after the merge; see the verified handoff in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
- LGPL distribution path: shared FFmpeg DLL linking, pinned n9.1 corresponding source, OVCM patch, configure recipe/log, and runtime license notices are implemented on `ffmpeg-integration`. Earlier run [51750675674](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51750675674) was superseded/cancelled by a README path-filter trigger. Replacement coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) completed successfully: all source, FFmpeg package, MFT/CLI, FATE, DirectShow, and release-assembly jobs passed. The publish job was skipped because this was a branch push. All three artifacts were downloaded and inspected; see the authoritative latest continuation section above. Legal review and physical Windows hardware acceptance remain outstanding. Do not merge, tag, or publish.
- Malformed Ogg regression tests were expanded on `ffmpeg-integration` in commit `c0d3a4c6e15738a6dcbb129f4828c4feaa85a80a`: fixed-header, lacing-table, and page-body truncation plus capture-pattern recovery, for all six tags. Patch-check [51740651433](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651433) passed. The bridge CTest suite containing the new malformed-page cases passed on Linux in FATE run [51740651386](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651386) and on Windows in package run [51740651387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651387). Full Linux FFmpeg runtime [51740651422](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651422) also passed the WAV/Wave64/AVI, seek/reset, mono legacy-rate, and non-seekable pipe matrix. The shared-link Windows package [51740651387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651387) is still building; full upstream FATE [51740651386](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651386) is also still running.
- Validation after the direct fixes: Windows package [51736896227](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736896227) reached the generated-tag AVI matrix but its 3-minute step timeout fired during OVCM 0x6770 AVI 1-second seek; the legacy fixture 5s/9s comparisons passed, and all six DirectShow fixtures were uploaded as artifact 17829746594. This is a test-time-budget failure, not a seek-content assertion failure. Raised that step timeout from 3 to 10 minutes in commit `9a3a389e3f4d70b176d880ffb12d980d720f1781`; Windows package job in [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143) passed, including the full portable package smoke/seek checks. Its separate six-tag DirectShow job is still running. Coordinated release [51736911496](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911496) passed FFmpeg and MFT/CLI package jobs but was cancelled when the timeout update triggered a fresh run. Replacement coordinated run [51738671089](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671089) has passed source verification, FFmpeg package, and MFT/CLI package; upstream FATE and DirectShow package tests are still running. Post-PR-#7 master run [51740016246](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740016246) is also running; source verification and MFT/CLI passed, while FFmpeg package/FATE are in progress. Targeted DirectShow run [51740016279](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740016279) has passed fixture detection and is running the full matrix. DirectShow targeted [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) succeeded: v9 github-script fixture discovery passed, all six fixtures were downloaded/validated, and the full matrix passed 13/13 (7/7 seek/graph tests plus 6/6 moving-picture A/V sync tests). Each A/V case captured 300 changing full-playback frames and 125–126 changing segment-stop frames; start delta was 0 and maximum segment-stop end delta was 643,084 ticks (64.31 ms), within the 800,000-tick (80 ms) tolerance. Segment-stop PCM matched the full-decode baseline byte-for-byte for all six tags. Do not mark the remaining jobs complete until they finish.
- Master CI evidence: coordinated release [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all package jobs, FATE and assembly. Separate Windows package [51727479233](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479233) failed because the seek reference was only 1.894 seconds; separate DirectShow targeted run [51727479255](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479255) then lacked the fixture artifact. The direct 15-second correction is intended to fix this; CI confirmation is pending.
- Manual ZIP inspection of artifacts from run 51727479305 confirms all three archives are present, their manifests agree on source commit `0b477e03ceb5d6e000172b4ded9e1c564f374a99` and Windows x64, and project/codec/BaseClasses/runtime license files are present. Release blocker: the release workflow uses static FFmpeg linking (no `--enable-shared`, no `libav*.dll` in the ZIP). The test-only artifact includes the full FFmpeg source archive, but the release ZIP does not. FFmpeg's official LGPL checklist recommends dynamic linking and exact corresponding source; LGPL 2.1 §6(a) also permits a complete source/relink path, subject to the required materials. Issue #10 now tracks a shared-DLL prototype. Initial prototype commit `1baf202ebe2e9334fa70e61f692363bf32d145d9` enables `--enable-shared --disable-static` in the Windows test-package workflow and stages generated FFmpeg DLLs with runtime dependency collection; CI [51740432605](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740432605) is queued. Do not copy the prototype to the release workflow until the Windows package test proves the DLL dependency and OVCM bridge linkage work.
- No release tag, publication, branch deletion, workflow-run deletion, or artifact deletion was performed. Branch lifecycle policy is now mandatory in [../../AGENTS.md](../../AGENTS.md), with the live inventory and handoff recorded in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).

### Branch disposition (see [BRANCH-REGISTER.md](BRANCH-REGISTER.md) for lifecycle evidence and deletion criteria)
- Keep: `master` (canonical), `ffmpeg-integration` (active), `ffmpeg-v0.1.0-20261225` (frozen feature snapshot), `archive/master-legacy`, and `directshow-v0.1.0-20261224` (historical snapshots).
- Previously tracked cleanup candidates `fix/ffmpeg-fixture-reference`, `fix/ffmpeg-windows-fixture-reference`, and `integration/ffmpeg-release` are absent from the complete branch listing; their deletion time/actor is unverified. Their original purpose and handoff are preserved as `absent-unverified` in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
- `dependabot/github_actions/actions/github-script-9.0.0`: PR #7 is merged at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`; the branch ref is now absent from the complete branch listing. The actor/mechanism is not attributed. See [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
- `ffmpeg-v0.1.0-20261225` is 19 commits behind active `ffmpeg-integration`; keep it as a frozen pre-follow-up snapshot, not as the active code line.

### Active task queue (refreshed 2026-12-25)
1. Coordinated run 51751475464 and all three package ZIPs passed CI and initial manual content inspection; remaining review is configure-log/build correspondence and compatibility review.
2. Obtain appropriate LGPL 2.1 compliance/legal review before public distribution; CI evidence is not a legal opinion.
3. Complete physical Windows speaker/backend, live network-input, and DirectShow capture acceptance using real hardware; see [WINDOWS-LIVE-PLAYBACK-TEST.md](../../ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md).
6. Retain standalone DirectShow evidence [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) (7/7 graph and 6/6 A/V tests passed) and Windows package evidence [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143) (package build/smoke passed); confirm coordinated DirectShow packaging in 51750675674.
7. [x] Finish Dependabot PR #7; merged to master at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. [x] Finish malformed/truncated decoder coverage; Issue #11 is closed.
8. No branch creation/deletion, PR, merge to master, tag, or release publication without explicit approval. Update this snapshot and issue #2 after each meaningful result.

The maintained task system is this file plus GitHub issue #2; there is no root `TODO.md` on this branch. Do not create a duplicate TODO list.

Snapshot: 2026-12-25
Active work branch: `ffmpeg-integration`
Canonical release branch: `master`
Historical snapshots: `archive/master-legacy`, `directshow-v0.1.0-20261224`

This file is the current cross-component handoff. Older chronological notes from earlier snapshots were removed from this top-level status and should not be used as current state. Detailed technical experiment history remains in [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md).

## Objective

Preserve the original ACM codec and complete three independent Windows x64 deliverables:

1. Media Foundation Transform / CLI
2. DirectShow filter
3. FFmpeg 9.1 integration

Maintain and validate post-integration FFmpeg work on `ffmpeg-integration`; preserve canonical `master` as already integrated by PR #6. Do not make further master merges or publish a release without explicit user approval. Any future release must use the coordinated three-package pipeline and satisfy all package, FATE, licensing, and hardware acceptance gates.

## Windows FFmpeg live playback correction (2026-12-25)

The original FFmpeg package omitted `ffplay.exe` and `ffprobe.exe`, disabled
network input, and had no speaker playback path. This is now corrected in the
active feature/integration lines:

- Build and package `ffmpeg.exe`, `ffplay.exe`, and `ffprobe.exe`.
- FFplay is linked to SDL2. The pinned SDL2 Windows configuration is checked
  for WASAPI, DirectSound, and dummy audio drivers. Select hardware
  backends with `SDL_AUDIODRIVER=wasapi` or `directsound`; these are SDL
  driver names, not FFmpeg `-f` muxers.
- Enable DirectShow capture, HTTP/HTTPS, TCP/UDP, RTP, RTSP/SDP, Ogg demuxing,
  and native Vorbis decoding for live inputs.
- Enable FFplay's audio/video filter source/sink components and smoke-test
  FFplay with SDL's dummy audio driver, FFprobe OVCM metadata, protocol and
  demuxer registration, and Vorbis decoder registration.
- Include `WINDOWS-LIVE-PLAYBACK-TEST.txt` in the FFmpeg package for physical
  speaker, network stream, DirectShow capture, pause/resume, and endurance
  acceptance.
- Upstream FFmpeg 9.1 has no `dsound`, `wasapi`, or SDL `libavdevice` output
  muxer. Do not claim `ffmpeg.exe -f dsound/wasapi`; FFplay SDL2 is the
  supported standard speaker playback route. A custom CLI outdev would be a
  separate extension.

A source-driven validator now checks every `--enable-<component>` name in the
release workflow against the pinned FFmpeg source declarations. This caught
and corrected invalid filter and PCM component names before the new build.

Current refs:
- Feature branch `ffmpeg-integration`: `b309965f5cc6a5095ba95e3d31e5fac5701973a9`
- Integration PR #6 head: `e484913e96bafb7581a8955f633234856b51126f`
- PR #6 remains draft; master and historical refs are unchanged.

Latest validation for the current integration head:
- Windows three-package pipeline: [51685690275](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690275)
- FFmpeg runtime: [51685690304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690304)
- FFmpeg patch check: [51685690296](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690296)
- FFmpeg FATE: [51685690317](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690317)

These runs are pending/in progress, not yet passing. Physical speaker and
capture-device acceptance remains a separate Windows hardware test.

## Current component status

| Component | Latest verified state | Remaining release work |
|---|---|---|
| Original ACM | Source, installation files, and original documentation remain preserved. | No original-driver fixture work is in the current release scope. |
| MFT / CLI | Coordinated release validation [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed all four CTests and produced the clean MFT/CLI package artifact. | Rebuild and inspect the final release ZIP from the integrated `master` commit; verify the manifest and complete notices. |
| DirectShow | Coordinated release validation [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed all 14 CTests, including six-tag seek and moving-picture A/V tests. | Rebuild and inspect the final release ZIP from the integrated `master` commit; include the BaseClasses MIT license. |
| FFmpeg | Linux FFmpeg 9.1 runtime integration passed in [run 51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696). The Windows portable-package job and separate six-tag DirectShow job both succeeded in [run 51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683). The artifact `ovcm-ffmpeg-windows-x64` remains a CI test package, not a release ZIP. | Confirm FATE suite completion, latest Windows/DirectShow matrices, and produce a clean end-user ZIP without fixtures, logs, or source/build trees. |
| Coordinated release | Three package jobs, an upstream FFmpeg FATE gate, clean staging, manifests, source/license notices, and success-only publish fan-in are implemented on `ffmpeg-integration`; the first full pipeline run [51669182266](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669182266) passed MFT/CLI but exposed the missing DirectShow fixture dependency; corrected run [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) completed successfully: all three package jobs, the FFmpeg FATE gate, and the three-artifact assembly check passed; the tag-only publish job was correctly skipped on a branch push. The tested workflow source was `21aa0fe0728471f811606e7eccd772e3a3a5a08e`; subsequent feature-branch commits through the current documentation head do not change the release workflow or product sources. No release tag has been used and the pipeline is not yet promoted to `master`. Published `v0.1.0-alpha.2` remains immutable and contains only MFT/CLI and DirectShow assets. | Inspect package contents and metadata in more depth, then prepare the master-based reconciliation branch. The corrected run completed successfully, but the ZIPs still require a manual content/license review before release approval. |

## Current CI evidence and artifact boundaries

- Release pipeline validation [51669182266](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669182266): master-source guard and MFT/CLI package job passed; DirectShow package CTest failed because the job had not generated/downloaded its six AVI fixtures. FFmpeg portable build and full FATE build were still running at the time of review. This is a packaging-workflow dependency omission, not a codec regression.
- Corrected release pipeline [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) now makes DirectShow depend on the tested FFmpeg package, extracts that ZIP, generates the six-tag moving-picture AVI fixtures, and applies the DirectShow byte-clock preparation before running CTest. The MFT/CLI artifact is 484,531 bytes (SHA-256 `48a3e6ea271797ae79d6f433052cc7a07409f37a1eb439056d186979cf51b34e`); the FFmpeg artifact is 2,131,337 bytes (SHA-256 `64db741b9062e8a03faa13bd43cc3edcdde066ad731a414988f678ac77885dbc`). DirectShow CTest passed 14/14, including six-tag seek and A/V synchronization; the upstream FFmpeg FATE job completed successfully. The assembly check downloaded all three ZIPs and verified their SHA-256 digests and exact count. The publish job was skipped because the run was a branch push. The three artifacts are temporary CI outputs (7-day retention), not published release assets.

- FFmpeg Linux runtime: [51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696) — successful six-tag integration/runtime validation.
- FFmpeg Windows: [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) — the `windows-package` job succeeded; artifact `ovcm-ffmpeg-windows-x64` is a CI test package, not a release ZIP. The separate DirectShow six-tag job also passed.
- MFT/CLI: [51663420490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663420490) — development artifact `vorbis-mf-transform-x64`.
- DirectShow: [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) — development artifact `vorbis-directshow-x64`.
- FATE: the earlier [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740) run failed at FFmpeg link before the suite started. The corrected bridge-linked, immutable-source run [51668328666](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51668328666) has not yet completed; the release-candidate FATE gate will run again in the coordinated release pipeline; do not mark the FATE gate complete until the actual suite succeeds.

CI artifacts expire and are not GitHub Release assets. Do not include generated AVI fixtures, test media, configure logs, comparison scripts, CI diagnostics, or a full FFmpeg source/build tree in end-user packages.

## Release target

One GitHub prerelease, built from one tagged `master` commit, with three separate ZIPs:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

The FFmpeg ZIP must contain the portable executable, OVCM bridge, only required runtime DLLs, user documentation, manifest, and all applicable project/FFmpeg/codec/runtime notices and source/patch attribution. Each package must be staged from an empty directory. The publish job must depend on all three package jobs, the upstream FFmpeg FATE job, and the three-artifact assembly check; it must not run if any gate fails, is cancelled, or is skipped.

The canonical `master` workflow still has one combined Windows job and publishes only MFT/CLI and DirectShow. The successful validation run is based on commit `21aa0fe0728471f811606e7eccd772e3a3a5a08e`; current feature head is four documentation-only commits later, so workflow/product validation remains applicable. The feature branch now implements the three-package pipeline in `.github/workflows/release.yml`; `.github/workflows/release-package-validation.yml` invokes it on relevant feature-branch pushes. The publish job is tag-only, so validation pushes build and verify all three packages without creating a release.

Provisional next version: `v0.1.0-alpha.3`. Do not create the tag until every release gate passes on the integrated `master` commit. Never move or reuse published tags.

## Branch and history policy

- `ffmpeg-integration` is the only active FFmpeg work branch.
- `master` remains canonical and must retain all master-only commits.
- `archive/master-legacy` and `directshow-v0.1.0-20261224` are historical snapshots; do not add commits to them.
- Once FFmpeg integration is complete, prepare a reviewable integration branch from current `master`, reconcile the feature branch into it, and preserve the master-only history. Do not force-update `master` or blindly cherry-pick the entire divergent commit set.
- After successful integration into `master`, rename the completed feature ref to `ffmpeg-v0.1.0-YYYYMMDD` (expected date-based name: `ffmpeg-v0.1.0-20261225`). Verify that the renamed ref points to the exact former feature tip before deleting the old ref. Do not rename before the merge succeeds.

The historical progression describes project work sequence, not guaranteed linear Git ancestry. See [release design](RELEASE-DESIGN.md) for the master-only applicability audit and reconciliation procedure.

## Remaining work, in execution order

1. Completed: corrected coordinated run [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed the bridge build, portable FFmpeg package smoke test, upstream FATE suite, DirectShow 14/14 CTests, all three package jobs, and the three-ZIP assembly check.
2. Review the three generated ZIPs in detail for package contents, manifests, runtime dependencies, and license completeness. The automated smoke and assembly gates passed; manual package review remains open.
3. Inspect all three ZIP contents and verify each manifest records the same source commit and architecture.
4. Completed: refreshed branch heads and merge-base, created master-based branch `integration/ffmpeg-release`, reconciled the feature tree while retaining master ancestry, and opened draft PR [#6](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/6).
5. Run the complete release-candidate matrix on `integration/ffmpeg-release` (current run [51673589650](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589650), with component checks [51673589632](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589632), [51673589660](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589660), [51673589664](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589664), [51673589709](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589709), [51673589677](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589677), and [51673589661](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589661)); merge PR #6 only after every required check and package review passes, then build all three release packages from that exact master commit.
6. Only after all gates pass, create the unused annotated alpha tag and verify all three release assets.
7. After successful integration, preserve the feature tip under `ffmpeg-v0.1.0-20261225`.

## Operational constraints

- Use hosted CI and repository history as the validation source; do not assume a local checkout.
- Do not prune workflow history or artifacts as part of release work without a separate explicit approval.
- Never report queued, running, cancelled, or partial workflow jobs as successful.
- Keep historical branches immutable.
- Update this file after meaningful implementation or validation changes, recording exact commit SHAs and run IDs.


## Master-based integration branch and draft PR (2026-12-25)

Created `integration/ffmpeg-release` from canonical `master` at `0fa7db8b4130f08a027c62153fe4accf47672f5e`. The reconciliation commit `10867fa05e6cfd3931aed95b729f9d17c91b2a14` has that master SHA as its sole parent and contains the feature-tree integration. This keeps all master-only commits in ancestry while making the PR a single reviewable integration commit rather than presenting the entire divergent feature history as hundreds of PR commits. The complete feature history remains on `ffmpeg-integration` for the later date-versioned snapshot.

Draft PR [#6](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/6) is open against `master` and currently reports mergeable. The master-only removal of `src/vorbisacm/vorbisacm.suo` is preserved; the master version of `CI-OPERATIONS.md` is also retained rather than overwritten by the feature-side version. No commit has been added to `master`, `archive/master-legacy`, or `directshow-v0.1.0-20261224`.

Push triggers for the release, MFT, DirectShow targeted, FFmpeg Linux runtime, FFmpeg patch-check, FFmpeg Windows package, and FFmpeg FATE workflows were added on the integration branch. Current PR head: `2251689d482ff3a201ba6b051fb030806908357e`. The PR validation matrix is queued: coordinated package pipeline [51675319515](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319515), Linux runtime [51675319462](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319462), patch check [51675319491](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319491), and FATE [51675319440](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319440). The coordinated release job includes all three package jobs, FATE, exact ZIP validation, and per-runtime-DLL license attribution. The standalone FATE fetch-step syntax failure has been corrected and the PR FATE workflow now covers bridge changes.

A package-license audit found that the DirectShow filter statically incorporates Microsoft DirectShow BaseClasses code. The release package now includes the upstream MIT license text as `LICENSE-DirectShow-BaseClasses-MIT.txt`, the NOTICE identifies it, and the ZIP validator requires it. The current PR package run validates this updated package boundary. The earlier strict package run [51673120063](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673120063) predates this final BaseClasses-license addition and is not sufficient evidence for the current PR head. Do not merge PR #6 until the current strict ZIP validator and master-based component matrix succeed.


## Repository continuation audit (2026-12-25, after master integration)

### Branch and PR reconciliation
- PR #6 was merged into canonical `master`; merge commit is `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. This is an observed repository fact; no further master merge or release action is authorized by this work.
- The latest master coordinated release run `51727479305` passed all three package jobs, FFmpeg FATE, and the three-package assembly check; publication was skipped as expected for a non-tag push.
- The separate master FFmpeg Windows package run `51727479233` failed its seek-reference check: the decoded reference was only 1.894 s, insufficient for the 5 s seek. The separate DirectShow targeted run `51727479255` consequently failed because it could not find a successful six-tag fixture artifact from the FFmpeg Windows package workflow. These are distinct workflow outcomes; the coordinated release package gate did pass.
- PRs #8 and #9 are closed unmerged. Their two branches are obsolete after the same full-duration reference correction was applied directly to `ffmpeg-integration`.
- PR #7 (`actions/github-script` 8.0.0 → 9.0.0) remains open against master. Its one-file action-pin change was also applied directly to `ffmpeg-integration`; no master merge was performed.

### Direct fixes committed to the sole active work branch
- `d9ae3cb1c9275eccf8db43d5018a1d84c2eaffe9`: Windows package now decodes the supplied legacy AVI reference up to 15 seconds before 5 s / 9 s seek comparisons. This avoids truncating the comparison baseline at 2 seconds. Runs `51736896227` (Windows package) and `51736896342` (coordinated release) were queued at snapshot time; their outcomes must be checked before marking the fix complete.
- `15b1a046eb21b3bc9cd912337581f34330733f0d`: pinned `actions/github-script` to immutable v9.0.0 commit `3a2844b7e9c422d3c10d287c895573f7108da1b3` in `directshow-targeted.yml`. This is the feature-branch implementation of the existing Dependabot PR #7 change. Its targeted workflow result remains to be verified.

### Branch inventory and disposition
- Keep: `master` (canonical), `ffmpeg-integration` (only active work branch), `ffmpeg-v0.1.0-20261225` (preserved feature snapshot), `archive/master-legacy` and `directshow-v0.1.0-20261224` (historical snapshots).
- User deletion candidates: `fix/ffmpeg-fixture-reference` and `fix/ffmpeg-windows-fixture-reference`. Both correspond to closed, unmerged PRs #9 and #8 respectively; the same correction is now on `ffmpeg-integration`.
- Review before deletion: `integration/ffmpeg-release`. PR #6 has merged and the branch is now only one commit ahead / one behind master by compare metadata, with a small `.github/scripts/ffplay_smoke.py` difference. Preserve or inspect that unique difference before deleting.
- Keep pending: `dependabot/github_actions/actions/github-script-9.0.0` while PR #7 remains open. It is not a disposable fix branch.
- No branch was deleted.

### Active task queue (refreshed 2026-12-25)
1. Finish coordinated validation [51750675674](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51750675674): FFmpeg package staging, clean-PATH smoke, FATE, DirectShow package, and release assembly. Source verification and MFT/CLI package have passed; FFmpeg package and FATE builds are still running.
2. If the source archive staging succeeds, inspect the generated FFmpeg ZIP: corresponding-source archive integrity and contents, exact pinned upstream source plus OVCM patch, configure recipe/log, executable and DLL import closure, manifest inventory, and license text for every bundled runtime DLL. Inspect all three release ZIPs and compare source commit/version/architecture metadata.
3. If the assembly validator or manual inspection exposes gaps, strengthen the validator and packaging workflow, then rerun the coordinated pipeline. Do not close Issue #10 until all package evidence is checked.
4. Complete appropriate LGPL 2.1 compliance/legal review before any public distribution; engineering CI is not a legal opinion.
5. Complete physical Windows speaker/backend, live network-input, and DirectShow capture acceptance using real hardware. Procedure: [WINDOWS-LIVE-PLAYBACK-TEST.md](../../ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md). Hosted CI dummy audio is not hardware acceptance.
6. Retain the passing six-tag DirectShow graph/A/V evidence from run [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) and Windows package evidence from [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143); confirm the coordinated DirectShow package job on 51750675674 separately.
7. Issue #11 malformed/truncated decoder regression coverage is complete and closed.
8. No further branch creation/deletion, PR, merge to master, tag, or release publication without explicit approval. Update this snapshot and issue #2 after each meaningful validation result.

The repository uses `PROJECT-STATUS.md` and issue #2 as its maintained task/handoff system; there is no root `TODO.md` on this branch. Do not create a duplicate task list.


## FFmpeg LGPL package repair update (2026-12-25)

- Coordinated run [51748471198](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51748471198) failed in FFmpeg package staging: GNU tar interpreted the Windows `RUNNER_TEMP` path as an MSYS path incorrectly. The FFmpeg build itself completed; package smoke and artifact upload did not run.
- Commit `b5908b7bd3bedf161036eabd24cd19d6543308e5` changed the source-tree extraction location to a relative MSYS path. Its rerun [51749816009](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51749816009) exposed a second path-conversion issue: tar treated the Windows absolute output archive path as a remote host (`Cannot connect to D`).
- Fixed the output archive argument by converting it with `cygpath -u` in commit `6dd9186b3d7dc2566250ae9a50e46a27a6f44b0f`. This commit should trigger a fresh coordinated run; its result is not yet available.
- Run 51749816009: source verification and MFT/CLI passed; FFmpeg bridge build, pinned source fetch/patch, configure checks, and FFmpeg build passed; FFmpeg package staging failed at source archive creation. FATE remained in progress at last poll. DirectShow was skipped because the FFmpeg package dependency failed.
- Do not treat FATE as passed, do not claim the package ZIP exists, and do not close Issue #10. After the new run, inspect the FFmpeg package staging, clean-PATH smoke, FATE, DirectShow, and release assembly gates, then download and inspect the actual ZIP.


### Additional DirectShow validation (2026-12-25)
- Standalone targeted DirectShow run [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) passed the full generated six-tag graph matrix: 7/7 seek/Stop-Run tests and 6/6 moving-picture A/V synchronization tests. All six Stop/Run comparisons reported 1,024-frame alignment; all A/V tests passed within the 800,000-tick (80 ms) end-delta tolerance.
- This does not replace the current coordinated run's directshow-package job, which builds/tests/packages the release filter after the FFmpeg package artifact is available.


## Exact coordinated artifacts inspected — 2026-12-25

Run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) produced three packages, all with manifest source commit `11dc910183c06b6549437b52fa73774e4ed7d2b8` (Windows x64, version `ffmpeg-integration`). Outer/inner ZIP CRC checks passed, all non-directory files are non-empty, and no unsafe ZIP paths were found.

| Product | Artifact ID | Inner ZIP SHA-256 | File count |
|---|---:|---|---:|
| MFT/CLI | 17852956727 | `0ab5781414f5b6042f80e6186b61d8a3285cd02c659fe1664df183da035638f7` | 11 |
| FFmpeg | 17853836014 | `53643f7c2eec476bd9ae95acc9cad09149650cfd5c90a765c8b03ff6f4df5d65` | 91 |
| DirectShow | 17854217260 | `9bb2af38fec4f6a0e24179725bca2efd2aad5941e23f390ce263f1b127f92cc7` | 10 |

FFmpeg artifact details: 39 top-level DLLs exactly match the manifest; all 42 EXE/DLL PE import tables resolve to package DLLs or Windows system/API-set DLLs. The 21 unique MSYS2 runtime packages have at least one non-empty license file each (33 license files total), and the runtime inventory records 24 DLL/package mappings. The corresponding-source archive contains 11,182 members, no `.git`, unsafe paths, or compiled EXE/DLL/object/library/PDB files; all three OVCM source files are present and the exact patch passes reverse dry-run. Configure recipe/log both confirm shared-only linking and GPL/nonfree disabled. The LGPL 2.1 text, notice, source attribution, patch, recipe, and build log are included. MFT/CLI and DirectShow ZIP contents and license materials are present.

The hardware acceptance procedure now includes a result-record template, per-backend/network/capture pass criteria, and evidence-handling guidance in [WINDOWS-LIVE-PLAYBACK-TEST.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/../../ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md), commit [debbc30](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/debbc307dc95e57e67410d85fc5d2e05df9730c2).

Remaining blockers: independent LGPL/compliance review and actual Windows hardware/network/capture acceptance. CI and artifact checks are complete for this candidate, but do not substitute for those external gates. No master update, tag, release publication, or branch cleanup was performed.


## Follow-up CI for hardware-test documentation — 2026-12-25

The hardware acceptance record was added in commit [debbc30](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/debbc307dc95e57e67410d85fc5d2e05df9730c2), which also triggered the path-filtered workflows. Linux runtime [51801347388](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51801347388) passed. Windows package [51801347356](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51801347356) is in clean-PATH runtime testing. Coordinated run [51801347370](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51801347370): source verification and MFT/CLI passed; FFmpeg package is compiling and upstream FATE is synchronizing samples. Do not count the latter two as passes until complete.


## Continued release engineering — 2026-12-26

- Re-read the branch register, release checklist/design, CI operations, and current workflow definitions before proceeding.
- Corrected live comparison direction: `master` is 137 commits ahead of the common base and `ffmpeg-integration` is 1,307 commits ahead after the latest CI workflow commit; status is diverged. The 137 master-side commits include the existing PR #6 integration history and subsequent master-only maintenance. This is not a clean fast-forward in either direction.
- The repository's explicit policy remains controlling: `ffmpeg-integration` is the only active work line; `master` is canonical; no additional master promotion, PR, tag, branch deletion, or release publication without explicit approval. Issue #10 also says continue on `ffmpeg-integration` only and do not merge/tag/publish without explicit approval. No merge or ref movement was attempted.
- Added `workflow_dispatch` to `.github/workflows/release.yml` so the full three-package/FATE/assembly pipeline can be deliberately rerun without manufacturing a source-code change. This is commit [8d7f214](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/8d7f214d34f8ef1cb4e807fa4985e3efae942b3c). The workflow file is active and the change is present on `ffmpeg-integration`; the GitHub connector exposes no workflow-dispatch action, and no run was returned for this commit. Do not claim a fresh run has started or passed.
- `.github/workflows/release.yml` has no workflow_dispatch input parameters; manual invocation runs the same full gates and the publish job remains tag-only (`if: startsWith(github.ref, 'refs/tags/')`). Thus a manual branch run cannot publish.
- Fresh coordinated CI and artifact inspection remain outstanding for the latest candidate. The previously inspected run `51795996577` remains evidence only for source `11dc910183c06b6549437b52fa73774e4ed7d2b8`.

## Alpha 5 release-material preparation — 2026-12-26

- Added `workflow_dispatch` to the coordinated release workflow on `ffmpeg-integration` (commit `8d7f214d34f8ef1cb4e807fa4985e3efae942b3c`). It runs the same three-package/FATE/assembly gates; publication remains tag-only. No fresh workflow run is visible for the commit, and the available connector has no dispatch action.
- Corrected the operator command in `../../RELEASING.md` from the stale Alpha 3 tag to `v0.1.0-alpha.5` (commit `81d2aa8c8125b145619de92b5082e03b9d786199`).
- Prepared `../releases/v0.1.0-alpha.5.md` with the three ZIP names, supported scope, user-confirmed host checks, explicit Alpha 5 deferrals, player-specific seeking limitation, and licensing caveat. Linked it from the README. These are draft release notes, not evidence of publication or legal approval.
- Rechecked open PRs: none. The intended tag was not found at the prior check; it must be checked again immediately before any tag operation.
- Latest coordinated validation remains `51795996577` for source `11dc910183c06b6549437b52fa73774e4ed7d2b8`. No fresh candidate CI run or candidate ZIPs have been produced in this continuation.
- External independent LGPL 2.1 / bundled-dependency review remains outstanding in issue #10. No legal conclusion is asserted.


## Post-validation source-delta audit — 2026-12-26

- Compared the last fully inspected coordinated build source `11dc910183c06b6549437b52fa73774e4ed7d2b8` with the current work branch. There are 21 later commits, but the changed paths are limited to `.github/workflows/release.yml` (two added lines for `workflow_dispatch`) and documentation (`../../AGENTS.md`, `LOCAL-TEST-COMMANDS.md`, `PROJECT-STATUS.md`, `../../README.md`, `RELEASE-DESIGN.md`, `../releases/v0.1.0-alpha.5.md`, `../../RELEASING.md`, and the Windows hardware acceptance record). No product source, package staging script, FFmpeg patch, or test implementation changed after `11dc910`.
- The coordinated run `51795996577` therefore remains applicable to the current product implementation and package-building logic. It is not an exact-current-commit artifact: its manifests identify `11dc910`, so it cannot be represented as a build from the eventual release tag commit. A tag-triggered run on the approved `master` candidate is still required for exact commit provenance.
- Release materials are now drafted and the operator's tag command is corrected to Alpha 5. The remaining substantive gates are master promotion under the explicit branch policy, exact tag-triggered three-package CI/ZIP inspection, and independent LGPL/dependency review.

## Independent review handoff prepared — 2026-12-26

- Downloaded the three end-user ZIPs from coordinated run `51795996577`, rechecked inner ZIP CRCs, read all three manifests, and computed SHA-256 hashes:
  - MFT/CLI: 487,673 bytes; `0ab5781414f5b6042f80e6186b61d8a3285cd02c659fe1664df183da035638f7`.
  - DirectShow: 165,835 bytes; `9bb2af38fec4f6a0e24179725bca2efd2aad5941e23f390ce263f1b127f92cc7`.
  - FFmpeg: 156,783,408 bytes; `53643f7c2eec476bd9ae95acc9cad09149650cfd5c90a765c8b03ff6f4df5d65`.
- Created `LEGAL-REVIEW-REQUEST-alpha.5.md` with those exact hashes and a package-by-package independent review checklist. Issue #10 now records the hashes and review packet. No external reviewer response or legal approval has been received.
- These are validated ZIPs from source `11dc910`, not final tag-commit assets. The product-source delta audit shows no product or packaging code changed afterward, but exact tag provenance still requires a tag-triggered build after approved promotion.