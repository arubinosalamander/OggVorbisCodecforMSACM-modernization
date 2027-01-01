# CI and Actions operations policy

# CI and Actions operations policy

Tags: CI, MNG, SCP | Owner: `docs/project/CI-OPERATIONS.md` | Updated: 2027-01-01

This document defines current CI behavior and policy. It is not a run diary. GitHub Actions is the source of truth for live run state; link relevant run IDs from the project hand-off.

## Current workflow map

| Workflow | Responsibility |
|---|---|
| `.github/workflows/product-release.yml` | Coordinated Windows x64 product packaging/validation for MFT/CLI, DirectShow, FFmpeg 9.1, and the combined Repair + Mode Converter ZIP. Path classifier selects affected product jobs; workflow-file/full-dispatch runs all package jobs. Also validates test-data and owns the explicit immutable-ACM corpus refresh path. |
| `.github/workflows/product-mf-transform-ci.yml` | Standalone MFT/CLI build, CTest, CLI encode/decode matrix and COM activation smoke checks on development pushes/manual dispatch. |
| `.github/workflows/product-directshow-ci.yml` | Standalone DirectShow graph, seek and A/V synchronization integration checks on development pushes/manual dispatch. |
| `.github/workflows/ffmpeg-linux-runtime-ci.yml` | FFmpeg 9.1 Linux runtime matrix for WAVE/Wave64/AVI/pipe, seek, presets and fixture fidelity. |
| `.github/workflows/ffmpeg-windows-test-package.yml` | Windows FFmpeg package/runtime validation on relevant `development` pushes and manual dispatch; builds process-local probes and tests all six FFmpeg-produced legacy tags through the immutable Vorbis.acm decoder before package validation. Not the canonical release ZIP coordinator. |
| `.github/workflows/ffmpeg-upstream-fate.yml` | Manual upstream FFmpeg FATE qualification. |
| `.github/workflows/repair-ci.yml` | Repair + Mode Converter CMake/CTest matrix on Windows and Ubuntu; Windows interop job validates five Repair output paths and all six Mode Converter directions with the immutable Vorbis.acm decoder through process-local probes. |
| `.github/workflows/experiments-acm-encoder-oracle.yml` | Historical behavior oracle using the exact immutable `legacy/vorbis.acm`; builds only process-local probes, never builds or installs the ACM source/driver. Runs 88-profile × six-tag encode/decode cross-compatibility checks. |
| `.github/workflows/experiments-codec-ci.yml` | Isolated RC3 experiment codec/MFT/CLI/FFmpeg bridge regression; not a product build or ACM driver build. |
| `.github/workflows/experiments-mode3-ci.yml` | Mode 3 header/profile experiment regression plus its separate isolated DirectShow graph build; both DirectShow CMake configurations use private normalized AVI copies. Triggers on `experiments/**`, `directshow/**`, and `test-data/**`. |
| `.github/workflows/product-acm-seek-diagnostics.yml` | Manual process-local historical ACM seek/reset diagnostics; no global registration or installation. |
| `.github/workflows/product-legacy-header-regeneration.yml` | Manual/narrow-trigger historical header regeneration diagnostics; outputs reports/artifacts and does not replace preserved source data. |
| `.github/workflows/upstream-ci.yml` | Isolated upstream libogg/libvorbis build and regression tests; future successor track, not a fifth product. |
| `.github/workflows/upstream-ffmpeg-ci.yml` | Isolated upstream-backed FFmpeg 9.1 integration runtime tests. |
| `.github/workflows/docs-validation.yml` | Markdown metadata, archive immutability and local-link checks. |
| `.github/workflows/security-codeql.yml` | CodeQL analysis for Actions, C/C++ and Python. |
| `.github/workflows/test-data-tone-validator-self-test.yml` | Tone-validator positive/negative calibration. |
| `.github/workflows/test-data-wav-seek-diagnostics.yml` | Manual WAVE Parser seek diagnostics using temporary normalized copies; not canonical fixtures. |
| `.github/workflows/ffmpeg-wav-stream-copy-test.yml` | Manual FFmpeg stream-copy regression diagnostics. |
| `.github/workflows/ffmpeg-patch-validation.yml` | Manual FFmpeg patch application/idempotency and targeted compile diagnostics. |
| `.github/workflows/maintenance-actions-retention-audit.yml` | Manual read-only Actions run/artifact retention audit. |
| `.github/workflows/product-release-recovery.yml` | Manual recovery/diagnostic workflow for product-release orchestration. |
| `.github/workflows/upstream-release.yml` | Upstream successor package validation/assembly; no automatic promotion to current products. |

## Validation scope

