Historical CI inventories and dated execution notes. Current CI policy is maintained in docs/project/CI-OPERATIONS.md; this archive is evidence only.

---

# CI and Actions operations policy

Last updated: 2026-12-26
Scope: `development`

This document defines the current operating policy for the workflows on `development`. Dated inventories and execution notes in the historical section are retained as audit evidence; they are not the current workflow map.

## Current workflow map

| Workflow | Responsibility |
|---|---|
| `.github/workflows/release.yml` | Main component-aware coordinator, release package assembly, test-data maintenance/validation, and full tag qualification. |
| `.github/workflows/mf-transform.yml` | Targeted MFT/CLI build and tests. |
| `.github/workflows/directshow-targeted.yml` | Standalone DirectShow validation using committed `test-data/` inputs; no FFmpeg package dependency. |
| `.github/workflows/ffmpeg-windows-package.yml` | FFmpeg Windows package/runtime tests using the committed corpus. |
| `.github/workflows/ffmpeg-runtime-linux.yml` | FFmpeg Linux runtime tests. |
| `.github/workflows/ffmpeg-copy.yml` | FFmpeg stream-copy regression tests. |
| `.github/workflows/ffmpeg-patch-check.yml` | Patch application and targeted compile checks. |
| `.github/workflows/ffmpeg-fate.yml` | Upstream FFmpeg FATE qualification. |
| `.github/workflows/actions-history-audit.yml` | Read-only workflow-run history audit. |

## Canonical test-data policy

- Canonical shared corpus: `wav/input.wav`, six compressed WAVE fixtures under `wav/`, six tagged video+audio AVI fixtures under `avi/`, and `manifest.json`. The corpus is committed; do not describe the tree as containing only legacy `OVCM.AVI`. All consumers read these committed inputs unchanged.
- DirectShow validation must not depend on a generated FFmpeg artifact or an FFmpeg build succeeding.
- DirectShow WAVE Parser seek diagnostics may derive temporary copies in the build directory with `nAvgBytesPerSec` normalized to the PCM reference duration. The checked-in corpus remains immutable; this does not authorize modifying or packaging the canonical WAV files.
- Corpus validation is separate from component output validation. Run it when `test-data/**` changes and during the explicit refresh operation; do not run it before every ordinary component test.
- Each component remains responsible for validating its own generated output. Do not fold component-output checks into the input-corpus validator.
- Generate or prepare media only through the dedicated `refresh_test_data` maintenance path. That path uses pinned FFmpeg as an authoring tool. It must generate and validate PCM encode input, six compressed-WAVE decode inputs, and six video+audio AVI fixtures in `avi/` and compressed WAVE fixtures in `wav/`; write a manifest with corpus-relative paths; commit the complete corpus; then start a fresh full consumer-validation run. The six compressed WAVE decoder fixtures are committed; independent reference/quality checks remain outstanding.
- Never modify checked-in test inputs during ordinary component tests. Never delete the previous corpus until the replacement has passed corpus validation.

## Change scope and retention

- Documentation-only changes should not trigger product builds. Component-only changes should run only affected component gates; shared codec changes run all affected components.
- Workflows listening to both `push` and `pull_request` key concurrency by the PR head repository/branch, so a push to an open PR branch and its PR synchronize event collapse to one active run instead of compiling twice.
- Release-tag builds always run all three package/test jobs, FATE, and final package validation.
- Preserve active runs and linked artifacts. Do not delete runs, artifacts, releases, branches, or issues without explicit approval and a reviewed selection.
- The supplied original ACM binary is committed at `legacy/vorbis.acm` as historical reference material. It is not part of `test-data/` and must not enter release packages.

## Build and dependency cache policy

- FFmpeg upstream is pinned to commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. Linux and Windows cache the bare Git object database by that exact commit, create a clean worktree, and apply OVCM-owned patches separately. Do not vendor a duplicate FFmpeg source tree into Git.
- Linux and MinGW FFmpeg compilation use `ccache`; MSVC DirectShow/BaseClasses compilation uses `sccache` through the Ninja generator. The Visual Studio CMake generator ignored the compiler-launcher setting (the observed sccache compile-request count was zero), so the DirectShow workflows now initialize the MSVC developer environment and use Ninja. Compiler caches key actual compiler arguments and source content, so unchanged translation units can be reused while changed files rebuild.
- Windows FFmpeg jobs use `msys2/setup-msys2` with package caching enabled. `pacman` checks repository metadata and installs/updates packages as needed; the package cache avoids downloading identical package archives repeatedly. Keep the required package list explicit.
- The pinned Microsoft DirectShow BaseClasses source is cached by commit. `sccache` handles recompilation of BaseClasses and the DirectShow filter.
- Cache restore/save steps should preserve successfully fetched source and compiled objects even if a later test fails. A cache hit skips eligible downloads/compilation only; configure, linking, package assembly, and tests still run.
- Record cache hit/miss and compiler statistics in CI logs. Do not claim build-time savings until a subsequent run demonstrates cache hits for the same toolchain and source inputs.
- Observed reuse on 2026-12-26: Linux FFmpeg run [51904619103](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904619103) reported 196 direct ccache hits / 224 cacheable calls (87.5%) and 28 misses. DirectShow Ninja run [51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705) reported 59 sccache hits / 59 compile requests (100%). The Windows package run [51904587607](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904587607) restored MSYS2 packages, pinned FFmpeg source objects, and compiler outputs before building. These are measured results, not estimates.
## Historical operating record

