# Project status and handoff

## Current work directive (2026-12-25)

This section supersedes stale branch, PR and next-step statements below.

- Active FFmpeg work remains on `ffmpeg-integration`. Commit fixes directly here; do not create additional fix branches or PRs without user approval.
- PRs #8 and #9 were closed unmerged as redundant; the full-fixture decode fix is committed directly to `ffmpeg-integration` in `ce03e99322a3e506ade8b1889c4bf33fac338ee7`. Their branches remain pending explicit deletion approval. Do not reopen or create replacement fix PRs.
- PR #6 is merged into master (merge commit `0b477e03ceb5d6e000172b4ded9e1c564f374a99`); no further master integration or release is authorized at this time. Do not delete historical branches.
- Windows fixture seek baseline corrected in `ce03e99322a3e506ade8b1889c4bf33fac338ee7`: decode the full legacy AVI instead of two seconds before comparing seeks at 5 and 9 seconds. CI result not yet verified.
- Next: verify Windows CI on the feature branch, review remaining FFmpeg requirements and physical playback/capture acceptance; keep unverified results open. No new PR, tag or release.


Snapshot: 2026-12-25
Active work branch: `ffmpeg-integration`
Canonical release branch: `master`
Historical snapshots: `archive/master-legacy`, `directshow-v0.1.0-20261224`

This file is the current cross-component handoff. Older chronological notes from earlier snapshots were removed from this top-level status and should not be used as current state. Detailed technical experiment history remains in [FFmpeg integration status](ffmpeg/INTEGRATION-STATUS.md).

## Objective

Preserve the original ACM codec and complete three independent Windows x64 deliverables:

1. Media Foundation Transform / CLI
2. DirectShow filter
3. FFmpeg 9.1 integration

Complete and validate FFmpeg on `ffmpeg-integration`, reconcile that work with all master-only history through a reviewable master-based integration branch/PR, merge the validated result into `master`, and build all three packages from the resulting `master` commit. Do not release from the feature branch.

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

Draft PR [#6](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/6) is open against `master` and currently reports mergeable. The master-only removal of `src/vorbisacm/vorbisacm.suo` is preserved; the master version of `ffmpeg/CI-OPERATIONS.md` is also retained rather than overwritten by the feature-side version. No commit has been added to `master`, `archive/master-legacy`, or `directshow-v0.1.0-20261224`.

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

### Active task queue
1. Verify runs `51736896227` and `51736896342`; inspect Windows package and assembly job results, not just overall run state.
2. Verify that the v9 action-pin change triggers and passes the DirectShow targeted workflow on `ffmpeg-integration`; if no run was created, determine why and trigger an appropriate validation without creating a branch or PR.
3. After the Windows package passes, verify the DirectShow targeted job can locate the six-tag fixture artifact and complete its full matrix.
4. Inspect the three ZIP artifacts from the successful coordinated pipeline for exact contents, matching manifests/source commit/architecture, runtime DLLs, and complete notices/licenses. No release tag or publication until manual review and all gates are complete.
5. Process Dependabot PR #7 only after checking its CI and v9 compatibility. Do not merge to master without explicit approval.
6. Complete physical Windows speaker, network-input, and DirectShow capture acceptance; CI dummy audio is not hardware acceptance.
7. Keep malformed/truncated decoder coverage expansion open; retain existing CRC-invalid middle-page and terminal truncation checks.
8. Update this snapshot and issue #2 with exact run IDs after each meaningful validation result.

The repository uses `PROJECT-STATUS.md` and issue #2 as its maintained task/handoff system; there is no root `TODO.md` on this branch. Do not create a duplicate task list.