- `.github/workflows/product-release.yml` is the coordinated Windows x64 package/validation workflow. It runs on `development` pushes, PRs to `master`/`development`, and manual dispatch; its path classifier selects MFT/CLI, DirectShow, FFmpeg 9.1, and the combined Repair + Mode Converter package jobs. It also owns the explicit canonical corpus refresh operation.
- Standalone development-push gates are intentionally scoped: `product-mf-transform-ci.yml` for MFT/CLI, `product-directshow-ci.yml` for DirectShow, `repair-ci.yml` for Repair + Mode Converter (including immutable Vorbis.acm output acceptance for five Repair paths and six Converter directions), `experiments-acm-encoder-oracle.yml` for MFT/CLI cross-compatibility, `ffmpeg-linux-runtime-ci.yml` for Linux runtime/container integration, and `ffmpeg-windows-test-package.yml` for Windows FFmpeg-produced output acceptance through immutable Vorbis.acm. Do not infer that one component's pass validates another product.
- Manual diagnostics (ACM seek/reset, header regeneration, FFmpeg patch/stream-copy diagnostics, retention audits) are supplemental and are run only to answer a specific unresolved question. Full FFmpeg FATE is manual/tag qualification, not a routine component-push gate.
- Canonical corpus regeneration is never inferred from an ordinary test-data edit. The supported request path is `.github/workflows/product-release.yml` on `development`: dispatch with `refresh_test_data=true`, or update `test-data/legacy-acm-refresh.trigger` to request the same operation through the push classifier. The job builds only the isolated process-local ACM probe, loads the exact immutable `legacy/vorbis.acm`, encodes six compressed WAV fixtures, stream-copy muxes audio into AVI, validates provenance and hashes, commits the corpus, then starts consumer validation. It must not build, install, register, or modify the historical ACM.

- Documentation-only changes must not trigger product builds.
- Component-only changes run only the affected component gates. Shared codec/dependency changes run every affected consumer.
- `test-data/**` changes trigger corpus integrity validation and the component consumer matrix. Ordinary component CI consumes the immutable committed corpus and does not regenerate it.
- Release tags always run all four product deliverables' package/test jobs, FATE, and final package validation. Only after all required jobs succeed does `publish-release` create or update the Draft Release and attach the validated ZIPs; it does not publish the Release. The human operator reviews the Draft and performs the final Publish action.
- DirectShow tests must not depend on FFmpeg package artifacts.
- Both standalone DirectShow validation and the coordinated release gate use `ctest --parallel 6`; graph tests use private working copies of the shared fixtures. The private AVI copy moves duplicate Mode 2/3 and PLUS setup pages to unindexed JUNK so AVI's VBR byte clock measures timed audio pages; canonical `test-data/` files remain unchanged.
- A test against a temporary normalized WAV is evidence only for that normalized input; it does not establish compatibility with the unchanged canonical file.
- Do not infer DirectShow or ACM behavior from FFmpeg CLI/API tests, or vice versa.


- The coordinated MFT/CLI package gate validates MFT/CLI build, CTest, CLI WAVE encode/decode and COM activation. The separate immutable ACM oracle workflow loads `legacy/vorbis.acm` through process-local ACM Manager registration to test cross-compatibility; it does not use a source-built ACM as the compatibility oracle. The source-built EOF-drain variant is an isolated experiment and must be labelled separately. Never build `src/vorbisacm/vorbisacm.sln` as part of a product package workflow.

## Immutable ACM oracle and EOF behavior

- The oracle is the exact checked-in `legacy/vorbis.acm` binary (Git blob SHA `b3cbe91134df92b67f1201000778f98724c098a9`). Process-local probes may load it with `ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL`; no global registration or installation is permitted.
- The 88-profile source-built `OVCM_ACM_EOF_DRAIN` experiment is not the immutable binary. Exact-frame results from that variant must not be reported as old-binary decode results.
- The immutable decoder has observed EOF output differences: 45,632/48,000 frames for one 48-kHz stereo Q=1.0 Mode 1 one-second case (run 53089773110), and 526,912/529,200 for non-PLUS tags in the 12-second 44.1-kHz stereo corpus (run 52735739990). PLUS returned the full count in the latter test.
- Old-ACM oracle tests must record profile/tag, input frames, Ogg EOS granule, ACM source/destination buffer sizes, returned PCM frames and common-prefix PCM metrics. Do not require every old-ACM decode to equal the Ogg granule; report the difference as observed behavior. A modern product decoder's full-granule output is a separate result, not a replacement for the old-ACM observation.
- Profile semantics are normative: preserve nominal `nAvgBytesPerSec` as the legacy profile selector. The canonical RIFF wrapper has tag-dependent `fact` values (non-PLUS 529,200; PLUS 9,792), and PLUS `fact` is not a duration measurement. Duration-normalized diagnostic copies are not valid legacy-profile compatibility fixtures, particularly for Mode 3/3+.