The following dated sections preserve earlier CI designs, inventories, and execution evidence. Consult the current workflow files and the policy above for today's behavior.


## Historical cleanup status snapshot (2026-12-24)

Artifact cleanup is independently verified against the live Actions artifact inventory: 105 unexpired artifacts / 663,638,777 bytes (~633.0 MiB) total; ffmpeg-integration has 77 / 645,767,544 bytes and master has 28 / 17,871,233 bytes (queried 2026-12-24 16:58 UTC). The baseline inventory below is historical. Workflow-run deletion has not been confirmed; review the separate run-history dry-run and protected references before any deletion. See [PROJECT-STATUS.md](PROJECT-STATUS.md) for the cross-repository snapshot.

## Baseline inventory (2026-12-24)

The initial branch inventory contained six workflow definitions. The duplicate `directshow.yml` was removed; a new `directshow-targeted.yml` now handles DirectShow-only changes without rebuilding FFmpeg. The branch currently contains six active workflows:

| Workflow | Purpose | Initial assessment |
|---|---|---|
| `ffmpeg-patch-check.yml` | Patch application/idempotency and adapter translation-unit compile | Quick Check; keep |
| `ffmpeg-runtime-linux.yml` | Full Linux FFmpeg build and runtime matrix | Full Integration; run only for relevant source changes or explicit validation |
| `ffmpeg-windows-package.yml` | Windows FFmpeg build/runtime package and embedded DirectShow six-tag graph test | Full Windows Integration for FFmpeg/shared changes; expensive |
| `directshow-targeted.yml` | DirectShow-only graph test using AVI fixtures from a recent Windows package run | Targeted Test; no FFmpeg rebuild; skips when shared/FFmpeg inputs also changed |
| `directshow.yml` | Removed from feature and default branches | Duplicate workflow-run build eliminated |
| `mf-transform.yml` | MFT build/test and MFT package only | Trigger narrowed to MFT/shared codec inputs; duplicate bridge and source archives removed |
| `release.yml` | Tag-triggered release build and publication | Release-only; keep |

Initial inventory: 1,478 workflow runs and 1,032 artifacts. After the workflow-edit validation runs uploaded four additional artifacts, the current inventory is 1,036 artifacts totaling 9.71 GiB. The artifact list contained eight artifact names. Largest accumulated groups were:

- `ovcm-ffmpeg-windows-x64`: 117 artifacts, about 6.3 GiB.
- `ffmpeg-seek-diagnostics`: 91 artifacts, about 3.0 GiB.
- `vorbis-mf-transform-source`: 240 artifacts, about 276 MiB.
- `vorbis-mf-transform-x64`: 240 artifacts, about 111 MiB.

The main storage problem is not a single artifact; it is repeated upload of nearly identical build packages and large diagnostic WAV/AVI outputs on every run. Workflow history is also noisy because several workflows are triggered by overlapping paths and workflow_run chaining.

## Required CI tiers

1. **Quick Check** — patcher syntax/application/idempotency, static checks, and small adapter compile. No full FFmpeg build.
2. **Targeted Test** — build and test only the affected component. A DirectShow-only edit must not rebuild FFmpeg; a patch-check-only edit must not rebuild MFT.
3. **Full Integration** — Linux and Windows FFmpeg runtime matrices, DirectShow graph tests, and compatibility checks. Run for cross-component/ABI changes, release candidates, or explicit scheduled/manual validation.

Do not run a full build merely because documentation or status files changed. Reuse successful build artifacts within the same commit/run when downstream jobs need them. Avoid repeating a build that already succeeded for the exact same source SHA and configuration.

## Workflow trigger and run-history rules

- Use `paths` filters to map each workflow to its actual inputs; exclude documentation/status-only changes.
- Avoid overlapping triggers that rebuild unrelated components.
- The standalone `directshow.yml` workflow is removed. FFmpeg/shared changes run DirectShow tests in `ffmpeg-windows-package.yml`; DirectShow-only changes run `directshow-targeted.yml` against recent generated AVI fixtures, without rebuilding FFmpeg. If a commit also changes FFmpeg/shared inputs, the targeted workflow detects that the full Windows run covers it and skips its build.
- `mf-transform.yml` is scoped to MFT and shared codec-library inputs. FFmpeg patch-only and DirectShow-only edits must not rebuild the MFT.
- Add workflow-level concurrency groups with `cancel-in-progress: true` for superseded pushes on the same branch, except release jobs and any run whose artifacts are still required by a downstream workflow.
- Prefer one orchestrating integration workflow with dependent jobs over separate push-triggered workflows that repeat checkout, toolchain setup, and compilation.
- Keep manual dispatch for expensive full integration runs. Do not use manual dispatch as a substitute for targeted automatic checks.

## Artifact policy

Artifacts are temporary CI outputs, not a second source repository.

