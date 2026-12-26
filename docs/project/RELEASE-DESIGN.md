# Coordinated three-product release design

Status: Coordinated three-product release architecture. The v0.1.1 GitHub prerelease is published; replacement assets are deferred until corrected packages pass CI and inspection. Alpha 5 release notes are retained as an unpublished historical draft, not as the current release notes.
Release source branch: `master` (release/entry-point branch).
Active work branch: `development`; current published preview: `v0.1.1`.
Next publication action: validate the corrected three-package candidate, inspect all ZIPs, then replace v0.1.1 assets only after verification.

## 0. Repository startup and branch roles

A fresh repository session starts from `master` (the default/entry-point branch): read `../../README.md`, `PROJECT-STATUS.md`, `../../AGENTS.md`, and `BRANCH-REGISTER.md`. Then inspect the live refs and Actions state and switch to `development` before any routine implementation, maintenance, documentation, or CI work. Keep the same startup instructions and current handoff documents on `master` so a fresh clone is self-directing. Promote the reviewed operating-documentation/CI updates to `master` through a history-preserving PR; do not make routine edits directly on `master`.

## 1. Release objective

Publish one GitHub prerelease containing three independent Windows x64 ZIP downloads, all built from the exact same tagged `master` commit:

| Asset | Product | Required contents |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | Media Foundation Transform / CLI | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, install/uninstall scripts, usage documentation, Ogg/Vorbis and project license texts |
| `vorbis-directshow-x64.zip` | DirectShow filter | `vorbis_dshow.dll`, install/uninstall scripts, usage documentation, Ogg/Vorbis and project license texts |
| `vorbis-ffmpeg-x64.zip` | FFmpeg 9.1 integration | portable `ffmpeg.exe`, OVCM bridge DLL, only the runtime DLL dependencies required on a clean Windows PATH, usage/compatibility documentation, FFmpeg/Ogg/Vorbis/project and bundled-runtime license notices, pinned source/patch attribution |

These are separate packages, not a combined installer. Do not add the DirectShow AVI fixtures, test media, CI logs, comparison scripts, or build-only diagnostics to the end-user ZIP. The FFmpeg package must include `FFmpeg-n9.1-source.tar.gz`: the complete corresponding FFmpeg 9.1 source tree with the exact OVCM patch applied (excluding only `.git` metadata), matching the binaries in that ZIP. Also include the exact patch, immutable upstream commit attribution, and configure recipe. This is the corresponding-source delivery path for the dynamically linked LGPL build; retain the source and dependency-license inventory with the package. The repository does not claim independent legal approval or blanket compliance certification.

## 2. Workflow architecture

The tag-triggered `../../.github/workflows/release.yml` must be a fail-closed fan-in pipeline:

1. **mft-cli-package** (Windows x64): configure, build, run the MFT/CLI CTest suite, stage a clean package, create `vorbis-mf-transform-x64.zip`, upload it as a workflow artifact.
2. **directshow-package** (Windows x64): fetch the pinned Microsoft DirectShow BaseClasses revision, configure/build, register and unregister the filter, run the DirectShow CTest suite, stage a clean package, create `vorbis-directshow-x64.zip`, upload it.
3. **ffmpeg-package** (Windows x64 with pinned MSYS2 UCRT64 toolchain): build and test the OVCM bridge; fetch the exact FFmpeg 9.1 tag/commit; apply the repository patch; build the restricted portable FFmpeg binary; collect runtime dependencies; verify execution with MSYS2 runtime paths removed; run the supported codec/container/seek/pipe checks; stage only release files; create `vorbis-ffmpeg-x64.zip`, upload it.
4. **ffmpeg-fate** (Ubuntu): build/test the bridge, fetch the same immutable FFmpeg 9.1 commit, apply the patch, build the full FFmpeg tree, synchronize the upstream FATE sample corpus, and run the suite. A compile-only or sample-sync-only run is not a pass.
5. **release-assembly-check**: depends on all three package jobs and `ffmpeg-fate`, downloads all three named artifacts, and verifies exactly three non-empty ZIPs.
6. **publish-release**: depends on all package jobs, `ffmpeg-fate`, and the assembly check with default success-only dependency semantics. Create the GitHub prerelease and attach exactly the three ZIPs. No publish step may run after a failed, cancelled, or skipped gate. No partial release is acceptable.