## Canonical test-data policy

The shared corpus contains `wav/input.wav`, six compressed WAVE fixtures, six video+audio AVI fixtures, and `manifest.json`. Every consumer reads the committed files unchanged.

DirectShow WAVE Parser diagnostics may create temporary copies under the build directory with `nAvgBytesPerSec` normalized against a trustworthy PCM duration. Never write those copies back into `test-data/` or package them as canonical fixtures.

Only the explicit `refresh_test_data` maintenance path may regenerate the corpus. It builds the process-local ACM encoder probe but does not build or install the ACM driver; the probe loads the exact immutable `legacy/vorbis.acm` binary to encode all six compressed-WAVE fixtures. The pinned FFmpeg build is used only to stream-copy those ACM-produced audio streams into the video-bearing AVI fixtures. Validate RIFF/Ogg structure, legacy profile byte rates, tag-specific legacy `fact` values, and hashes; update the manifest; commit the complete corpus; and start a fresh consumer-validation run. Never rebuild, modify, or replace `legacy/vorbis.acm`, and never remove the previous corpus until the replacement has passed validation.

## Build and dependency cache policy

- FFmpeg is pinned to upstream commit `74e4393595cf2b5857f0da925c4e0dd74ea306e` (9.1). Linux and Windows cache a bare Git object database by exact commit, then create clean worktrees and apply OVCM-owned patches. Do not commit a second full FFmpeg source tree.
- Linux/MinGW compilation uses `ccache`; MSVC DirectShow/BaseClasses use `sccache` with Ninja. Unchanged translation units can be reused; changed source or compiler arguments invalidate the corresponding cache key. Configure, linking, packaging, and tests still execute.
- Windows FFmpeg jobs use `msys2/setup-msys2` package caching. Package metadata is checked and only missing/outdated packages are fetched; cached package archives avoid repeated downloads. Keep the package list explicit.
- DirectShow BaseClasses source is cached by immutable revision; `sccache` handles recompilation.
- Cache restore/save must preserve fetched sources and compiled objects even if later tests fail. Report actual hit/miss statistics; do not claim savings from cache configuration alone.
- Measured reuse: DirectShow coordinated Windows run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) reported 59/59 sccache hits (100%). FFmpeg Linux run [51908355425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51908355425) reported 252/324 calls cacheable (77.78%). Windows FFmpeg standalone package run [51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579) reported 64/84 ccache calls cacheable (76.19%); coordinated package run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) reported 84/108 cacheable calls (77.78%). These are observed figures for those exact runs/toolchains.

## Triggers, concurrency and run history

- Lifecycle policy: PR updates run the path-filtered coordinated release checks; `development` pushes also run the scoped standalone component gates and the product-release coordinator where paths match. Neither event runs every available diagnostic. Manual-only workflows are invoked only to answer a specific unresolved question or to perform explicit maintenance. Full FATE is a release/manual qualification gate, not a routine component-push gate.
- A PR is not considered complete merely because optional/manual diagnostics are green. Its completion gate is: affected automatic PR checks pass, no unresolved product regression remains, the PR scope is frozen, and a human reviewer approves the promotion. Do not keep adding unrelated work after those conditions are met.

- Workflows listening to both `push` and `pull_request` key concurrency by the PR head repository/branch. This prevents the same branch update from compiling twice for push and PR synchronize events.
- On a code PR whose component gates have already passed, use `[docs-only]` as the commit-subject prefix for documentation-only follow-ups. The release coordinator skips product packages for that PR synchronize event; do not use the marker for mixed changes or before code validation has passed. Active package runs are allowed to finish; only the newest pending run is retained.
- Preserve active runs and linked artifacts. Do not delete runs, artifacts, releases, branches, or issues without explicit approval and a reviewed selection.
- The history-audit workflow is read-only by default. A dry run must enumerate candidates and protections before any separately authorized deletion.
- Keep workflow `uses:` references pinned to immutable commit SHAs. Dependabot may propose updates; review action runtime compatibility and all affected workflows.

## Security and supply-chain checks