- Keep only artifacts required by a downstream job, short-lived diagnostics needed to investigate failures, and the most recent few downloadable test packages.
- Do not upload complete generated media matrices on every successful run. Upload compact logs and only the smallest reproducer on failure.
- Do not upload a source archive that duplicates the checked-out repository.
- Use short retention: 1 day for transient build outputs, 14 days for the small six-tag AVI fixture set (needed by targeted DirectShow-only validation), and 3 days for test/preview packages and failure logs. Release assets belong in GitHub Releases, not indefinite Actions artifacts.
- Use unique artifact names only when matrix jobs need separate outputs; otherwise avoid creating many near-identical names.
- Before deleting artifacts, list and review the selection. Keep the newest three artifacts per name as a conservative initial cleanup policy. Delete older artifacts only after confirming the newest packages/fixtures remain available.
- The cleanup helper defaults to dry-run and requires explicit `-Apply` plus typing `DELETE` to delete. It uses the GitHub CLI and Actions write permission. By default it only touches `development`; artifacts from `master` and other branches are preserved.

### Initial cleanup procedure

From a clone of this repository, with GitHub CLI authenticated and Actions write permission:

```powershell
gh auth status
gh repo set-default arubinosalamander/OggVorbisCodecforMSACM-modernization
pwsh -NoProfile -File .github/scripts/prune-actions-artifacts.ps1
```

Review the counts and names. If the selection is correct:

```powershell
pwsh -NoProfile -File .github/scripts/prune-actions-artifacts.ps1 -Apply
```

To retain more than three artifacts per name:

```powershell
pwsh -NoProfile -File .github/scripts/prune-actions-artifacts.ps1 -KeepPerName 5
```

The script never deletes workflow runs or releases. Artifact deletion is irreversible; the dry-run is mandatory. The apply mode also requires typing `DELETE` at the confirmation prompt.

## Workflow run-history cleanup

Workflow-run history is handled separately from artifacts because deleting a run also removes its logs and any artifacts still attached to it.

- Scope cleanup to `development`; do not prune `master`, release-tag, or unrelated branch history.
- Keep the newest 20 completed runs per workflow on the selected branch.
- Keep every in-progress run.
- Additionally pin every run ID linked from local Markdown files and issues #2/#3. Update those records before pruning if a run is an important regression baseline.
- Review the dry-run output. Only delete older completed runs after artifact cleanup and after confirming the pinned references cover the important regression evidence.
- The helper defaults to dry-run and requires `-Apply` plus typing `DELETE`.

From the repository root:

```powershell
pwsh -NoProfile -File .github/scripts/prune-actions-runs.ps1
```

If the selection is correct:

```powershell
pwsh -NoProfile -File .github/scripts/prune-actions-runs.ps1 -Apply
```

The run-history helper reads issues #2 and #3 and all repository Markdown (including docs/project/PROJECT-STATUS.md and root AGENTS.md) to protect linked run IDs. It does not delete active runs or runs on other branches. A hosted read-only audit is available in [actions-history-audit.yml](../../.github/workflows/actions-history-audit.yml); it runs on helper changes or manual dispatch, prints the complete candidate list, and never deletes runs. The audit must cover the full API history, not only the first 1,000 results.

## Upstream FFmpeg FATE validation