Use pinned third-party actions consistently with the repository's supply-chain policy. Pin the FFmpeg source to an immutable commit corresponding to the intended 9.1 release, and record that commit in the package's NOTICE/source-attribution material. Pin the MSYS2 runtime/toolchain package versions where practical, or at minimum record the exact package versions and licenses included in the package manifest.

## 3. Package boundary and reproducibility

- Each package is staged into a dedicated, initially empty directory. The ZIP is created only from that directory; never archive a build tree or test working directory.
- Generate a manifest containing product version/tag, source commit, architecture, toolchain identity, FFmpeg commit where applicable, and the names/versions/licenses of bundled runtime DLL providers.
- Derive FFmpeg runtime DLL dependencies from the built executables and bridge, copy only required runtime DLLs, then validate on a Windows runner with MSYS2 runtime directories removed from PATH. Keep test fixtures, test outputs, debug diagnostics, and the build tree outside release staging. Include the exact corresponding-source archive as a separately named, explicitly required release file.
- Include all applicable license texts and notices for every distributed binary. Confirm the exact license obligations for the FFmpeg configuration and each bundled runtime dependency before publishing.
- The active FFmpeg package design uses `--enable-shared --disable-static` and ships the required FFmpeg 9.1 DLLs (`avcodec`, `avdevice`, `avfilter`, `avformat`, `avutil`, `swresample`, and `swscale`) alongside the OVCM bridge and other required runtime dependencies. The package includes the exact patched corresponding-source archive, OVCM patch, configure recipe/log, LGPL notice, and per-runtime-DLL license inventory. Recheck the actual PE import tables, source archive, and notices in the release candidate, and obtain independent LGPL 2.1 review (tracked in [issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)); do not carry forward the historical static-link conclusion.
- Do not bundle any canonical fixture from `test-data/wav/` or `test-data/avi/`.
- Install/uninstall scripts and README files must match the actual files and registration behavior in each ZIP.

## 4. Qualification gates

A tag is permitted only after all of the following are true on the release-candidate source revision:

- FFmpeg patch/build checks pass.
- Linux FFmpeg runtime integration passes, including the bridge tests, legacy AVI decode/seek, six legacy WAVE tags, WAV/Wave64/AVI encode/decode/seek, legacy sample-rate coverage, and non-seekable pipe streaming.
- Windows FFmpeg portable-package execution passes without MSYS2 runtime PATH leakage; the resulting clean release ZIP is separately inspected.
- DirectShow graph and moving-picture A/V tests pass, including Stop/Run and Pause/Run regressions.
- MFT/CLI build, tests, COM activation/registration checks, and package checks pass.
- Upstream FFmpeg FATE result is reviewed. Any exclusions or failures are documented; a workflow merely starting or compiling is not a passing FATE result.
- All three release ZIPs are built from the same candidate commit, inspected for contents, and tested from extracted clean directories.
- FFmpeg LGPL 2.1 compliance is documented and independently reviewed for the actual link mode; static-link relinking/source obligations are satisfied.
- Release notes state the FFmpeg version/configuration limits and preserve DirectShow's alpha-preview status where appropriate.

A green CI run that only uploads a test artifact is not equivalent to a release package qualification. Record run URLs, commit SHAs, artifact names, and test outcomes in the release-candidate checklist.

## 5. Branch integration policy

- `development` is the active work branch. All routine implementation, maintenance, documentation, and CI fixes are made there.
- `master` is release-only and receives a validated release candidate from `development` through a history-preserving merge after the release gates are satisfied.
- `ffmpeg-v0.1.1-20261226` records the current release candidate snapshot. Earlier versioned snapshots remain immutable.
- `ffmpeg-integration` is the legacy branch name and is not a work target. Its code tree was carried forward to `development`.
- Keep the branch register and project status current. Do not force-push, reset, or discard historical commits. Do not tag or publish until the exact candidate passes validation and the user authorizes release publication.


