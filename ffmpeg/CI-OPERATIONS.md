# CI and Actions operations policy

Last updated: 2026-12-24
Scope: `ffmpeg-integration`

This document is the operating procedure for keeping CI useful, fast, and understandable. The goal is to preserve meaningful coverage while avoiding redundant builds, excessive run history, and unbounded artifact storage.

## Baseline inventory (2026-12-24)

The branch contains six workflow definitions:

| Workflow | Purpose | Initial assessment |
|---|---|---|
| `ffmpeg-patch-check.yml` | Patch application/idempotency and adapter translation-unit compile | Quick Check; keep |
| `ffmpeg-runtime-linux.yml` | Full Linux FFmpeg build and runtime matrix | Full Integration; run only for relevant source changes or explicit validation |
| `ffmpeg-windows-package.yml` | Windows FFmpeg build/runtime package and embedded DirectShow six-tag graph test | Full Windows Integration; expensive |
| `directshow.yml` | Builds/tests and packages DirectShow after the Windows package workflow | Potential duplicate DirectShow build/test; review consolidation |
| `mf-transform.yml` | MFT build/test and packages MFT/bridge/source archives | Broad path filter currently overlaps FFmpeg/DirectShow work; narrow trigger and remove redundant source archive |
| `release.yml` | Tag-triggered release build and publication | Release-only; keep |

At inventory time GitHub reported 1,478 workflow runs and 1,032 artifacts. The artifact list contained eight artifact names. Largest accumulated groups were:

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
- Review `directshow.yml` against the `directshow-six-tag` job embedded in `ffmpeg-windows-package.yml`. Consolidate the graph-test build so it runs once; retain a separate packaging step only if a distinct distributable is required.
- Narrow `mf-transform.yml` so FFmpeg patch-only edits do not automatically rebuild the MFT. Keep only paths required to compile/test/package the MFT and bridge.
- Add workflow-level concurrency groups with `cancel-in-progress: true` for superseded pushes on the same branch, except release jobs and any run whose artifacts are still required by a downstream workflow.
- Prefer one orchestrating integration workflow with dependent jobs over separate push-triggered workflows that repeat checkout, toolchain setup, and compilation.
- Keep manual dispatch for expensive full integration runs. Do not use manual dispatch as a substitute for targeted automatic checks.

## Artifact policy

Artifacts are temporary CI outputs, not a second source repository.

- Keep only artifacts required by a downstream job, short-lived diagnostics needed to investigate failures, and the most recent few downloadable test packages.
- Do not upload complete generated media matrices on every successful run. Upload compact logs and only the smallest reproducer on failure.
- Do not upload a source archive that duplicates the checked-out repository.
- Use short retention: 1–3 days for transient build/fixture outputs; up to 7 days for diagnostics or preview packages. Release assets belong in GitHub Releases, not indefinite Actions artifacts.
- Use unique artifact names only when matrix jobs need separate outputs; otherwise avoid creating many near-identical names.
- Before deleting artifacts, list and review the selection. Keep the newest three artifacts per name as a conservative initial cleanup policy. Delete older artifacts only after confirming the newest packages/fixtures remain available.
- The cleanup helper defaults to dry-run and requires explicit `-Apply` to delete. It uses the GitHub CLI and Actions write permission.

### Initial cleanup procedure

From a clone of this repository, with GitHub CLI authenticated and Actions write permission:

```powershell
gh auth status
gh repo set-default arubinosalamander/OggVorbisCodecforMSACM-modernization
./.github/scripts/prune-actions-artifacts.ps1
```

Review the counts and names. If the selection is correct:

```powershell
./.github/scripts/prune-actions-artifacts.ps1 -Apply
```

To retain more than three artifacts per name:

```powershell
./.github/scripts/prune-actions-artifacts.ps1 -KeepPerName 5
```

The script never deletes workflow runs or releases. Artifact deletion is irreversible; the dry-run is mandatory.

## Implementation sequence

1. Establish this policy and take a baseline inventory.
2. Reduce artifact volume and set short retention periods.
3. Remove duplicate/overlapping workflow triggers and unnecessary uploads.
4. Add concurrency cancellation and path-scoped jobs.
5. Consolidate repeated toolchain/build work and pass artifacts between dependent jobs.
6. Re-run the affected Quick Check and targeted tests, then perform one Full Integration run.
7. Update this document with measured run count, duration, artifact count/size, and any remaining duplication.

## Acceptance criteria

- Documentation-only changes do not start compile/test workflows.
- FFmpeg patch-only changes do not start MFT or DirectShow builds unless the changed interface is shared.
- DirectShow graph tests run once per intended Windows integration validation.
- Successful runs do not upload large diagnostic media matrices.
- Transient artifacts expire automatically and only a small, documented set remains downloadable.
- A full integration result is traceable to one commit SHA and a concise set of workflow runs.