The OVCM-specific runtime matrix is maintained in this repository's Linux and
Windows workflows. See the [official FFmpeg FATE guide](https://www.ffmpeg.org/fate.html)
for upstream test-suite details. Upstream FATE is a separate regression suite and should be
run against the exact patched FFmpeg 9.1 source tree when validating a release
candidate or a change that affects shared FFmpeg behavior.

From the patched FFmpeg source directory:

```sh
make fate-list
```

This lists available regression targets without downloading the FATE sample
corpus. A full FATE run requires the external sample suite; keep it outside
the repository checkout and use an explicit path:

```sh
make fate-rsync SAMPLES=/path/to/fate-suite
make fate SAMPLES=/path/to/fate-suite
```

For higher assertion coverage, configure FFmpeg with
`--assert-level=2` before building. Run a focused subset by selecting exact
targets from `make fate-list` and prefixing each target with `fate-`.
Do not run `GEN=1` in validation jobs: that changes reference outputs instead
of checking them. Do not submit results to the upstream FATE aggregation
server as part of ordinary CI; local test logs are sufficient.

FATE does not replace the OVCM-specific six-tag tests: those verify legacy
WAVE tags, WAVEFORMATEX extra data, pseudo-CBR padding, AVI seeking, decoder
reset, truncated Ogg tails and CRC recovery, which upstream samples do not
necessarily cover.

## Implementation sequence

1. [x] Establish this policy and take a baseline inventory.
2. [x] Reduce artifact volume and set short retention periods.
3. [x] Remove duplicate/overlapping workflow triggers and unnecessary uploads: the standalone `directshow.yml` workflow was removed and its packaging step moved into the existing DirectShow test job; MFT no longer uploads duplicate bridge/source archives.
4. [x] Add concurrency cancellation and path-scoped jobs to patch check, Linux runtime, Windows package and MFT workflows.
5. [ ] Consolidate repeated toolchain/build work further and pass reusable build outputs between dependent jobs where safe.
6. [ ] Re-run affected Quick Check and targeted tests, then perform one Full Integration run against the optimized workflow graph.
7. [ ] Record post-cleanup workflow run count, duration, artifact count/size, and remaining duplication.

## Acceptance criteria

- Documentation-only changes do not start compile/test workflows.
- FFmpeg patch-only changes do not start MFT or DirectShow builds unless the changed interface is shared.
- DirectShow graph tests run once per intended Windows integration validation.
- Successful runs do not upload large diagnostic media matrices.
- Transient artifacts expire automatically and only a small, documented set remains downloadable.
- A full integration result is traceable to one commit SHA and a concise set of workflow runs.


## First consolidation pass (2026-12-24)

Implemented on `ffmpeg-integration`:

- Removed the separate `directshow.yml` workflow from both `ffmpeg-integration` and the default branch. The default-branch definition mattered because `workflow_run` triggers are loaded there. DirectShow preview packaging now uses the same tested build in `ffmpeg-windows-package.yml`.
- Narrowed `mf-transform.yml` to MFT and shared codec-library inputs. Removed the per-run source archive and duplicate FFmpeg bridge archive; the Windows FFmpeg package workflow already publishes the bridge alongside the executable.
- Linux seek diagnostics now upload only small log files, only on failure, with 3-day retention. The previous upload included generated WAV/AVI/Wave64 matrices and accounted for about 3.0 GiB across 91 artifacts.
- Set short retention for Windows test packages and DirectShow preview (3 days), failure-only CTest logs (3 days), and 14-day retention for the small six-tag AVI fixture set so DirectShow-only tests can reuse it.
- Added workflow concurrency cancellation for superseded pushes to patch-check, Linux runtime, Windows package and MFT workflows.
- Excluded this operations document from FFmpeg build triggers so policy edits do not launch full builds.
- Added `.github/scripts/prune-actions-artifacts.ps1` and `.github/scripts/prune-actions-runs.ps1` for separate dry-run-first artifact and workflow-history cleanup. It defaults to dry-run, targets only `ffmpeg-integration`, and retains the newest three artifacts per name. Current inventory: 1,010 artifacts on `ffmpeg-integration` (9.70 GiB) and 26 on `master` (~15 MiB). It leaves 24 branch artifacts and selects 986 branch artifacts (~9.33 GiB) for deletion; all `master` artifacts are untouched. Review the live dry-run output before using `-Apply` and type `DELETE` at the confirmation prompt.

The initial inventory is historical. Live inventory checked 2026-12-24: 67 unexpired artifacts total (486,909,560 bytes, ~464.4 MiB): 39 on ffmpeg-integration (469,038,327 bytes) and 28 on master (17,871,233 bytes). The artifact helper does not delete workflow run history; use the separate run-history procedure below only after reviewing the protected run references. Workflow run history is not deleted by the artifact helper. Run #232 completed its package build but its six generated-AVI DirectShow tests failed with `0x80040207`; retain it as failure evidence. Run #233 is a redundant package run started before the new concurrency policy; cancel #233 manually. Windows #239 is validating the latest full-integration workflow, and targeted DirectShow run #1 is diagnosing the generated-AVI graph setup.


## Validation after first consolidation pass

- Patch Check #264 passed after workflow edits: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51596862040
- MFT #464 passed after its trigger/package reduction: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51596741300
- Optimized Windows package #239 is running: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51598094073
- Optimized Linux runtime #337 passed: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51596871052
- Windows #232 passed package/runtime and is running the DirectShow graph test; retain it as source-fix evidence. Windows #233 is redundant and should be cancelled manually. Keep #236 as the optimized Windows validation.
- The old standalone DirectShow workflow run #187 failed while attempting to download fixtures. Its definition has been removed from both branches. The replacement targeted workflow #1 is running against a recent fixture artifact; Windows package #239 is validating the updated full-integration workflow.

- DirectShow targeted workflow #1 is running without an FFmpeg rebuild: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51598100626
- Windows package #239 is running after the workflow split: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51598094073

## Execution environment and handoff (2026-12-24)

- The user has no local repository checkout. Do not instruct them to run repository-relative PowerShell scripts, git pull, or commands requiring a local clone. Artifact deletion is currently being performed by the user; do not assume completion until confirmed.
- Prefer the GitHub connector for repository inspection, edits, workflow logs and issue updates. If a repository script must run, arrange a GitHub-hosted workflow or another explicitly available remote execution path rather than assuming a local checkout. Confirm destructive operations separately.
- Record this constraint in future handoffs. After the user completes artifact deletion, verify remaining counts and bytes through available remote capabilities; do not infer them from the dry-run.


## Workflow-run history audit (2026-12-24)

- Hosted dry-run [#5 / 51612980536](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612980536) completed successfully. It enumerated 1,274 workflow runs on ffmpeg-integration across 33 date-range queries (1,271 completed, 3 active), found 29 run IDs pinned from repository Markdown and issues #2/#3, and selected 1,141 older completed runs under the keep-newest-20-per-workflow policy.
- Candidate counts: FFmpeg patch check 244; FFmpeg Linux runtime 312; FFmpeg Windows package 213; MFT Windows x64 323; DirectShow Windows x64 44; legacy DirectShow workflow path 5.
- The complete 1,141-ID selection is in the audit run log. This was read-only: no workflow runs were deleted. Deletion remains a separate, approval-gated operation because it also removes logs and remaining run artifacts.
- The first audit's 1,000-result cap was corrected by recursive created-date windows and per-window result-count validation. Do not use the earlier 874-candidate partial selection.


The artifact helper now protects artifacts belonging to active runs and runs referenced from repository Markdown or issues #2/#3, excludes expired artifacts, and prints every selected artifact ID. The combined hosted audit workflow runs both history and artifact retention in dry-run mode only.


## Combined retention audit result (2026-12-24 15:26 UTC)

- [Hosted audit #7 / 51614336845](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51614336845) succeeded. Stable history snapshot: 1,279 branch runs, 1,278 completed, 1 active, 33 pinned, and 1,143 candidates under the keep-newest-20-per-workflow policy. Full candidate IDs are in the run log.
- Artifact snapshot: 45 unexpired feature-branch artifacts; 20 protected because their runs are active or referenced by repository Markdown/issues; 4 candidates (~0.16 MiB). Master's 28 artifacts were excluded.
- This is dry-run only. No workflow runs or artifacts were deleted. Require explicit approval before any irreversible cleanup.


## Live inventory refresh (2026-12-24 15:56 UTC)

- Current live inventory: 89 unexpired artifacts / 569,387,513 bytes total; feature branch 61 / 551,516,280 bytes; master 28 / 17,871,233 bytes.
- This is newer than combined dry-run audit #7's 73-artifact snapshot. No deletion has been performed. Re-run the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 16:08 UTC)

- Current live inventory: 94 unexpired artifacts / 616,348,877 bytes total; feature branch 66 / 598,477,644 bytes; master 28 / 17,871,233 bytes.
- This is newer than combined dry-run audit #7's 73-artifact snapshot. No deletion has been performed. Re-run the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 16:25 UTC)

- Current live inventory: 98 unexpired artifacts / 616,519,135 bytes total; feature branch 70 / 598,647,902 bytes; master 28 / 17,871,233 bytes.
- Branch run count: 1,316. No workflow runs or artifacts were deleted. The combined dry-run audit #7 is older than this inventory; rerun the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 16:34 UTC)

- Current live inventory: 100 unexpired artifacts / 616,841,760 bytes total; feature branch 72 / 598,970,527 bytes; master 28 / 17,871,233 bytes.
- Branch run count: 1,317. No workflow runs or artifacts were deleted. Rerun the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 16:44 UTC)

- Current live inventory: 101 unexpired artifacts / 616,003,071 bytes total; feature branch 73 / 599,131,838 bytes; master 28 / 17,871,233 bytes.
- Branch run count: 1,318. No workflow runs or artifacts were deleted. Re-run the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 16:54 UTC)

- Current live inventory: 104 unexpired artifacts / 663,477,504 bytes total; feature branch 76 / 645,606,271 bytes; master 28 / 17,871,233 bytes.
- Branch run count: 1,324. No workflow runs or artifacts were deleted. Re-run the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 16:58 UTC)