## 6. Version and publication rules

`v0.1.0-alpha.2` is already published and immutable; it contains only the MFT/CLI and DirectShow packages and must not be overwritten. The coordinated three-product preview `v0.1.1` is already published. Do not create or move its tag. The current task is to validate corrected packages from the reviewed `development` changes, inspect all three ZIPs, and replace the existing v0.1.1 release assets only after the complete gate succeeds. Preserve the existing assets until replacement artifacts are verified.

After publication, verify the workflow conclusion and the exact three asset names, download each ZIP, inspect its manifest and file list, and test extraction/use. If a release workflow fails, fix the source on `master` and use a new incremented tag; never move or reuse a published tag.

> **Historical implementation notes:** Sections 8–11 below preserve earlier pipeline design and execution records. They are not the current workflow map. The current coordinator, shared-corpus policy, and release state are defined in Sections 1–7 and the live workflow files. In particular, older descriptions of DirectShow fixtures generated from FFmpeg artifacts are superseded by the committed shared corpus under `test-data/`.

## 8. FATE workflow correction (2026-12-25)

The first corrected-NASM FATE attempt, run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740), reached the FFmpeg link stage but failed because the FATE workflow compiled the patched FFmpeg adapters without building/linking the OVCM bridge. The linker reported unresolved `ovcm_decoder_*`, `ovcm_encoder_*`, and bridge utility symbols. FATE sample synchronization and the suite itself never started; this is not an upstream FATE test failure.

The workflow was corrected to build and CTest the bridge first, pass its library directory and `-lovcm_ffmpeg_bridge` to FFmpeg configure, and expose the bridge directory through `LD_LIBRARY_PATH` when executing FATE. The next run must demonstrate: bridge CTest pass → FFmpeg full build/link pass → FATE list → sample corpus sync → actual FATE suite. Until the final step completes successfully (or documented, reviewed exclusions are agreed), the FATE gate remains open.

## 9. Implementation state and remaining validation

The canonical `master/../../.github/workflows/release.yml` still has one combined Windows job and publishes only the MFT/CLI and DirectShow ZIPs. The feature branch now has the replacement three-job package pipeline plus a fourth success-only publish job. This is implemented code, not yet a validated release: no release tag has been created, and the workflow must be exercised on a non-published validation path before it is considered ready for master.

The existing `ffmpeg-windows-package.yml` remains a CI test workflow and its `ovcm-ffmpeg-windows-x64` artifact is not a clean release ZIP. The new release job builds a separate FFmpeg package from an empty staging directory, omits fixtures and build diagnostics, records a manifest, bundles detected runtime DLLs and their license texts, and includes the exact FFmpeg source commit and OVCM patch. The FFmpeg source is pinned to commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5` (FFmpeg 9.1).


## 10. Implementation audit and validation state (2026-12-25)

The three-package pipeline was originally developed on the now-legacy `ffmpeg-integration` branch in `../../.github/workflows/release.yml`; ongoing work continues on `development`:

- `mft-cli-package` configures, builds, runs CTest, stages the MFT/CLI binaries and scripts into an initially empty directory, and includes the project, Ogg, and Vorbis license texts plus a source/version/runtime manifest.
- `directshow-package` depends on the FFmpeg package artifact, fetches the pinned BaseClasses revision, generates the six moving-picture AVI fixtures from the tested FFmpeg executable, builds, registers/tests/unregisters the filter, and stages a separate ZIP with scripts, documentation, license texts, and a manifest.
- `ffmpeg-package` builds/tests the OVCM bridge, fetches immutable FFmpeg 9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`, applies the OVCM patch, builds the portable executable, detects runtime DLLs, bundles their package license texts, and creates a clean ZIP with a manifest, source attribution, and exact patch. Test fixtures, generated media, configure logs, comparison scripts, and the complete source tree are not staged.
- `ffmpeg-fate` builds the full FFmpeg tree and runs the upstream sample-backed FATE suite against the same immutable source commit.
- `release-assembly-check` depends on all three package jobs plus FATE, downloads the artifacts, and runs `../../.github/scripts/verify_release_packages.py` to enforce the exact three-ZIP set, required files, safe archive paths, absence of test/build payloads, identical source commit/version/architecture across manifests, and complete FFmpeg DLL/runtime-license inventories.
- `publish-release` depends on all package jobs, FATE, and the assembly check; it publishes only after the default success-only dependency gate. It has no `always()` path.

