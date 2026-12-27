Historical body of integration tracker issue #2, preserved before replacing its append-only status diary with a concise tracker. The GitHub issue comments and event history remain the discussion record.

---

## Branch and validation handoff — 2026-12-26

- Active development branch renamed in workflow to `development`; `master` is release-only. `ffmpeg-v0.1.1-20261226` remains the release snapshot. The legacy `ffmpeg-integration` ref is retained at the same code commit pending deletion capability; no work should be committed there.
- `development` now points to documentation commit `1996b064c548aa91867c19ef6a7cb4b838de1f11`, which records the branch policy and task queue. Its parent code tree is `2b9d85b9fb350f6175425e67de009e53e57f035e`, matching `master` and `ffmpeg-v0.1.1-20261226`.
- Coordinated validation run [51810163145](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51810163145): source guard and MFT/CLI package passed; FFmpeg package and FATE were still running at last check.
- DirectShow run [51810163154](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51810163154), standalone FATE [51810163157](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51810163157), and Windows package [51810163202](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51810163202) were still running at last check.
- Next execution: poll these runs to completion, inspect any failure and fix it on `development`; after green, rebuild and inspect all three packages from the exact release candidate. Independent legal review remains blocked in #10.

---

## Latest coordinated validation completed — 2026-12-25

- Windows test package [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) passed, including the six-tag Windows persistent-context seek and DirectShow graph suite.
- Separate DirectShow validation [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228) passed.
- Coordinated release validation [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) passed source verification, MFT/CLI package, FFmpeg package, upstream FATE, DirectShow package, and exact three-artifact assembly. The publish job was skipped because this was a branch push.
- Artifacts: MFT/CLI `17852956727`, FFmpeg `17853836014`, DirectShow `17854217260`.
- Remaining blockers are not CI seek/package failures: independent LGPL review in #10 and physical Windows playback/network/capture acceptance. Do not tag or publish.

---

## Windows test staging fix verified — 2026-12-25

Windows package run [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) passed. The test artifact's MSYS2 runtime inventory is now populated for all six bundled runtime DLLs, with six owning packages and nine non-empty license texts. Its corresponding-source archive is clean (11,182 members, no .git, no traversal, no compiled outputs), contains the OVCM decoder/encoder/bridge header, and passes reverse patch validation. Portable clean-PATH tests passed. The standalone DirectShow and coordinated product/FATE/assembly reruns remain active.

---

## Windows test staging cleanup and fresh package validation — 2026-12-25

- Commit [11dc910](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/11dc910183c06b6549437b52fa73774e4ed7d2b8) fixes the Windows test package's empty MSYS2 license inventory by resolving DLL ownership from /ucrt64/bin/<DLL>, requiring non-empty license texts, and recording libidn2 license alternatives. It also creates a clean patched corresponding-source archive instead of including post-build binaries and objects.
- Fresh validation is running: Windows package [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218), targeted DirectShow [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228), coordinated release [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577). The prior full coordinated package/FATE/assembly run [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) passed, and #12/#14 are closed.

---

## FFmpeg WAV seek issue accepted — 2026-12-25

