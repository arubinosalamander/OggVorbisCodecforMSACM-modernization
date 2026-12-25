# Coordinated three-product release design

Status: coordinated pipeline and FFmpeg integration were merged to `master` by PR #6 at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. No release tag is authorized. Post-merge fixes and qualification continue only on `ffmpeg-integration` pending explicit approval for any further master update.
Release source branch: `master`.
Active post-integration work branch: `ffmpeg-integration`; frozen snapshot: `ffmpeg-v0.1.0-20261225`.
Provisional version: `v0.1.0-alpha.3` (re-check tag/release inventory immediately before use).

## 1. Release objective

Publish one GitHub prerelease containing three independent Windows x64 ZIP downloads, all built from the exact same tagged `master` commit:

| Asset | Product | Required contents |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | Media Foundation Transform / CLI | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, install/uninstall scripts, usage documentation, Ogg/Vorbis and project license texts |
| `vorbis-directshow-x64.zip` | DirectShow filter | `vorbis_dshow.dll`, install/uninstall scripts, usage documentation, Ogg/Vorbis and project license texts |
| `vorbis-ffmpeg-x64.zip` | FFmpeg 9.1 integration | portable `ffmpeg.exe`, OVCM bridge DLL, only the runtime DLL dependencies required on a clean Windows PATH, usage/compatibility documentation, FFmpeg/Ogg/Vorbis/project and bundled-runtime license notices, pinned source/patch attribution |

These are separate packages, not a combined installer. Do not add the DirectShow AVI fixtures, test media, CI logs, comparison scripts, or build-only diagnostics to the end-user ZIP. The FFmpeg package must include `FFmpeg-n9.1-source.tar.gz`: the complete corresponding FFmpeg 9.1 source tree with the exact OVCM patch applied (excluding only `.git` metadata), matching the binaries in that ZIP. Also include the exact patch, immutable upstream commit attribution, and configure recipe. This is the corresponding-source delivery path for the dynamically linked LGPL build; retain the independent legal review gate.

## 2. Workflow architecture

The tag-triggered `.github/workflows/release.yml` must be a fail-closed fan-in pipeline:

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
- Do not bundle `test-data/OVCM.AVI` or any other test fixture.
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

**Current state:** PR #6 has already integrated the three-product pipeline into canonical `master` at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. The historical reconciliation procedure below records how that integration was performed; it is not an instruction to create another integration PR. Continue implementation on `ffmpeg-integration`. Do not merge further changes into `master`, create a release tag, or publish without explicit user approval.

- `master` remains the canonical release source. Never tag `ffmpeg-integration`.
- The observed branch graph is diverged: the feature branch contains substantial integration work while `master` also contains master-only commits. Do not force-push either branch, reset `master`, or discard the master-only history.
- Before integration, refresh both branch heads and inspect the merge base, commit graph, changed paths, and the 23 master-only commits. Determine whether those commits are independent changes that must remain in the final tree.
- Prepare an integration branch based on the current `master`, merge/reconcile the completed `ffmpeg-integration` work into it, resolve conflicts, and run the full release-candidate CI against that combined tree. Prefer a reviewable PR targeting `master`; do not revive the old closed PR without replacing its stale head and documenting the reconciliation.
- Verify the PR's resulting tree and commit ancestry explicitly. Merge only after the combined tree passes the qualification gates. Then re-run or confirm all release workflows against the exact resulting `master` commit before tagging.
- Keep `archive/master-legacy` and `directshow-v0.1.0-20261224` as historical references; neither is a release source.


### Master-only history inventory (2026-12-25)

A direct compare of `ffmpeg-integration...master` enumerated all 23 commits reachable only from `master` (the compare reported the feature branch as 910 commits ahead and 23 behind at the 2026-12-25 refresh; merge base `430e76b82e714f5466ce65b948d04496984cebb2`). The 23 commits are not disposable noise. They cover:

- Visual Studio per-user settings cleanup and ignore rules (3 commits).
- Windows CI branch coverage and DirectShow BaseClasses sparse checkout (4 commits).
- MFT package correctness: registration scripts, package inclusion, and runtime-prerequisite/install instructions (6 commits).
- DirectShow six-tag matrix reliability and per-tag failure isolation (3 commits).
- Workflow/maintenance policy: remove duplicate DirectShow workflow, scope artifact cleanup to the integration branch (2 commits).
- Release guide correction for the next alpha tag (1 commit).
- Upstream FFmpeg FATE workflow registration and NASM dependency (2 commits).

The exact master-only commit subjects were enumerated from the compare API and are preserved in the branch history. Several touch files also changed on the feature branch, so a merge must reconcile content, not merely retain commit ancestry. In particular, keep the master-side MFT installer/package fixes and CI trigger intent unless the feature-side equivalent is demonstrably newer and retains the same behavior. Preserve the master-side FATE workflow registration/NASM changes, then apply the new bridge-link correction on top. Retain the removal of the duplicate DirectShow workflow and the integration-branch-only cleanup scope.

**Preferred reconciliation shape:** create a temporary integration branch from the refreshed current `master`; merge the refreshed `ffmpeg-integration` branch into that branch; resolve the overlapping workflow, installer, README, and release-doc files with an explicit side-by-side review; run CI on the combined tree; then open a review PR from that integration branch to `master`. This retains both histories and makes the final tree diff reviewable. Do not rebase/force-push the long-running feature branch, and do not update `master` until the combined tree has passed its checks.

### Branch lineage and post-integration retention (authoritative sequence)

The intended historical progression is:

`archive/master-legacy` → `directshow-v0.1.0-20261224` → `ffmpeg-integration` → canonical `master`.

This describes the project work sequence, not a claim that the current Git refs form a perfectly linear ancestry. The live compare checks on 2026-12-25 show:
- `archive/master-legacy...directshow-v0.1.0-20261224`: diverged; DirectShow branch is 179 commits ahead and 4 behind its archive base (merge base `118e8289feac92f67a943eb667b29af64c94a8e2`).
- `directshow-v0.1.0-20261224...ffmpeg-integration`: diverged; FFmpeg branch is 861 commits ahead and 2 behind DirectShow (merge base `95f790d6691ea592b4787fc70c6eef1daf6f40af`).
- `master...ffmpeg-integration`: diverged; FFmpeg branch is 910 commits ahead and 23 behind master (merge base `430e76b82e714f5466ce65b948d04496984cebb2`).

Therefore preserve the named historical branches and reconcile missing ancestry/content deliberately; do not assume that branch creation order guarantees parent-child ancestry or discard the behind-side commits.

The following was the pre-merge operational sequence and is retained as historical context; PR #6 has since been merged. Any additional promotion now requires explicit user approval.

The operational sequence before the PR #6 merge was:
1. Refresh and record the exact heads of `master`, `ffmpeg-integration`, and the historical branches.
2. Prepare the reviewable integration/reconciliation branch from current `master`; merge the completed `ffmpeg-integration` work into it, preserving all 23 master-only commits and resolving overlaps explicitly.
3. Run the full combined release-candidate matrix on that tree and merge the reviewed PR into `master`. The resulting `master` commit is the sole release source.
4. After successful integration, rename the completed `ffmpeg-integration` ref to `ffmpeg-v0.1.0-YYYYMMDD` (use the integration date in the project version format; do not substitute the upstream FFmpeg release number), preserving its tip as the named historical development snapshot. Verify the new ref points to the original feature-branch tip before deleting the old ref. Do not rename it before integration is complete.
5. Build and validate all three packages from the resulting `master` commit, then create the annotated release tag only after all qualification gates pass.

The rename is a retention/recordkeeping operation, not a merge mechanism. The release branch remains `master`; the versioned FFmpeg branch is retained as a historical snapshot and is never tagged as the release source.

## 6. Version and publication rules

`v0.1.0-alpha.2` is already published and immutable; it contains only the MFT/CLI and DirectShow packages and must not be overwritten. `v0.1.0-alpha.3` is the provisional first coordinated three-package release. Re-check that the tag is unused and that no release already exists immediately before creating it. Do not create or move a tag until every gate above is satisfied.