- Current live inventory: 105 unexpired artifacts / 663,638,777 bytes total; feature branch 77 / 645,767,544 bytes; master 28 / 17,871,233 bytes.
- Branch run count: 1,326. No workflow runs or artifacts were deleted. Re-run the hosted dry-run before any future retention decision.


## Live inventory refresh (2026-12-24 17:03 UTC)

- Actions artifacts: 107 unexpired, 663,961,407 bytes total. `ffmpeg-integration`: 79 artifacts / 646,090,174 bytes; `master`: 28 / 17,871,233 bytes. Inventory was fetched across both API pages. No artifacts or workflow runs were deleted.
- `ffmpeg-integration` workflow-run count: 1,326. The run-history policy and artifact-retention rules remain unchanged; no history pruning was performed.


## Live inventory refresh (2026-12-24 UTC, after full package artifact upload)

- Actions artifacts: 111 unexpired, 710,919,025 bytes total. `ffmpeg-integration`: 83 artifacts / 693,047,792 bytes; `master`: 28 / 17,871,233 bytes. Inventory was fetched across both API pages.
- `ffmpeg-integration` workflow-run count: 1,333. No artifacts or workflow runs were deleted. The 3-per-name artifact and 20-completed-runs-per-workflow policies remain unchanged.


## Live inventory refresh (2026-12-24 UTC, after moving-picture preview and full-package uploads)

- Actions artifacts: 115 unexpired, 757,411,945 bytes total. `ffmpeg-integration`: 87 artifacts / 739,540,712 bytes; `master`: 28 / 17,871,233 bytes. Inventory was fetched across both API pages.
- `ffmpeg-integration` workflow-run count: 1,335. No artifacts or workflow runs were deleted; the existing retention policy remains unchanged.


## Security and workflow quality baseline (2026-12-25)

