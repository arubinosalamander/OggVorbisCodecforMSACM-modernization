# Coordinated three-product release design

Status: implementation design; no release tag is authorized by this document.
Target source branch: `master`.
Working integration branch: `ffmpeg-integration`.
Provisional version: `v0.1.0-alpha.3` (re-check tag/release inventory immediately before use).

## 1. Release objective

Publish one GitHub prerelease containing three independent Windows x64 ZIP downloads, all built from the exact same tagged `master` commit:

| Asset | Product | Required contents |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | Media Foundation Transform / CLI | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, install/uninstall scripts, usage documentation, Ogg/Vorbis and project license texts |
| `vorbis-directshow-x64.zip` | DirectShow filter | `vorbis_dshow.dll`, install/uninstall scripts, usage documentation, Ogg/Vorbis and project license texts |
| `vorbis-ffmpeg-x64.zip` | FFmpeg 9.1 integration | portable `ffmpeg.exe`, OVCM bridge DLL, only the runtime DLL dependencies required on a clean Windows PATH, usage/compatibility documentation, FFmpeg/Ogg/Vorbis/project and bundled-runtime license notices, pinned source/patch attribution |

These are separate packages, not a combined installer. Do not add the DirectShow AVI fixtures, test media, CI logs, configure logs, comparison scripts, or a full FFmpeg source archive to the end-user ZIP. The patch and source attribution required for compliance should be supplied as a concise source/notice bundle or stable source references, not as CI diagnostics.

## 2. Workflow architecture

The tag-triggered `.github/workflows/release.yml` must be a fail-closed fan-in pipeline:

1. **mft-cli-package** (Windows x64): configure, build, run the MFT/CLI CTest suite, stage a clean package, create `vorbis-mf-transform-x64.zip`, upload it as a workflow artifact.
2. **directshow-package** (Windows x64): fetch the pinned Microsoft DirectShow BaseClasses revision, configure/build, register and unregister the filter, run the DirectShow CTest suite, stage a clean package, create `vorbis-directshow-x64.zip`, upload it.
3. **ffmpeg-package** (Windows x64 with pinned MSYS2 UCRT64 toolchain): build and test the OVCM bridge; fetch the exact FFmpeg 9.1 tag/commit; apply the repository patch; build the restricted portable FFmpeg binary; collect runtime dependencies; verify execution with MSYS2 runtime paths removed; run the supported codec/container/seek/pipe checks; stage only release files; create `vorbis-ffmpeg-x64.zip`, upload it.
4. **publish-release**: depends on all three package jobs with the default success-only dependency semantics. Download the three named artifacts, verify that each ZIP exists and is non-empty, then create the GitHub prerelease and attach exactly the three ZIPs. No publish step may run after a failed, cancelled, or skipped package job. No partial release is acceptable.

Use pinned third-party actions consistently with the repository's supply-chain policy. Pin the FFmpeg source to an immutable commit corresponding to the intended 9.1 release, and record that commit in the package's NOTICE/source-attribution material. Pin the MSYS2 runtime/toolchain package versions where practical, or at minimum record the exact package versions and licenses included in the package manifest.

## 3. Package boundary and reproducibility

- Each package is staged into a dedicated, initially empty directory. The ZIP is created only from that directory; never archive a build tree or test working directory.
- Generate a manifest containing product version/tag, source commit, architecture, toolchain identity, FFmpeg commit where applicable, and the names/versions/licenses of bundled runtime DLL providers.
- Derive FFmpeg runtime DLL dependencies from the built executable and bridge, copy only required DLLs, then validate on a Windows runner with MSYS2 runtime directories removed from PATH. The current CI package step is a useful starting point, but its test fixture, test outputs, diagnostics, and source archive must be excluded from release staging.
- Include all applicable license texts and notices for every distributed binary. Confirm the exact license obligations for the FFmpeg configuration and each bundled runtime dependency before publishing.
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
- Release notes state the FFmpeg version/configuration limits and preserve DirectShow's alpha-preview status where appropriate.

A green CI run that only uploads a test artifact is not equivalent to a release package qualification. Record run URLs, commit SHAs, artifact names, and test outcomes in the release-candidate checklist.

## 5. Branch integration policy