After publication, verify the workflow conclusion and the exact three asset names, download each ZIP, inspect its manifest and file list, and test extraction/use. If a release workflow fails, fix the source on `master` and use a new incremented tag; never move or reuse a published tag.

## 8. FATE workflow correction (2026-12-25)

The first corrected-NASM FATE attempt, run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740), reached the FFmpeg link stage but failed because the FATE workflow compiled the patched FFmpeg adapters without building/linking the OVCM bridge. The linker reported unresolved `ovcm_decoder_*`, `ovcm_encoder_*`, and bridge utility symbols. FATE sample synchronization and the suite itself never started; this is not an upstream FATE test failure.

The workflow was corrected to build and CTest the bridge first, pass its library directory and `-lovcm_ffmpeg_bridge` to FFmpeg configure, and expose the bridge directory through `LD_LIBRARY_PATH` when executing FATE. The next run must demonstrate: bridge CTest pass → FFmpeg full build/link pass → FATE list → sample corpus sync → actual FATE suite. Until the final step completes successfully (or documented, reviewed exclusions are agreed), the FATE gate remains open.

## 9. Implementation state and remaining validation

The canonical `master/.github/workflows/release.yml` still has one combined Windows job and publishes only the MFT/CLI and DirectShow ZIPs. The feature branch now has the replacement three-job package pipeline plus a fourth success-only publish job. This is implemented code, not yet a validated release: no release tag has been created, and the workflow must be exercised on a non-published validation path before it is considered ready for master.

The existing `ffmpeg-windows-package.yml` remains a CI test workflow and its `ovcm-ffmpeg-windows-x64` artifact is not a clean release ZIP. The new release job builds a separate FFmpeg package from an empty staging directory, omits fixtures and build diagnostics, records a manifest, bundles detected runtime DLLs and their license texts, and includes the exact FFmpeg source commit and OVCM patch. The FFmpeg source is pinned to commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5` (FFmpeg 9.1).


## 10. Implementation audit and validation state (2026-12-25)

The three-package pipeline has now been written on `ffmpeg-integration` in `.github/workflows/release.yml`:

- `mft-cli-package` configures, builds, runs CTest, stages the MFT/CLI binaries and scripts into an initially empty directory, and includes the project, Ogg, and Vorbis license texts plus a source/version/runtime manifest.
- `directshow-package` depends on the FFmpeg package artifact, fetches the pinned BaseClasses revision, generates the six moving-picture AVI fixtures from the tested FFmpeg executable, builds, registers/tests/unregisters the filter, and stages a separate ZIP with scripts, documentation, license texts, and a manifest.
- `ffmpeg-package` builds/tests the OVCM bridge, fetches immutable FFmpeg 9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`, applies the OVCM patch, builds the portable executable, detects runtime DLLs, bundles their package license texts, and creates a clean ZIP with a manifest, source attribution, and exact patch. Test fixtures, generated media, configure logs, comparison scripts, and the complete source tree are not staged.
- `ffmpeg-fate` builds the full FFmpeg tree and runs the upstream sample-backed FATE suite against the same immutable source commit.
- `release-assembly-check` depends on all three package jobs plus FATE, downloads the artifacts, and runs `.github/scripts/verify_release_packages.py` to enforce the exact three-ZIP set, required files, safe archive paths, absence of test/build payloads, identical source commit/version/architecture across manifests, and complete FFmpeg DLL/runtime-license inventories.
- `publish-release` depends on all package jobs, FATE, and the assembly check; it publishes only after the default success-only dependency gate. It has no `always()` path.

The corrected non-publishing branch validation [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) completed successfully: all three package jobs, 14/14 DirectShow CTests, the upstream FFmpeg FATE job, and the three-ZIP assembly check passed. The FFmpeg package smoke test ran without MSYS2 runtime PATH, identified the OVCM codec, and decoded the legacy AVI to a non-empty WAV. The tag-only publish job was correctly skipped on a branch push. This validates the package pipeline at source commit `21aa0fe0728471f811606e7eccd772e3a3a5a08e`, but it is not a published release and does not validate the current stricter ZIP-content checker or the eventual master integration. The next revision adds that checker and corrects MSYS2 runtime license-owner lookup; a follow-up CI run must pass before promotion. The canonical `master` workflow remains the older two-package implementation until the reviewed integration reaches master.