- `.github/workflows/codeql.yml` is the Advanced setup authority on `development`. It runs on pushes to `development` and PRs targeting `development`; both events exclude documentation-only changes with `paths-ignore` (`docs/**`, Markdown files, `LICENSE*`, and `NOTICE*`). A mixed change that includes any non-documentation file still triggers all three language analyses. There is no `master` or scheduled trigger. `github/codeql-action/analyze` uploads findings to Code Scanning and writes its post-processed SARIF to a per-language directory; `actions/upload-artifact` preserves that same SARIF for 30 days. A dependent job on successful `development` pushes runs after analysis, reads open Code Scanning alerts, and creates or updates one open issue per source-file group for all findings. There is no accepted/deferred rule-path exclusion or issue-number allowlist; previously deferred findings are handled by the same per-file workflow as new findings. Findings remain in Code Scanning; the automation does not dismiss or suppress alerts. It uses a narrowly scoped `security-events: read` and `issues: write` token in the issue-creation job. Do not enable Default setup alongside this Advanced workflow.
- Keep dependency provenance, license/NOTICE staging, and package manifests aligned across all four product deliverables (three standalone component ZIPs plus the combined Repair/Mode Converter ZIP).
- Do not treat a successful build as a license or security audit. Record unverified legal/security questions separately.
- Vulnerability reporting and supported-version policy live in root `SECURITY.md`; license scope and original ACM attribution live in `docs/legal/`.

## Failure triage

1. Identify the exact failed step and source SHA before changing code.
2. Separate source/build failures, package assembly failures, fixture/header-validator assumptions, and runtime behavior failures.
3. Continue through all fixture tags where safe; aggregate per-fixture failures instead of failing on the first item.
4. Preserve failing logs/artifacts when they explain a regression. Put detailed one-off diagnostics in `docs/development/history/`; promote only the current conclusion here or in the owning design document.
5. After a fix, rerun the smallest affected gate, then the coordinated release gate when shared/package behavior is affected.


## PR lifecycle and scope freeze

- PR #19 is the completed historical promotion vehicle for the v0.1.1 three standalone component baseline (before the fourth Repair package was added). The current scope is four product deliverables; keep new product features, exploratory ACM work, player-specific diagnostics, and unrelated CI experiments scoped to their owning issues/PRs.
- Required automatic checks are the path-filtered `product-release.yml` Windows package jobs, `ffmpeg-linux-runtime-ci.yml` when FFmpeg/shared-code/corpus paths change, and the applicable standalone MFT/DirectShow/Repair/immutable-ACM-oracle checks on their documented development-push paths. Full FATE and standalone diagnostics are not routine PR gates.
- A documentation-only follow-up after product validation must use the `[docs-only]` commit-subject prefix and contain no source, fixtures, workflow, license, or package changes. It skips product package jobs without cancelling an active product run.
- Canonical corpus refresh is the explicit maintenance exception to ordinary test-data immutability. Only `refresh_test_data=true` dispatch or the dedicated `test-data/legacy-acm-refresh.trigger` push request may regenerate and commit the canonical corpus; other test-data changes only validate and consume the committed corpus.
- Once required checks pass and scope is frozen, stop extending the PR and request human review. Do not merge or publish without explicit authorization.

## Related documents

- [Project hand-off](PROJECT-STATUS.md)
- [Local test commands](LOCAL-TEST-COMMANDS.md)
- [Development document taxonomy](../development/README.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)


## Legacy ACM oracle and four-product test-data policy

- The immutable oracle is `legacy/vorbis.acm` (Git blob SHA `b3cbe91134df92b67f1201000778f98724c098a9`). CI may compile an isolated process-local probe, but it must only load this exact binary. It must never build `src/vorbisacm`, alter the binary, register the driver globally, or package it.
- Canonical compressed WAV fixtures are ACM-authored. AVI audio is stream-copy muxed from those WAVs; any audio re-encode invalidates the legacy-oracle provenance.
- Manifest evidence must include tag, ACM format/profile index, nominal `nAvgBytesPerSec`, input/output SHA-256, WAVE extra bytes, Ogg page inventory, terminal granule, tag-specific legacy `fact` value (non-PLUS 529,200; PLUS 9,792), and probe/tool identity. PLUS `fact=9792` is not a duration measurement.
- Four product gates are distinct: MFT/CLI, DirectShow, FFmpeg 9.1, and the Repair package. The Repair ZIP contains separate Repair and Mode Converter executables; each needs its own behavioral tests.
- A product build, modern self-round-trip, upstream libvorbis decode, or package assembly pass is not proof of compatibility with the legacy ACM. Cross-decode/acceptance and PCM/frame-count evidence must be attached to the owning issue and [compatibility matrix](../development/LEGACY-ACM-COMPATIBILITY-MATRIX.md).
- Repair-specific acceptance must feed Mode 1 WAVE/classic AVI -> Mode 2 and Mode 3/3+ -> Mode 2 outputs to the actual immutable ACM decoder. Structural validation and third-party decoder success alone are insufficient.