- `master` remains the canonical release source. Never tag `ffmpeg-integration`.
- The observed branch graph is diverged: the feature branch contains substantial integration work while `master` also contains master-only commits. Do not force-push either branch, reset `master`, or discard the master-only history.
- Before integration, refresh both branch heads and inspect the merge base, commit graph, changed paths, and the 23 master-only commits. Determine whether those commits are independent changes that must remain in the final tree.
- Prepare an integration branch based on the current `master`, merge/reconcile the completed `ffmpeg-integration` work into it, resolve conflicts, and run the full release-candidate CI against that combined tree. Prefer a reviewable PR targeting `master`; do not revive the old closed PR without replacing its stale head and documenting the reconciliation.
- Verify the PR's resulting tree and commit ancestry explicitly. Merge only after the combined tree passes the qualification gates. Then re-run or confirm all release workflows against the exact resulting `master` commit before tagging.
- Keep `archive/master-legacy` and `directshow-v0.1.0-20261224` as historical references; neither is a release source.


### Master-only history inventory (2026-12-25)

A direct compare of `ffmpeg-integration...master` enumerated all 23 commits reachable only from `master` (the compare reports the feature branch as 856 commits ahead and 23 behind at this snapshot; merge base `430e76b82e714f5466ce65b948d04496984cebb2`). The 23 commits are not disposable noise. They cover:

- Visual Studio per-user settings cleanup and ignore rules (3 commits).
- Windows CI branch coverage and DirectShow BaseClasses sparse checkout (4 commits).
- MFT package correctness: registration scripts, package inclusion, and runtime-prerequisite/install instructions (6 commits).
- DirectShow six-tag matrix reliability and per-tag failure isolation (3 commits).
- Workflow/maintenance policy: remove duplicate DirectShow workflow, scope artifact cleanup to the integration branch (2 commits).
- Release guide correction for the next alpha tag (1 commit).
- Upstream FFmpeg FATE workflow registration and NASM dependency (2 commits).

The exact master-only commit subjects were enumerated from the compare API and are preserved in the branch history. Several touch files also changed on the feature branch, so a merge must reconcile content, not merely retain commit ancestry. In particular, keep the master-side MFT installer/package fixes and CI trigger intent unless the feature-side equivalent is demonstrably newer and retains the same behavior. Preserve the master-side FATE workflow registration/NASM changes, then apply the new bridge-link correction on top. Retain the removal of the duplicate DirectShow workflow and the integration-branch-only cleanup scope.

**Preferred reconciliation shape:** create a temporary integration branch from the refreshed current `master`; merge the refreshed `ffmpeg-integration` branch into that branch; resolve the overlapping workflow, installer, README, and release-doc files with an explicit side-by-side review; run CI on the combined tree; then open a review PR from that integration branch to `master`. This retains both histories and makes the final tree diff reviewable. Do not rebase/force-push the long-running feature branch, and do not update `master` until the combined tree has passed its checks.

## 6. Version and publication rules

`v0.1.0-alpha.2` is already published and immutable; it contains only the MFT/CLI and DirectShow packages and must not be overwritten. `v0.1.0-alpha.3` is the provisional first coordinated three-package release. Re-check that the tag is unused and that no release already exists immediately before creating it. Do not create or move a tag until every gate above is satisfied.

After publication, verify the workflow conclusion and the exact three asset names, download each ZIP, inspect its manifest and file list, and test extraction/use. If a release workflow fails, fix the source on `master` and use a new incremented tag; never move or reuse a published tag.

## 8. FATE workflow correction (2026-12-25)

The first corrected-NASM FATE attempt, run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740), reached the FFmpeg link stage but failed because the FATE workflow compiled the patched FFmpeg adapters without building/linking the OVCM bridge. The linker reported unresolved `ovcm_decoder_*`, `ovcm_encoder_*`, and bridge utility symbols. FATE sample synchronization and the suite itself never started; this is not an upstream FATE test failure.

The workflow was corrected to build and CTest the bridge first, pass its library directory and `-lovcm_ffmpeg_bridge` to FFmpeg configure, and expose the bridge directory through `LD_LIBRARY_PATH` when executing FATE. The next run must demonstrate: bridge CTest pass → FFmpeg full build/link pass → FATE list → sample corpus sync → actual FATE suite. Until the final step completes successfully (or documented, reviewed exclusions are agreed), the FATE gate remains open.

## 9. Known implementation gap at design review

At review time, `master/.github/workflows/release.yml` has one combined Windows job and publishes only:
- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`

It has no FFmpeg package job, no three-way success gate, and no separate publish fan-in. The feature-branch `ffmpeg-windows-package.yml` produces a CI/test artifact named `ovcm-ffmpeg-windows-x64`; that artifact is not the clean release ZIP specified above. Therefore the coordinated release workflow and package staging remain implementation work, not completed functionality.
