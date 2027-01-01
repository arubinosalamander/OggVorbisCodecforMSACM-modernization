# GitHub Actions workflow catalog

GitHub Actions discovers workflow YAML files only directly under `.github/workflows/`; subdirectories are not supported for workflow discovery. Keep the directory flat and use target-prefixed names.

## Product (current release line)

| Workflow | Responsibility |
|---|---|
| `product-release.yml` | Product build, qualification, packaging and GitHub Release publication; tags `v*` |
| `product-release-recovery.yml` | Manually attach artifacts from a successful package run to an existing release |
| `product-mf-transform-ci.yml` | Windows x64 MFT/CLI build, CTest, CLI matrix, COM registration smoke test and preview package |
| `product-directshow-ci.yml` | Targeted DirectShow playback/seek matrix and registration/unregistration checks |
| `product-libvorbis-security-test.yml` | AddressSanitizer security-header regression for libvorbis/libogg |
| `product-acm-seek-diagnostics.yml` | Manual isolated legacy ACM seek experiment; no driver installation |
| `product-legacy-header-regeneration.yml` | Regenerate and compare preserved RC3 ACM header data |

## Upstream release line

| Workflow | Responsibility |
|---|---|
| `upstream-release.yml` | Build, test, package and publish upstream-backed MFT/CLI/DirectShow; tags `upstream-v*` |
| `upstream-ci.yml` | Fast upstream workspace build and CTest on source changes |

## Experiments release line

| Workflow | Responsibility |
|---|---|
| `experiments-release.yml` | Build, test, package and publish isolated experimental MFT/CLI/DirectShow; tags `experiments-v*` |
| `experiments-codec-ci.yml` | Build and test isolated experimental codec/MFT/CLI/FFmpeg bridge workspace |
| `experiments-mode3-ci.yml` | Isolated Mode 3 and DirectShow validation |

## FFmpeg integration

| Workflow | Responsibility |
|---|---|
| `ffmpeg-patch-validation.yml` | Validate patch application/idempotency and compile checks for pinned FFmpeg |
| `ffmpeg-wav-stream-copy-test.yml` | OVCM WAV stream-copy regression |
| `ffmpeg-linux-runtime-ci.yml` | Linux runtime integration and canonical fixture validation |
| `ffmpeg-windows-test-package.yml` | Windows fixture-bearing CI package and immutable Vorbis.acm acceptance of FFmpeg-produced output for all six legacy tags on relevant `development` pushes; not a release asset |
| `ffmpeg-upstream-fate.yml` | Manual full upstream FATE qualification |

## Repository quality and maintenance

| Workflow | Responsibility |
|---|---|
| `security-codeql.yml` | CodeQL analysis for supported languages |
| `docs-validation.yml` | Markdown, links, metadata and archive immutability checks |
| `maintenance-actions-retention-audit.yml` | Manual dry-run audit of Actions run/artifact retention |
| `test-data-tone-validator-self-test.yml` | Unit tests for the tone-fidelity validator |
| `test-data-wav-seek-diagnostics.yml` | Manual generation of non-fidelity WAV parser diagnostic copies |

## Separation and cleanup policy

1. Keep workflow YAML files directly in `.github/workflows/`; do not create subdirectories.
2. Filenames use `<target>-<purpose>.yml`; display names use the matching uppercase target prefix followed by a hyphen (for example, `PRODUCT - Release`).
3. Product, upstream and experiments releases remain independent by source tree, tag namespace, package names and publication jobs.
4. CI workflows may repeat release build/test steps to provide faster feedback, but must not publish releases.
5. Do not delete a workflow based only on a similar name. Compare triggers, source paths, test coverage, artifacts and run history first.
6. Renames must update self-referential path filters and all other workflows that watch that path.
7. CI/release overlap remains intentionally preserved pending full coverage and run-history review; no workflow is declared obsolete by naming cleanup alone.