Issue [#12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12) is now closed as completed. Linux and Windows x64 both passed all six tags and 24 persistent-context 9→1→5→1 PCM comparisons with MAE 0.00; Windows DirectShow graph tests passed 14/14, including A/V sync. The apparent early PCM mismatch was a test comparator bug (32-frame candidate skipping), fixed in [adf205d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/adf205d609da527e797f32b5f8bbb7eaa6f41f8b), with no tolerance relaxation.

The coordinated release run [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) has passed source verification, FFmpeg package, MFT/CLI package and upstream FATE. The separate DirectShow package job and final three-package assembly are still running. #10 legal review and #14 final package/assembly gates remain open.

---

## Cross-platform persistent-context seek acceptance — 2026-12-25

- Linux [51792013146](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013146) passed all six tags for the same-context 9→1→5→1 sequence; 24/24 comparisons reported MAE 0.00. The six-tag WAV/Wave64/AVI, output-side seek, 22.05 kHz mono/high-rate and pipe matrix passed.
- Windows x64 [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173) passed the portable package build and clean-PATH runtime tests; 24/24 same-context comparisons reported MAE 0.00, and the full seek/rate/pipe matrix passed. DirectShow six-tag graph validation is still running.
- Coordinated package/FATE [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) remains in progress; source verification and MFT/CLI passed, FFmpeg product package and upstream FATE are building/testing.
- The early failures were comparator false positives: the PCM diagnostic artifact showed an exact reference window that the original 32-frame candidate increment skipped. Commit [adf205d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/adf205d609da527e797f32b5f8bbb7eaa6f41f8b) fixes the scan without changing tolerances.

---

## Corrected comparator Linux acceptance — 2026-12-25

Linux runtime [51792013146](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013146) passed the full six-tag suite. The persistent same-context 9→1→5→1 sequence produced MAE 0.00 for all 24 seeks; the run also passed WAV/Wave64/AVI input seeks, output-side seeks, 22.05 kHz mono/high-rate checks, and non-seekable pipes. Windows package [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173) and coordinated product/FATE [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) remain active. Keep #12 open until Windows passes and coordinated validation finishes.

---

## Comparator root cause and corrected reruns — 2026-12-25

- PCM artifacts from Linux [51791658329](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51791658329) prove the decoded seek output contains an exact 0.5-second reference window at offset 26,974 frames (MAE 0, MSE 0). The C harness's 32-frame coarse candidate increment skipped that offset and selected a false local minimum (MAE 466.55). This was a comparator defect, not a codec/seek PCM defect.
- Commit [adf205d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/adf205d609da527e797f32b5f8bbb7eaa6f41f8b) scans every candidate frame and then refines at full sample density; the error threshold remains unchanged. The WAV diagnostics and run evidence are recorded in #12 and PROJECT-STATUS.md.
- Corrected validation is running: Linux [51792013146](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013146), Windows package [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173), coordinated product/FATE [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140). At last poll, Linux was building FFmpeg CLI, Windows was setting up MSYS2, and the coordinated FATE/product jobs were active. No corrected-comparator pass is claimed yet.

---

## Latest lifecycle correction — 2026-12-25

- The widened one-second PCM comparison still failed on Linux [51790822510](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51790822510) and the separate-reference harness still failed on Linux [51791126976](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51791126976), both at mean absolute error 466.55 and alignment 19,935 frames.
- Inspection of FFmpeg 9.1 CLI flow showed input-side seeking happens before decoder packet processing. The harness was flushing a freshly opened, unused decoder before its first seek; commit [938cb26](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/938cb264c600757bc6452f907dca7b5714561d35) skips only that unnecessary first flush and retains flush/reuse for subsequent seeks.
- Current lifecycle-corrected validation: Linux [51791386834](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51791386834), Windows [51791386891](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51791386891), coordinated product/FATE [51791387055](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51791387055). At last poll, Linux was building FFmpeg CLI, Windows was initializing its build environment, and the coordinated package/FATE jobs were starting. No result is claimed yet.
- The corresponding-source archive policy discrepancy in RELEASE-DESIGN.md is fixed by [3cceed3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/3cceed3d77235b91474157ce64f67924e2d8c76d). Independent LGPL review remains open in #10.

---

## Current continuation — 2026-12-25 (persistent-context seek follow-up)

- Active work remains on `ffmpeg-integration`; no new branch/PR, master merge, tag, or release publication.
- Added `ffmpeg/tests/seek_in_process.c` to exercise repeated non-monotonic 9 → 1 → 5 → 1 second seeks using one persistent `AVFormatContext` and `AVCodecContext`, after establishing a sequential PCM baseline. Wired into Linux and Windows six-tag WAV regression workflows.
- First same-context test run failed on both platforms at the first 9-second seek despite successful harness compilation, codec registration, and CLI seek checks. Linux [51789572985](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51789572985) and Windows [51789623972](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51789623972) reported mean absolute error 497.02 and best candidate alignment 10,514 frames. This remains an open product regression; do not close #12.
- Widened the diagnostic PCM alignment scan from 250 ms to 1 second without changing the 200-sample error threshold. Commits [d6d1147](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/d6d1147f2849a94dc9359256cecd0aaeb6ed7cb1) and [2c30d14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/2c30d1460f779b149c6f0757c152984bf256fd10). New runs: Linux [51790822510](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51790822510), Windows [51790822546](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51790822546), coordinated product/FATE/package pipeline [51790822490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51790822490). At last poll, Linux was compiling FFmpeg, Windows was setting up MSYS2, coordinated MFT/CLI passed and FFmpeg/FATE were building/synchronizing. These are pending, not passes.
- Previous coordinated run [51789623874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51789623874) was superseded/cancelled before FFmpeg package and FATE completed; source guard and MFT/CLI passed only.
- Reconciled the release-design source archive wording in [3cceed3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/3cceed3d77235b91474157ce64f67924e2d8c76d): the FFmpeg end-user package intentionally includes the exact patched corresponding source archive. Legal review in #10 remains mandatory.
- Updated [PROJECT-STATUS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/PROJECT-STATUS.md) and #12 with the measured failure and rerun IDs.
- Remaining: diagnose the same-context PCM mismatch, get Linux and Windows six-tag harness passes; finish coordinated FFmpeg product package/FATE/DirectShow/assembly; then inspect resulting ZIPs. Keep #10 legal review and real Windows hardware acceptance open. Do not merge/tag/publish.

---

## Current continuation — 2026-12-25 19:45 JST

- Active branch remains `ffmpeg-integration`. No new branch/PR, merge, tag, or release publication has been performed.
- Issue [#12 WAV seeking](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12): root cause confirmed. Mode 2's first PCM frame was already PCM-relative, but the adapter subtracted the Ogg granule origin a second time, assigning PTS -576. FFmpeg input-side `-ss 0` then trimmed those first samples. Commits [aa852705fc96c9c03f573a886cd73a1dd836dd05](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/aa852705fc96c9c03f573a886cd73a1dd836dd05) and [7db18f76b647a372e569a9647d2b954eee91f494](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/7db18f76b647a372e569a9647d2b954eee91f494) remove that duplicate origin adjustment.
- Clean Linux runtime [51771855761](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51771855761) passed the six-tag WAV/Wave64 seek matrix, seek-zero/near-zero/1s/5s/9s, repeated/backward seeks, output-side seeks, 22.05 kHz mono/high-rate and pipe tests. PCM comparisons were `mean_abs_error=0.00`, `shift=0 frames`.
- Windows package run [51769781975](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51769781975) passed all six tags for WAV seek-zero/near-zero/1s/5s/9s and Wave64; each WAV comparison was `mean_abs_error=0.00`, `shift=0 frames`. Coverage review found Windows still lacked repeated/backward and output-side WAV seeks, so commit [c909b2cf047994162e7a4bb1f0c9016a69a14faa](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/c909b2cf047994162e7a4bb1f0c9016a69a14faa) adds the 9/1/5/1 input-seek sequence and 1/5/9 output-side sequence for all six tags. New Windows package [51772453722](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772453722) is running.
- Issue [#13 WAV stream copy](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) is closed. Linux and Windows x64 verified all six tags with both `-c copy` and explicit `-c:a copy -tag:a`, byte-identical compressed Ogg page data and decoded PCM.
- Issue [#14 FFmpeg feature preservation](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14) remains open pending current full product validation. The distributable FFmpeg build uses upstream configure defaults, adds OVCM, and excludes GPL/nonfree components for the LGPL distribution policy. Minimal `--disable-everything` configurations are test-only. Commit [e56862958645ce2b9c4e5f682aed550d42f2d78d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/e56862958645ce2b9c4e5f682aed550d42f2d78d) adds a release preflight guard against unexpected product feature-disabling flags. Its preflight passed in run 51771973660; that run was later superseded when Windows seek coverage expanded.
- Current coordinated full-default product/FATE/package validation is [51772453723](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772453723). Source verification passed; MFT/CLI and FATE are in progress and the FFmpeg product package is queued/building. Windows package plus expanded seek matrix is [51772453722](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772453722).
- Clean Linux stream-copy regression [51771855766](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51771855766) passed; patch check [51771855815](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51771855815) passed.
- Issue [#10 LGPL source/relink engineering evidence](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10) remains open for legal/compliance review before public release. No legal conclusion is asserted.
- Canonical detailed status: [PROJECT-STATUS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/PROJECT-STATUS.md).

### Current next actions
1. Finish Windows six-tag WAV seek matrix including repeated/backward and output-side seeks; then verify the integrated DirectShow job.
2. Finish coordinated full-default product build, package feature smoke checks, upstream FATE, DirectShow, release assembly and package verification.
3. Close Issues #12 and #14 only after the relevant clean CI evidence is green.
4. Keep Issue #10 open for external legal/compliance review.
5. No merge, tag, or publication without explicit user approval.

---

## Historical verified continuation — 2026-12-25 (earlier baseline)

Coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) passed every required validation job: source guard, FFmpeg shared-DLL package, MFT/CLI package, upstream FFmpeg FATE, DirectShow package, and three-package release assembly. The publish job was skipped because this was a branch push; no tag or release was created.

All three artifacts were downloaded and inspected. Outer and inner ZIP integrity checks passed. Their manifests agree on source commit `fb268cd0dc24bb747adfd392323ffc5aa4e3593a`, Windows x64, and `ffmpeg-integration` version. FFmpeg manifest identifies n9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`, shared linkage, and FFmpeg DLLs. Its ZIP contains 57 entries, including the source archive, OVCM patch, configure recipe/log, LGPL and FFmpeg licensing materials, runtime DLL license inventory, and executable/shared-library payload. Source tar integrity and path-safety checks passed; reverse dry-run of the patch against the packaged source passed for all 12 patched files. Source archive SHA-256: `8046b3384c72b6b8c67332ef878d4c729807e9527f3615375b7ea706fd9c1d06`; patch SHA-256: `4c0d89afed64b91b773e3afa52f86038b53d1120557479c61c7caf814a034735`.

PE import-table inspection covered all 24 FFmpeg package EXE/DLL files. Every non-system dependency is shipped; remaining imports are Windows system DLLs/API sets. Bundled runtime license texts and package inventory are present. This materially advances the engineering evidence for a shared-library source/relink route, but does not establish legal compliance by itself.

The configure log's recorded command and FFMPEG_CONFIGURATION were compared against the packaged configure recipe and release workflow: all functional configure flags match; the only difference is the intentionally substituted bridge-build absolute path. PE import-table review found every non-Windows dependency present. The FFmpeg package, DirectShow package, and MFT/CLI package ZIPs are available as run artifacts for seven days from 2026-12-25. No merge, tag, or publication was performed.

## Branch lifecycle policy (added 2026-12-25)

Branch operations are now governed by [AGENTS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/AGENTS.md) and the canonical [BRANCH-REGISTER.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/BRANCH-REGISTER.md). Before creating any branch, record its purpose, base SHA, scope, acceptance criteria, successor, disposition and deletion trigger. Before deleting, record exact HEAD SHA, handoff target, preservation/no-dependency evidence and explicit approval; after deletion, verify absence and record the result. Current inventory contains five branches: master, ffmpeg-integration, ffmpeg-v0.1.0-20261225, archive/master-legacy, and directshow-v0.1.0-20261224. Three old cleanup candidates are absent-unverified; no attribution is made. The merged Dependabot branch is also absent after PR #7 merge; deletion actor/mechanism is not attributed.

## Current snapshot — 2026-12-25 (authoritative)

- PR #6 is merged into canonical `master` at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. PR #7 (actions/github-script v9.0.0) is now also merged at `19cf891aacf5a7e7738c40f4c314fdefbad493cf` after all coordinated PR checks passed in run [51727582055](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727582055). Repository PR search currently shows no open PRs (#6/#7 merged; #8/#9 closed unmerged). No further master merge, tag, or release without explicit user approval.
- Active work remains directly on `ffmpeg-integration`; no new fix branches or PRs were created.
- Applied Windows legacy-fixture reference decode limit `-t 15` directly in commit `d9ae3cb1c9275eccf8db43d5018a1d84c2eaffe9`. Run [51736896227](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736896227) passed the legacy 5s/9s seek comparisons but the 3-minute Windows test step timed out during the later six-tag matrix at 0x6770 AVI seek 1s. All six DirectShow fixtures were nevertheless uploaded as artifact [17829746594](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736896227/artifacts/17829746594).
- Applied `actions/github-script` v9.0.0, pinned to `3a2844b7e9c422d3c10d287c895573f7108da1b3`, directly on `ffmpeg-integration` in commit `15b1a046eb21b3bc9cd912337581f34330733f0d`. DirectShow run [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) successfully discovered/downloaded/validated all six fixtures and built the filter; the graph/A/V matrix is still running. Existing PR #7 remains open against master and has not been merged.
- Coordinated run [51736911496](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911496) passed FFmpeg and MFT/CLI package jobs, but the remaining jobs were cancelled when the timeout update triggered a fresh run. Replacement coordinated run [51738671089](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671089) is in progress.
- Master coordinated run [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all package jobs, FATE, and assembly. Manual ZIP inspection found a release blocker: FFmpeg appears statically linked, while the package has no relinkable object files or explicit written source offer. Track this in [issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10).
- Additional decoder robustness work is tracked in [issue #11](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/11).
- User deletion candidates: `fix/ffmpeg-fixture-reference`, `fix/ffmpeg-windows-fixture-reference`, and `integration/ffmpeg-release`. PRs #8/#9 are closed unmerged; #6 is merged and the integration branch is obsolete. No branches were deleted. Keep `master`, `ffmpeg-integration`, frozen `ffmpeg-v0.1.0-20261225`, `archive/master-legacy`, `directshow-v0.1.0-20261224`, and the Dependabot branch while PR #7 remains open.

### Current next actions
1. Verify Windows rerun [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143) completes the full six-tag matrix with the new 10-minute budget.
2. Confirm the full DirectShow matrix in run 51736911843 and the DirectShow package job in run 51736911496.
3. Confirm the upstream FATE suite in run 51736911496.
4. Resolve LGPL source/relink compliance in issue #10 before any public release.
5. Expand malformed/truncated decoder coverage in issue #11.
6. Complete physical Windows speaker, network-input, and DirectShow capture acceptance.
7. Keep PR #7 pending until explicit approval for any master update.

Current detailed status: [PROJECT-STATUS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/PROJECT-STATUS.md).

---

## Integration tracker

Current repository-wide status and priorities: [PROJECT-STATUS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/PROJECT-STATUS.md). Working rules: [AGENTS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/AGENTS.md).

## Scope
- FFmpeg 9.1 OVCM six-tag encoder/decoder integration, portable Windows packaging, Linux runtime, MFT and DirectShow compatibility.
- Preserve original ACM implementation. DirectShow segment-stop investigation #3 is resolved and closed.
- Security/CI hardening: Dependabot weekly Actions updates, SECURITY.md private-reporting guidance, Node 24-compatible Action versions and least-privilege workflow permissions. Default CodeQL setup is already enabled; a conflicting custom workflow was removed.

## Verified baselines
- [Linux #326](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672): six-tag WAV/Wave64/AVI round-trip and seek matrix, near-start, mono and pipe checks passed.
- [Windows #208](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038): portable package and runtime matrix passed; DirectShow 8/8 at that time, with generated segment-stop diagnostic only.
- [Patch check #263](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51591598059): patch idempotency, adapter compilation, registration and six tags passed.
- [Linux #334](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51591598065): AVI header checks passed.
- [CI operations](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/ffmpeg/CI-OPERATIONS.md): workflow consolidation and retention policy. Live inventory at latest check: 117 unexpired artifacts / 757,735,126 bytes total; feature branch 89 / 739,863,893 bytes, master 28 / 17,871,233 bytes. Latest hosted dry-run 51642048252 selected 20 artifact and 1,186 workflow-run candidates; no deletion performed.

## Latest verified state (2026-12-25)

- [Integrated Windows package + DirectShow](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681): both jobs passed, all 14 CTests passed. Seven seek/Stop-Run/segment-stop tests passed; six moving-picture A/V cases observed 300 changing playback frames and 126 changing segment-stop frames per tag, zero A/V start delta, and maximum segment-stop end delta 64.31 ms against 80 ms tolerance. All segment-stop PCM outputs matched the full-decode baseline prefix byte-for-byte. [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) is closed.
- [Targeted DirectShow rerun](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51639423907): passed.
- [FFmpeg patch check](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641551204): passed after adding least-privilege token permissions. [Linux runtime](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641556832) is still running at the latest check.
- Security/quality baseline added: .github/workflows/codeql.yml (CodeQL v4 C/C++ source-only analysis), .github/dependabot.yml (weekly GitHub Actions updates), and SECURITY.md (private vulnerability reporting guidance). Initial advanced CodeQL scan [51641575951](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641575951) failed because default setup is already enabled. The conflicting custom workflow was removed; an old-commit run [51641898061](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641898061) is still in progress. Rely on the repository's existing default CodeQL setup. Security alert API endpoints are unavailable through the current connector, so Code Scanning/Dependabot/secret-scanning alert counts and repository Security settings remain unverified.
- Live Actions inventory: 117 unexpired artifacts / 757,735,126 bytes total (feature branch 89 / 739,863,893 bytes; master 28 / 17,871,233 bytes); 1,338 feature-branch runs. No workflow runs or artifacts were deleted.

## Historical verified state (2026-12-24)
- DirectShow run #16 (51609489568) failed 5/8 CTests.
- DirectShow run #18 (51610822346) completed 5/8 CTests. Tag 674f failed segment-stop PCM; tags 6770/6771 failed Stop/Run alignment by 2,048 frames.
- Segment-stop-only run 51612455584 passed 6/7; only tag 674f under-delivered PCM. nBlockAlign-only run 51612636862 failed all six generated tags with zero PCM and inflated duration. Canonical nBlockAlign=0 video-bearing AVI passed header checks but exposed no OVCM audio pin in DirectShow (run 51613508087). Instrumented trace 51614029474 found Stop/Run NewSegment(start=0.48s) near the last PCM end. Runs 51614896312, 51615486815 and 51617039423 isolated AVI Splitter replaying Ogg pages 24 and 25 while stream state was already at page25; page26 is the first new page. Run 51617599945 showed that skipping those pages left a 2,048-frame gap. Run 51618707975 then passed tag 6771 Stop/Run using `reset_for_seek(false)` with independent granule rebasing. The complete six-tag plus legacy matrix in run 51619557388 passed 6/7; only tag 0x674f segment-stop under-delivered. The AVIIF_NOTIME experiment failed to change Splitter timestamps (51621564228). Focused 0x674f segment-stop then passed twice after duplicate Mode-1 header chunks were removed from the diagnostic AVI index (51624014628, 51624062180). Full legacy plus six-tag seek/Stop-Run/segment-stop matrix passed 7/7 in 51624316012. The full Windows workflow now prepares only downloaded DirectShow fixture copies (commit 11e05c4); integration run 51625854283 is pending. Byte-for-byte segment-stop PCM prefix comparison against the full-decode baseline passed for legacy plus all six tags in 51626111759. The full Windows workflow fixture-preparation integration passed in 51625854283 (both package and DirectShow jobs). The focused 0x674f full-playback A/V timing passed in 51628049178 (38.08 ms end delta within 79.72 ms tolerance). Its segment-stop video capture had accumulated samples across earlier graph segments, so that segment result is preliminary. Per-segment resets are being validated in 51628567050; the six-tag A/V sync matrix is queued in 51629781486. Details: [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3).
- Live artifact inventory: 105 unexpired / 663,638,777 bytes total (feature branch 77 / 645,767,544 bytes; master 28 / 17,871,233 bytes). No artifacts or workflow runs were deleted.
- Combined hosted retention audit #7 (51614336845) succeeded: 1,279 branch runs at snapshot cutoff, 1,278 completed, 1 active, 33 pinned, 1,143 run-history candidates; artifact audit found 45 feature artifacts, 20 protected and 4 candidates (~0.16 MiB). Master was untouched. No runs or artifacts were deleted; explicit approval is required.

## Current open acceptance criteria

- [x] Integrate the coordinated pipeline into master via PR #6 (commit `0b477e03ceb5d6e000172b4ded9e1c564f374a99`).
- [x] Close redundant PRs #8/#9 without merging; implement their reference correction directly on `ffmpeg-integration`.
- [x] Upgrade the active branch's only `actions/github-script` use to v9.0.0 and verify the fixture-discovery step executes.
- [x] Increase the Windows package matrix step timeout from 3 to 10 minutes in commit `9a3a389e3f4d70b176d880ffb12d980d720f1781`; Windows package run [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143) passed build, package assembly, clean-PATH smoke, and artifact upload. Its dependent DirectShow job was cancelled; the standalone six-tag DirectShow graph/A/V matrix passed separately in run 51736911843.
- [x] Confirm the standalone six-tag DirectShow graph/A/V matrix: run [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) passed 7/7 seek/Stop-Run graph tests and 6/6 A/V sync tests. The coordinated DirectShow package job remains pending on the current FFmpeg package run.
- [x] Confirm the current upstream FFmpeg FATE suite: coordinated run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) completed successfully.
- [ ] Resolve FFmpeg LGPL 2.1 source/relink compliance before release ([issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)).
- [x] Expand malformed/truncated decoder regression coverage; Linux and Windows bridge CTest passed for all six tags ([issue #11](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/11), closed).
- [ ] Complete physical Windows speaker, network-input, and DirectShow capture acceptance. The reproducible hardware checklist and result-record template are in [WINDOWS-LIVE-PLAYBACK-TEST.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md); hosted CI cannot satisfy this gate.
- [x] Download, unpack, and inspect all three exact artifacts from coordinated run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577). CRC/path/manifest/file checks, 39-DLL inventory, all 42 PE import tables, 21 MSYS2 package license folders, and the 11,182-member patched FFmpeg source archive passed; detailed hashes/evidence are in #10 and PROJECT-STATUS.md. Independent legal review and physical hardware acceptance remain open; no tag or publication is authorized.
- [x] Merge Dependabot PR #7 after all coordinated PR checks passed; merge commit `19cf891aacf5a7e7738c40f4c314fdefbad493cf`.
## Evidence
Detailed historical runs and fixes: [integration log](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/ffmpeg/INTEGRATION-STATUS.md). Do not infer success from queued or cancelled runs. Update the project snapshot after meaningful changes; preserve linked run evidence.

## Latest continuation update (2026-12-25)

- Final Stop/Run resume validation: Windows package + integrated DirectShow [51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675) passed both jobs and all 14 DirectShow CTests; independent targeted matrix [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) passed 13/13. Stop/Run alignment stayed at 1,024 frames for all six generated tags; moving-picture A/V segment-stop deltas remained within 80 ms. Issue #4 is closed.

- UCRT64 integrated run [51644067149](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51644067149): package job passed, DirectShow failed only 6770 Stop/Run alignment by 2,048 frames; all six A/V tests passed. Regression and attempted overlap-preserving resume fix tracked in [issue #4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4).
- Code Scanning alert API exists and requires `Code scanning alerts: read`; the current connector rejects the endpoint as unsupported before reaching GitHub. This is a connector limitation, not a confirmed permission denial. Use [Security → Code scanning](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/security/code-scanning) to inspect actual alerts. Default master CodeQL scan [51622269084](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51622269084) passed both analyses and uploaded SARIF; zero check annotations do not prove zero alerts.


- [x] Pinned all external GitHub Actions used by the repository to full verified commit SHAs, retaining version comments. See [CI operations](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/ffmpeg-integration/ffmpeg/CI-OPERATIONS.md). Validation runs [51650125246](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650125246), [51650133351](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650133351), and [51650140720](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650140720) are pending/queued.


GitHub's Default setup scans pushes to the default branch and protected branches, and PRs targeting those branches; it does not scan every arbitrary feature branch on each push. Since `master` is the default branch and branch protection for `ffmpeg-integration` is not readable through the connector, feature-branch push coverage remains unverified. A PR targeting master is covered by the default setup. See [GitHub's setup coverage rules](https://docs.github.com/en/code-security/concepts/code-scanning/setup-types).


Branch-coverage clarification: GitHub Default setup scans the default branch and protected branches on push, plus PRs targeting those branches. The repository default branch is `master`. A direct request for `GET /branches/ffmpeg-integration/protection` returned 403 `Resource not accessible by integration`, so this connector cannot determine whether the feature branch is protected. The Code Scanning alerts endpoint is a separate connector limitation (unsupported URL), not that 403.


## Active continuation — FFmpeg LGPL packaging (2026-12-25)

- Current code branch: `ffmpeg-integration`; no branch/PR/merge/tag/release operation is being performed.
- Fixed the second MSYS tar path failure in commit `6dd9186b3d7dc2566250ae9a50e46a27a6f44b0f`: convert the source archive output path with `cygpath -u`. The prior run [51749816009](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51749816009) failed at archive creation after the FFmpeg compile had passed.
- Coordinated run [51750675674](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51750675674) was cancelled/superseded when the README correction matched the release workflow's ffmpeg/** path filter. Before cancellation, source verification and MFT/CLI package passed; FFmpeg bridge/source/configure/SDL checks passed, but the FFmpeg compile step was cancelled before completion. Replacement run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) is now running: source verification and MFT/CLI package passed (artifact uploaded); FATE bridge build/source fetch/configure passed and full FFmpeg build is in progress; Windows FFmpeg job is still in MSYS2 setup. DirectShow package depends on FFmpeg package and has not started. No further workflow-triggering paths will be edited while it runs.
- Immediate queue: (1) let 51750675674 finish; (2) if FFmpeg staging passes, verify clean-PATH smoke, FATE, DirectShow CTests and three-package assembly; (3) download and inspect all ZIPs, with particular attention to FFmpeg source archive, shared DLL imports, configure evidence and every runtime license; (4) fix any new failures and rerun; (5) only then update Issue #10 acceptance.
- Other open work: physical Windows speaker/backend, live network input, and DirectShow capture acceptance documented in `ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md`. This requires an actual Windows machine/audio/capture hardware and cannot be claimed from hosted CI.
- Issue #11 malformed Ogg regression coverage is closed. No other open repository issues were found in the latest issue search.