- Added `.github/dependabot.yml` on ffmpeg-integration to check GitHub Actions dependencies weekly (Tuesday, 05:00 Asia/Tokyo). Dependabot reads configuration from the default branch, so this schedule becomes active only after the file is merged to master. The repository's third-party actions currently use major-version tags rather than immutable SHAs; Dependabot can keep those references current after merge. SHA pinning remains a separate hardening option, but if adopted it must be paired with automated updates.
- The advanced CodeQL workflow runs [51641575951](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641575951) and [51641898061](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641898061) both extracted 92/93 C files and 57/57 C++ files and uploaded SARIF, but GitHub rejected the results because default setup is already enabled: `CodeQL analyses from advanced configurations cannot be processed when the default setup is enabled`. The custom `.github/workflows/codeql.yml` was removed to eliminate the configuration conflict. The second old-commit run also emitted the Node.js 20 deprecation warning for checkout@v4; all active workflow references have since been migrated to Node 24-compatible action versions. CodeQL also logged an internal diagnostic while processing cpp/redundant-null-check-simple; this was separate from the SARIF upload rejection. Rely on the existing default setup and review its results in GitHub Security → Code scanning. The current connector cannot read the alert endpoints or repository Security settings.
- Added `SECURITY.md` on ffmpeg-integration with private vulnerability reporting guidance; it becomes the published repository policy after merge to master. Confirm in repository Settings that private vulnerability reporting is enabled; that setting could not be read through the available GitHub connector.
- Explicit `contents: read` token permissions were added to `ffmpeg-patch-check.yml` and `ffmpeg-runtime-linux.yml`. Other workflows already had read-only permissions except the release workflow, which correctly requires `contents: write` to publish GitHub Releases.
- Resolved the observed Node.js 20 deprecation warning by upgrading first-party actions to Node 24-compatible majors: checkout v7, setup-python v7, upload-artifact v7, download-artifact v8, github-script v8; upgraded softprops/action-gh-release to v3. `msys2/setup-msys2@v2` was already on Node 24. Action major versions are managed by Dependabot.
- Live Code Scanning, Dependabot and secret-scanning alert endpoints are not available through the current connector. Their current alert counts, enabled state and any repository Security and quality dashboard warnings remain unverified. Do not report these as clear.
- The FFmpeg patch check after the permission change passed in [run 51641551204](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641551204). Linux runtime validation [51641556832](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641556832) is still running.

## Live inventory refresh (2026-12-25)

- Actions artifacts: 117 unexpired / 757,735,126 bytes total; feature branch 89 / 739,863,893 bytes; master 28 / 17,871,233 bytes.
- Feature-branch workflow-run count: 1,338. No artifacts or workflow runs were deleted.


## Node.js Actions runtime migration (2026-12-25)

- The first CodeQL job emitted a Node.js 20 deprecation warning for actions/checkout@v4. All workflow references have now been upgraded to Node 24-compatible releases: checkout@v7, setup-python@v7, upload-artifact@v7, download-artifact@v8, github-script@v8, and softprops/action-gh-release@v3. The existing msys2/setup-msys2@v2 action already declared node24.
- The migration triggers fresh Actions validation: patch check [51642063641](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642063641) passed with no Node.js 20 deprecation warning in its log; Linux runtime [51642072548], Windows package [51642081482], MFT [51642089227], DirectShow [51642056248], and retention audit [51642048252] were still running at the latest check.


## Retention dry-run refresh after recent CI uploads (2026-12-25)

- Hosted audit [51642048252](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642048252) succeeded in dry-run mode. It enumerated 1,343 feature-branch workflow runs across 33 date windows: 1,340 completed, 3 active, 56 pinned from documentation/issues, and 1,186 older completed candidates under the keep-newest-20-per-workflow rule.
- Artifact inventory in that audit: 90 feature-branch artifacts / 118 across the repository; 45 protected by active or pinned runs; 20 candidates (~0.05 GiB). No artifacts or workflow runs were deleted.
- The candidate list is an audit artifact only. Re-run the dry-run immediately before any cleanup and review every selected ID. Do not delete without explicit approval.


## Node 24 migration validation update (2026-12-25)

- FFmpeg patch-check [51642063641](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642063641) passed with no Node.js 20 deprecation warning.
- Linux runtime [51642072548](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642072548) passed the bridge test, six-tag WAV/Wave64/AVI round trips and seek matrices, 22.05 kHz mono/legacy-rate tests, and non-seekable pipe decoding. PCM comparison logs reported zero mean absolute error and zero frame shift for pipe captures. The build emitted compiler warnings in upstream FFmpeg libavcodec/vlc.c and a shallow-tag resolution warning, but the build and all tests completed successfully. No Node.js 20 deprecation warning was emitted.
- MFT [51642089227](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642089227) and retention audit [51642048252](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642048252) also passed after the action migration. Windows package [51642081482] and targeted DirectShow [51642056248] remain in progress.


## Repository governance visibility (2026-12-25)