The corrected non-publishing branch validation [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) completed successfully: all three package jobs, 14/14 DirectShow CTests, the upstream FFmpeg FATE job, and the three-ZIP assembly check passed. The FFmpeg package smoke test ran without MSYS2 runtime PATH, identified the OVCM codec, and decoded the legacy AVI to a non-empty WAV. The tag-only publish job was correctly skipped on a branch push. This validates the package pipeline at source commit `21aa0fe0728471f811606e7eccd772e3a3a5a08e`, but it is not a published release and does not validate the current stricter ZIP-content checker or the eventual master integration. The next revision adds that checker and corrects MSYS2 runtime license-owner lookup; a follow-up CI run must pass before promotion. The canonical `master` workflow remains the older two-package implementation until the reviewed integration reaches master.

The existing `ffmpeg-windows-package.yml` remains a CI test workflow, not the release package. Its test artifact is intentionally separate from the clean FFmpeg release ZIP.

### FFmpeg source pin

The immutable FFmpeg 9.1 commit resolved from the upstream `n9.1` tag is `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. The release and FATE workflows now fetch this commit directly and verify the checked-out HEAD before applying the repository patch.


## 11. Master-only shared-change applicability audit (2026-12-25)

The 23 commits reachable from `master` but not from the historical `ffmpeg-integration` branch were reviewed at the commit/file-scope level, excluding security-alert/configuration work from this audit. The goal is to carry forward applicable product/CI fixes without blindly merging the entire divergent history or rewriting historical snapshots.

| Master-side change group | Feature-branch state | Forward action |
|---|---|---|
| Visual Studio per-user state cleanup and ignore rules | `.gitignore` already matches master; tracked user-state files are not part of the feature tree | Retain current cleanup; no duplicate cherry-pick |
| Active-branch Windows CI triggers | Feature workflows already target the integration and DirectShow development branches; trigger coverage still needs review when preparing the final master-based integration branch | Reconcile triggers during master integration |
| MFT registration scripts and package inclusion | Feature install/uninstall scripts match master; MFT workflow packages both scripts | Already present; retain |
| MFT/DirectShow runtime prerequisite documentation | Feature component READMEs already state the x64 VC++ runtime prerequisite | Already present; retain |
| DirectShow six-tag test isolation and fixture handling | Feature FFmpeg Windows workflow owns the six-tag fixture/graph matrix; the duplicate standalone `directshow.yml` is absent and the targeted workflow is the replacement | Preserve the feature-branch workflow design; verify full six-tag coverage in final integration |
| Duplicate DirectShow workflow removal | Already reflected; `directshow.yml` is absent | No action |
| Artifact cleanup scope | Feature operations guide already scopes cleanup to the integration branch | Update the documented branch name after snapshot rename; never clean historical branches |
| Alpha release version correction | Feature release guide identifies `v0.1.0-alpha.3` as provisional | Already present; retain |
| Upstream FATE workflow and NASM dependency | Feature branch has `ffmpeg-fate.yml` with NASM/rsync installation and bridge linking | Already present; retain and wait for actual suite result |

No wholesale cherry-pick of the 23-commit set is appropriate: several changes are already represented by newer feature-branch implementations, some are operational history/status updates rather than source changes, and security-related changes are deliberately outside this review. The final integration branch must be based on current `master`, preserving its complete ancestry; the table above identifies forward-equivalent behavior, not permission to discard master history.

Historical branches `archive/master-legacy` and `directshow-v0.1.0-20261224` are snapshots and must remain untouched. New fixes belong on the active `development` branch, not retroactively on historical refs.


### Forward-applied shared CI trigger correction (2026-12-25)

The reusable master-side requirement to run Windows/component CI on active branches is now applied to the FFmpeg integration line: push triggers for `directshow-targeted.yml`, `ffmpeg-runtime-linux.yml`, `ffmpeg-patch-check.yml`, `ffmpeg-windows-package.yml`, and `mf-transform.yml` include canonical `master` (and the relevant active development branches). This keeps the same checks available after the release tree is promoted to master. The changes were historically made on `ffmpeg-integration`; new work is on `development`, and historical refs are not modified.


## 12. Release ZIP structural and provenance validation

The release assembly and publish jobs both run `../../.github/scripts/verify_release_packages.py` after downloading the three product ZIPs. The validator enforces:

- Exactly the three named ZIPs, with no extra ZIPs in the release asset directory.
- Required product binaries, install/uninstall scripts, README, NOTICE, manifest, and license texts for MFT/CLI and DirectShow.
- Required FFmpeg executable, OVCM bridge DLL, source commit attribution, exact applied patch, LGPL notice, runtime inventory, and bundled runtime license files.
- One identical full source commit, release version, and `Windows x64` architecture across all three manifests.
- No absolute/traversal paths, backslash paths, test fixtures, generated media, test logs, object files, debug symbols, test directories, or source/build trees.
- Exact agreement between the FFmpeg manifest's DLL inventory and the DLL files present in the ZIP.

The FFmpeg staging step resolves each copied DLL against its original `/ucrt64/bin/<name>` path to find the owning MSYS2 package before collecting license metadata and license files. Looking up ownership using the staging-directory path is incorrect because pacman does not own that copied path.

This stricter validator is a new CI gate and remains pending until the follow-up workflow run succeeds. A successful previous three-package build is not evidence that this new content/provenance gate has passed.


The DirectShow package also includes the Microsoft DirectShow BaseClasses MIT license text because BaseClasses code is incorporated into the compiled filter.

## FFmpeg live playback scope correction

The Windows FFmpeg package includes `ffmpeg.exe`, `ffplay.exe`, and `ffprobe.exe`. FFplay uses SDL2 directly for speaker playback; the bundled SDL2 Windows configuration includes WASAPI and DirectSound audio drivers, selectable with `SDL_AUDIODRIVER`. FFmpeg enables DirectShow capture, HTTP/HTTPS/TCP/UDP/RTP/RTSP/SDP input, and native Ogg/Vorbis decoding. CI checks the SDL2 backend build flags and protocol/demuxer/decoder registration, then exercises FFplay with SDL's dummy audio backend. Physical speaker playback and actual capture-device operation remain Windows hardware acceptance tests documented in `../../ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md`. Upstream n9.1 `libavdevice` has no Windows `dsound`/`wasapi` output muxer and no SDL output muxer; these are not standard configure switches. The correct stock live playback command is `ffplay.exe -i ...`, with SDL audio backend selection through `SDL_AUDIODRIVER`, not `ffmpeg.exe -f dsound/wasapi`.

## Alpha 5 release scope amendment — 2026-12-26

The active release target is **Alpha 5 (v0.1.0-alpha.5)**, as explicitly identified by the user after multiple withdrawn near-release attempts. This supersedes the provisional Alpha 3 note at the top of this document. The three-package release architecture remains unchanged.

For this Alpha 5 candidate, physical FFplay speaker/backend playback, live network-input acceptance, and DirectShow capture-device acceptance are deferred and are **not qualification gates**. The user's confirmed MPC-HC, MPC-BE, and WMP 32/64-bit DirectShow playback is accepted as the manual host evidence. Do not require exhaustive player compatibility or player-specific seek equivalence; document those as known limitations. Do not add tests of the historical ACM driver: it is not a maintained product.

The release still requires the automated three-package/FATE/assembly pipeline and exact ZIP inspection on the final release candidate, plus the independent LGPL 2.1 and bundled-dependency compliance review tracked in issue #10. The active work branch is `development`; promote the validated candidate to release-only `master` through a history-preserving merge before creating the release tag. The intended tag is v0.1.0-alpha.5, subject to confirming it is unused. No merge, tag, or publication is authorized merely by this scope amendment.