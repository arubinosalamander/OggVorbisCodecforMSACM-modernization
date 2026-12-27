# CI and Actions operations policy

Tags: CI, MNG, SCP | Owner: `docs/project/CI-OPERATIONS.md` | Updated: 2026-12-27

This document defines current CI behavior and policy. It is not a run diary. GitHub Actions is the source of truth for live run state; link relevant run IDs from the project hand-off.

## Current workflow map

| Workflow | Responsibility |
|---|---|
| `.github/workflows/release.yml` | Component-aware coordinator, release package assembly, explicit corpus refresh/validation, full tag qualification; PRs to `master`, `master` pushes, tags, and manual dispatch only (no duplicate `development` push run) |
| `.github/workflows/mf-transform.yml` | Targeted MFT/CLI build and tests |
| `.github/workflows/directshow-targeted.yml` | Isolated DirectShow graph/seek/A/V validation for both baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll` targets on relevant development pushes or manual dispatch; full package gate remains owned by `release.yml` |
| `.github/workflows/ffmpeg-windows-package.yml` | Manual-only isolated FFmpeg Windows package/runtime matrix; automatic package gate is owned by `release.yml` |
| `.github/workflows/ffmpeg-runtime-linux.yml` | Automatic Linux runtime matrix on relevant PRs targeting `master`, pushes to `master`, and manual dispatch. Development pushes are excluded because PR validation covers those changes; this avoids duplicate runs. |
| `.github/workflows/ffmpeg-copy.yml` | FFmpeg stream-copy regressions |
| `.github/workflows/ffmpeg-patch-check.yml` | Automatic push-only patch application/idempotency and targeted compile checks plus manual dispatch |
| `.github/workflows/ffmpeg-fate.yml` | Manual-only isolated FATE qualification; automatic FATE is part of release/tag validation |
| `.github/workflows/docs-check.yml` | Markdown lint and documentation checks on relevant PRs, `master` pushes, and manual dispatch; no duplicate `development` push run |
| `.github/workflows/tone-validator-self-test.yml` | Validator self-test on relevant PRs, `master` pushes, and manual dispatch; no duplicate `development` push run |
| `.github/workflows/wav-seek-diagnostics.yml` | Manual-only temporary parser diagnostic copies; not fidelity fixtures |
| `.github/workflows/actions-history-audit.yml` | Read-only workflow-run/artifact retention audit |
| `.github/workflows/acm-seek-experiment.yml` | Isolated x86 ACM baseline/START build and six-tag direct-DriverProc replay plus PCM-fidelity comparison on manual dispatch only; never registers, installs, or packages a driver |

## Validation scope

- Documentation-only changes must not trigger product builds.
- Component-only changes run only the affected component gates. Shared codec/dependency changes run every affected consumer.
- `test-data/**` changes trigger corpus integrity validation and the component consumer matrix. Ordinary component CI consumes the immutable committed corpus and does not regenerate it.
- Release tags always run all three package/test jobs, FATE, and final package validation.
- DirectShow tests must not depend on FFmpeg package artifacts.
- Both standalone DirectShow validation and the coordinated release gate use `ctest --parallel 6`; the graph tests are separate processes and read the shared fixture corpus without modifying it.
- A test against a temporary normalized WAV is evidence only for that normalized input; it does not establish compatibility with the unchanged canonical file.
- Do not infer DirectShow or ACM behavior from FFmpeg CLI/API tests, or vice versa.

## Canonical test-data policy

The shared corpus contains `wav/input.wav`, six compressed WAVE fixtures, six video+audio AVI fixtures, and `manifest.json`. Every consumer reads the committed files unchanged.

DirectShow WAVE Parser diagnostics may create temporary copies under the build directory with `nAvgBytesPerSec` normalized against a trustworthy PCM duration. Never write those copies back into `test-data/` or package them as canonical fixtures.

Only the explicit `refresh_test_data` maintenance path may regenerate the corpus. It must use the pinned FFmpeg authoring build, regenerate all expected files, validate RIFF/Ogg structure and hashes, update the manifest, commit the complete corpus, and start a fresh consumer-validation run. Never remove the previous corpus until the replacement has passed validation.

## Build and dependency cache policy

- FFmpeg is pinned to upstream commit `74e4393595cf2b5857f0da925c4e0dd74ea306e` (9.1). Linux and Windows cache a bare Git object database by exact commit, then create clean worktrees and apply OVCM-owned patches. Do not commit a second full FFmpeg source tree.
- Linux/MinGW compilation uses `ccache`; MSVC DirectShow/BaseClasses use `sccache` with Ninja. Unchanged translation units can be reused; changed source or compiler arguments invalidate the corresponding cache key. Configure, linking, packaging, and tests still execute.
- Windows FFmpeg jobs use `msys2/setup-msys2` package caching. Package metadata is checked and only missing/outdated packages are fetched; cached package archives avoid repeated downloads. Keep the package list explicit.
- DirectShow BaseClasses source is cached by immutable revision; `sccache` handles recompilation.
- Cache restore/save must preserve fetched sources and compiled objects even if later tests fail. Report actual hit/miss statistics; do not claim savings from cache configuration alone.
- Measured reuse: DirectShow coordinated Windows run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) reported 59/59 sccache hits (100%). FFmpeg Linux run [51908355425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51908355425) reported 252/324 calls cacheable (77.78%). Windows FFmpeg standalone package run [51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579) reported 64/84 ccache calls cacheable (76.19%); coordinated package run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) reported 84/108 cacheable calls (77.78%). These are observed figures for those exact runs/toolchains.

## Triggers, concurrency and run history

- Workflows listening to both `push` and `pull_request` key concurrency by the PR head repository/branch. This prevents the same branch update from compiling twice for push and PR synchronize events.
- On a code PR whose component gates have already passed, use `[docs-only]` as the commit-subject prefix for documentation-only follow-ups. The release coordinator skips product packages for that PR synchronize event; do not use the marker for mixed changes or before code validation has passed. Active package runs are allowed to finish; only the newest pending run is retained.
- Preserve active runs and linked artifacts. Do not delete runs, artifacts, releases, branches, or issues without explicit approval and a reviewed selection.
- The history-audit workflow is read-only by default. A dry run must enumerate candidates and protections before any separately authorized deletion.
- Keep workflow `uses:` references pinned to immutable commit SHAs. Dependabot may propose updates; review action runtime compatibility and all affected workflows.

## Security and supply-chain checks

- Keep CodeQL/default code scanning configuration authoritative; do not add a competing workflow without first checking the repository's active scanning setup.
- Keep dependency provenance, license/NOTICE staging, and package manifests aligned across all three product ZIPs.
- Do not treat a successful build as a license or security audit. Record unverified legal/security questions separately.
- Vulnerability reporting and supported-version policy live in root `SECURITY.md`; license scope and original ACM attribution live in `docs/legal/`.

## Failure triage

1. Identify the exact failed step and source SHA before changing code.
2. Separate source/build failures, package assembly failures, fixture/header-validator assumptions, and runtime behavior failures.
3. Continue through all fixture tags where safe; aggregate per-fixture failures instead of failing on the first item.
4. Preserve failing logs/artifacts when they explain a regression. Put detailed one-off diagnostics in `docs/development/history/`; promote only the current conclusion here or in the owning design document.
5. After a fix, rerun the smallest affected gate, then the coordinated release gate when shared/package behavior is affected.

## Related documents

- [Project hand-off](PROJECT-STATUS.md)
- [Local test commands](LOCAL-TEST-COMMANDS.md)
- [Development document taxonomy](../development/README.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