- The repository rulesets API returned an empty list. This means no repository-level rulesets were visible at the time of inspection; it does not establish that all branch protections are absent.
- Branch-protection reads for both master and ffmpeg-integration returned HTTP 403 to the connected GitHub integration. Required reviews, status checks, force-push restrictions and deletion protections therefore remain unverified.
- Workflow action references are now major-version tags (all verified JavaScript actions use Node 24), not immutable commit SHAs. Dependabot is configured to keep major references current. Full-SHA pinning and enforcement remain an optional hardening task requiring a deliberate policy decision.


## CodeQL branch coverage caveat (2026-12-25)

- The CodeQL upload error confirms that repository default setup is enabled, but no CodeQL check-run was visible on the recent ffmpeg-integration commits inspected (for example, the commit used by Linux run 51642072548 only showed the linux-runtime check).
- GitHub default setup normally scans the default branch and protected branches. The branch-protection endpoints for master and ffmpeg-integration return 403 to this connector, so it is not possible to confirm whether ffmpeg-integration is included in the default setup's protected-branch coverage.
- Therefore do not assume this feature branch has CodeQL coverage yet. Verify the CodeQL status for master and configure the intended feature-branch coverage through repository Security settings or a pull request before treating this branch as scanned.


## MSYS2 MINGW64 deprecation remediation (2026-12-25)