The existing `ffmpeg-windows-package.yml` remains a CI test workflow, not the release package. Its test artifact is intentionally separate from the clean FFmpeg release ZIP.

### FFmpeg source pin

The immutable FFmpeg 9.1 commit resolved from the upstream `n9.1` tag is `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. The release and FATE workflows now fetch this commit directly and verify the checked-out HEAD before applying the repository patch.


## 11. Master-only shared-change applicability audit (2026-12-25)

The 23 commits reachable from `master` but not from `ffmpeg-integration` were reviewed at the commit/file-scope level, excluding security-alert/configuration work from this audit. The goal is to carry forward applicable product/CI fixes without blindly merging the entire divergent history or rewriting historical snapshots.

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

Historical branches `archive/master-legacy` and `directshow-v0.1.0-20261224` are snapshots and must remain untouched. New fixes belong on the active `ffmpeg-integration` branch (then on the master-based integration PR), not retroactively on historical refs.


### Forward-applied shared CI trigger correction (2026-12-25)

The reusable master-side requirement to run Windows/component CI on active branches is now applied to the FFmpeg integration line: push triggers for `directshow-targeted.yml`, `ffmpeg-runtime-linux.yml`, `ffmpeg-patch-check.yml`, `ffmpeg-windows-package.yml`, and `mf-transform.yml` include canonical `master` (and the relevant active development branches). This keeps the same checks available after the release tree is promoted to master. The changes are on `ffmpeg-integration`; historical refs are not modified.


## 12. Release ZIP structural and provenance validation

The release assembly and publish jobs both run `.github/scripts/verify_release_packages.py` after downloading the three product ZIPs. The validator enforces:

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

The Windows FFmpeg package includes `ffmpeg.exe`, `ffplay.exe`, and `ffprobe.exe`. FFplay uses SDL2 directly for speaker playback; the bundled SDL2 Windows configuration includes WASAPI and DirectSound audio drivers, selectable with `SDL_AUDIODRIVER`. FFmpeg enables DirectShow capture, HTTP/HTTPS/TCP/UDP/RTP/RTSP/SDP input, and native Ogg/Vorbis decoding. CI checks the SDL2 backend build flags and protocol/demuxer/decoder registration, then exercises FFplay with SDL's dummy audio backend. Physical speaker playback and actual capture-device operation remain Windows hardware acceptance tests documented in `ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md`. Upstream n9.1 `libavdevice` has no Windows `dsound`/`wasapi` output muxer and no SDL output muxer; these are not standard configure switches. The correct stock live playback command is `ffplay.exe -i ...`, with SDL audio backend selection through `SDL_AUDIODRIVER`, not `ffmpeg.exe -f dsound/wasapi`.

## Alpha 5 release scope amendment — 2026-12-26

The active release target is **Alpha 5 (v0.1.0-alpha.5)**, as explicitly identified by the user after multiple withdrawn near-release attempts. This supersedes the provisional Alpha 3 note at the top of this document. The three-package release architecture remains unchanged.

For this Alpha 5 candidate, physical FFplay speaker/backend playback, live network-input acceptance, and DirectShow capture-device acceptance are deferred and are **not qualification gates**. The user's confirmed MPC-HC, MPC-BE, and WMP 32/64-bit DirectShow playback is accepted as the manual host evidence. Do not require exhaustive player compatibility or player-specific seek equivalence; document those as known limitations. Do not add tests of the historical ACM driver: it is not a maintained product.

The release still requires the automated three-package/FATE/assembly pipeline and exact ZIP inspection on the final release candidate, plus the independent LGPL 2.1 and bundled-dependency compliance review tracked in issue #10. The active work branch is ffmpeg-integration; reconcile its current state with canonical master under the branch policy before creating the release tag. The intended tag is v0.1.0-alpha.5, subject to confirming it is unused. No merge, tag, or publication is authorized merely by this scope amendment.