- Windows package run [51642081482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642081482) passed its package build and portable-package smoke test, but emitted a real MSYS2 deprecation warning: MINGW64 is being phased out and leaf packages are being dropped. This is not a Node.js warning.
- Migrated .github/workflows/ffmpeg-windows-package.yml to UCRT64: msystem UCRT64, UCRT64 package names (mingw-w64-ucrt-x86_64-*), and runtime DLL discovery under /ucrt64/bin. The new UCRT64 integration run is [51644067149](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51644067149); it supersedes the previous MINGW64 workflow attempt, whose DirectShow job had not yet started.
- This follows the official [MSYS2 deprecation guidance](https://www.msys2.org/news/) and [package naming documentation](https://www.msys2.org/docs/package-naming/). The package build and full DirectShow matrix must pass on UCRT64 before treating the migration as complete.


## Post-migration validation progress (2026-12-25)

- Node 24-upgraded targeted DirectShow run [51642056248](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642056248) passed all seven graph seek/Stop-Run/segment-stop tests and all six moving-picture A/V sync tests. Every segment-stop PCM capture matched the full-decode baseline prefix; A/V start deltas were zero, end deltas remained within 80 ms, and no Node.js 20 deprecation warning appeared.
- UCRT64 Windows integration run [51644067149](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51644067149) passed MSYS2 setup, bridge build/tests, FFmpeg fetch/patch/build, and portable package assembly; the portable runtime test is still running. The MINGW64 deprecation warning should be eliminated by UCRT64; confirm from the completed job log before closing this warning.


## Default CodeQL scan verified on master (2026-12-25)

- The repository-managed default CodeQL workflow [run 51622269084](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51622269084) completed successfully on master. Both Analyze (c-cpp) and Analyze (actions) jobs succeeded and each uploaded SARIF results successfully.
- The C/C++ job logged an internal query-processing diagnostic for cpp/redundant-null-check-simple but still exported and uploaded SARIF and recorded a successful outcome. This is a tool/query diagnostic, not by itself a confirmed code vulnerability; review the CodeQL tool status if it persists.
- This confirms that CodeQL default setup is functioning on the default branch. The two CodeQL check runs reported zero check annotations; that is not equivalent to proving zero Security-tab alerts. No CodeQL check-run was visible on the recent ffmpeg-integration commits inspected, so feature-branch coverage is still not established. Actual alert counts and individual alert details remain inaccessible through the current connector.


## UCRT64 integrated validation and Code Scanning access (2026-12-25)

- UCRT64 integration [51644067149](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51644067149): Windows package job passed, including FFmpeg build, portable package assembly, and the portable smoke test with MSYS2 runtime PATH removed. The DirectShow job failed 13/14 CTests; only `directshow_graph_seek_6770` failed Stop/Run PCM alignment by 2,048 frames against the 1,024-frame bound. All six moving-picture A/V tests passed, including 6770. The video pin's expected ConnectDirect failure is followed by successful audio connection and is not the cause.
- Root cause identified in code path: DirectShow's resume branch called `Decoder::reset_for_seek(false)`, which unconditionally recreated Vorbis DSP/block state despite comments saying overlap was preserved. Added `Decoder::resume_from_segment()` to reset Ogg transport while preserving live Vorbis synthesis overlap and granule mapping; `filter.cpp` now calls it for resume. See issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4), commits `1c92160a4c00fb5d4f6f68d895d629564d99d0d7` and `5bd31b7b2844ff8882e824eb3414246f335fd1fb`. Validation is pending in targeted DirectShow run [51649114529](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649114529), MF run [51649106662](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649106662), Linux run [51649106534](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649106534), and Windows package run [51649106438](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649106438). Do not relax the 1,024-frame assertion.
- UCRT64 run logs show `MSYSTEM: UCRT64`, toolchain paths under `/ucrt64/bin`, and no MSYS2 MINGW64 phase-out/deprecation warning. The package job is green; the FFmpeg configure banner still labels the target C library `mingw64`, which is not itself evidence that the deprecated MSYS2 MINGW64 environment was used.
- Code scanning: GitHub's supported endpoint is `GET /repos/{owner}/{repo}/code-scanning/alerts`; it requires repository permission `Code scanning alerts: read` (or classic PAT `security_events` scope). The current GitHub connector explicitly rejects this endpoint as an unsupported URL before making a GitHub API request, so this is a connector limitation, not a confirmed GitHub 403 or missing repository permission. The browser UI is available at [Security → Code scanning](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/security/code-scanning). Default CodeQL run [51622269084](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51622269084) passed both C/C++ and Actions analysis and uploaded SARIF; zero check annotations must not be interpreted as zero Security alerts. Feature-branch CodeQL coverage remains unverified.


### How to inspect Code Scanning alerts

1. Open the repository [Security → Code scanning](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/security/code-scanning) page while signed in with repository security access.
2. Review the Open alerts list, then filter by tool (CodeQL), severity, and branch. Do not infer alert count from Actions check annotations or from successful SARIF upload.
3. For automation, call `GET /repos/arubinosalamander/OggVorbisCodecforMSACM-modernization/code-scanning/alerts?per_page=100`; add `&ref=refs/heads/ffmpeg-integration` to request the feature branch. Paginate if the response includes more than 100 alerts. Fine-grained GitHub App/PAT access requires repository permission `Code scanning alerts: read`; classic PAT uses `security_events` (public-only access may use `public_repo`).
4. The current ChatGPT GitHub connector rejects this endpoint as unsupported before issuing the request. This is a connector allowlist limitation; it does not establish whether the caller's GitHub repository permission is sufficient or whether alerts exist.


## Immutable GitHub Actions references (2026-12-25)

Pinned every external action used by the repository's workflows to the full commit SHA resolved from its current major-version tag, retaining the version in a comment for Dependabot and review:

- `actions/checkout@v7` → `3d3c42e5aac5ba805825da76410c181273ba90b1`
- `actions/github-script@v8` → `ed597411d8f924073f98dfc5c65a23a2325f34cd`
- `actions/download-artifact@v8` → `9000827ccba6bdab643e8b6fd33ac0654aef8333`
- `actions/upload-artifact@v7` → `cf430e030ddbb5b0abf93d22962f4752f3646cd9`
- `actions/setup-python@v7` → `6d4fd22b20465ccc0f7354476588e8df7c9ca0e0`
- `msys2/setup-msys2@v2` → `44f5200f40cc9c28b5d3fdc83540783f92d61f5e`
- `softprops/action-gh-release@v3` → `b8fc24e13ab96efed5a0dd7ec0e96411a26065e3`

Updated all seven workflow files: `actions-history-audit.yml`, `directshow-targeted.yml`, `ffmpeg-patch-check.yml`, `ffmpeg-runtime-linux.yml`, `ffmpeg-windows-package.yml`, `mf-transform.yml`, and `release.yml`. A complete tree audit found zero remaining non-SHA-pinned `uses:` references. Dependabot's weekly GitHub Actions ecosystem updates remain enabled. Verification runs [51650125246](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650125246), [51650133351](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650133351), and [51650140720](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650140720) are pending/queued.


## Latest retention dry-run inventory (2026-12-25)

- Workflow history audit [51650401639](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650401639) succeeded in dry-run mode: 1,359 branch runs found (1,354 completed, 5 active), 71 run IDs protected by documentation/issues and active references, 1,194 old completed runs selected under the keep-newest-20-per-workflow policy. **Nothing was deleted.** The full candidate list is in the job log for review.
- Artifact dry-run in the same run: 100 artifacts on the feature branch (128 repository-wide), 46 unexpired artifacts totaling 0.84 GiB, 54 protected artifacts, and 21 eligible artifacts (0.05 GiB) selected under the keep-newest-3-per-name policy. **Nothing was deleted.**


### Default CodeQL branch coverage

GitHub Default setup runs on pushes to the default branch and protected branches, and on pull requests targeting the default/protected branches. It does not automatically scan every arbitrary feature branch on every push. The repository default branch is `master`; `GET /branches/ffmpeg-integration/protection` returned 403 `Resource not accessible by integration`; therefore whether `ffmpeg-integration` is protected could not be verified. Therefore, the successful master CodeQL run proves master analysis is active, but does not prove that this feature branch is scanned. To get PR coverage, open a pull request targeting master; to get push coverage, the branch must be protected or a separate supported advanced setup must be configured. Do not re-add the conflicting custom CodeQL workflow while Default setup remains enabled. [GitHub default setup coverage rules](https://docs.github.com/en/code-security/concepts/code-scanning/setup-types).


## MFT linker warning cleanup (2026-12-25)

- The latest MFT build [51654410962](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654410962) passed all four CTests, including all-mode codec roundtrip, FFmpeg bridge CRC/truncated-tail regression, MFT host, and CLI help. COM registration and unregistration smoke tests also passed.
- The build previously emitted MSVC LNK4104 warnings for the four standard COM server exports in `mf-transform/src/vorbis_mf.def`. Marked those exports `PRIVATE` (still exported by the DLL, omitted from the import library). The latest build produced zero LNK4104 warnings and retained successful regsvr32 registration/unregistration.
