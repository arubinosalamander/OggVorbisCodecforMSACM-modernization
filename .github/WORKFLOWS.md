# GitHub Actions workflow catalog

This directory is intentionally flat: GitHub Actions discovers workflow files only directly under `.github/workflows/`. Subdirectories are not discovered as workflows. Keep workflow filenames prefixed by target and purpose, and use this catalog as the category index.

## Release and distribution

| Current file | Target | Responsibility | Disposition |
|---|---|---|---|
| `release.yml` | Product (current) | Main product build, verification, packaging, release publication | Keep; rename candidate: `product-release.yml` |
| `upstream-release.yml` | Upstream | Build, test, package and publish upstream-backed products | Keep; rename candidate: `upstream-release.yml` |
| `experiments-release.yml` | Experiments | Build, test, package and publish isolated experimental products | Keep; rename candidate: `experiments-release.yml` |
| `attach-release-artifacts.yml` | Product (current) | Recovery/repair: attach already-built artifacts to an existing draft release | Keep; rename candidate: `product-release-recovery.yml` |

## Product CI and focused regression

| Current file | Target | Responsibility | Disposition |
|---|---|---|---|
| `mf-transform.yml` | Product (current) | Windows x64 MFT/CLI build, CTest, CLI matrix, COM smoke test, package artifact | Keep; rename candidate: `product-mf-transform-ci.yml` |
| `directshow-targeted.yml` | Product (current) | Targeted DirectShow Windows regression matrix | Keep; rename candidate: `product-directshow-ci.yml` |
| `libvorbis-security-header.yml` | Product codec dependencies | AddressSanitizer regression for libvorbis security-header handling | Keep; rename candidate: `product-libvorbis-security-test.yml` |

## Upstream CI

| Current file | Target | Responsibility | Disposition |
|---|---|---|---|
| `upstream-validation.yml` | Upstream | Windows x64 CMake build and CTest for upstream workspace | Review overlap with `upstream-release.yml`; release workflow already performs the same build/test |
| `experiments-upstream-validation.yml` | Experiments/upstream-derived source | Windows x64 build and CTest of experimental upstream-derived codec workspace | Likely redundant with `experiments-release.yml`; verify run history and exact coverage before removal |

## Experiments and diagnostics

| Current file | Target | Responsibility | Disposition |
|---|---|---|---|
| `experiments-mode3.yml` | Experiments | Isolated Mode 3 build, CTest and DirectShow validation | Keep; rename candidate: `experiments-mode3-ci.yml` |
| `acm-seek-experiment.yml` | Product legacy ACM / experiments | Manual, non-installing ACM seek and stream-start experiments | Keep as manual diagnostic; rename candidate: `experiments-acm-seek-diagnostics.yml` |
| `legacy-vorbis-header-regeneration.yml` | Product legacy ACM | Regenerate and compare preserved RC3 header data | Keep as manual provenance/regression check; rename candidate: `product-legacy-header-regeneration.yml` |
| `wav-seek-diagnostics.yml` | Test data / WAV parser diagnostics | Produce explicitly non-fidelity diagnostic WAV copies | Keep as manual diagnostic; rename candidate: `test-data-wav-seek-diagnostics.yml` |

## FFmpeg integration and qualification

| Current file | Target | Responsibility | Disposition |
|---|---|---|---|
| `ffmpeg-patch-check.yml` | FFmpeg integration | Apply pinned FFmpeg 9.1 patch, check idempotency and compile adapter units | Keep; rename candidate: `ffmpeg-patch-validation.yml` |
| `ffmpeg-copy.yml` | FFmpeg integration | OVCM WAV stream-copy regression against pinned FFmpeg 9.1 | Keep; rename candidate: `ffmpeg-wav-stream-copy-test.yml` |
| `ffmpeg-fate.yml` | FFmpeg upstream | Full manual upstream FATE qualification | Keep; rename candidate: `ffmpeg-upstream-fate.yml` |
| `ffmpeg-runtime-linux.yml` | FFmpeg integration | Linux runtime integration CI | Keep; rename candidate: `ffmpeg-linux-runtime-ci.yml` |
| `ffmpeg-windows-package.yml` | FFmpeg integration | Windows fixture-bearing CI package (not a release asset) | Keep; rename candidate: `ffmpeg-windows-package-test.yml` |

## Repository, documentation, security and test-data maintenance

| Current file | Target | Responsibility | Disposition |
|---|---|---|---|
| `codeql.yml` | Repository security | CodeQL analysis for Actions, C/C++ and Python | Keep; rename candidate: `security-codeql.yml` |
| `actions-history-audit.yml` | Repository maintenance | Manual dry-run audit of Actions run/artifact retention | Keep; rename candidate: `maintenance-actions-retention-audit.yml` |
| `docs-check.yml` | Documentation | Markdown, links, metadata and archive immutability checks | Keep; rename candidate: `docs-validation.yml` |
| `tone-validator-self-test.yml` | Test-data tooling | Unit tests for the tone-fidelity validator | Keep; rename candidate: `test-data-tone-validator-self-test.yml` |

## Naming and cleanup rules

1. Keep all active workflow YAML files directly in `.github/workflows/`; do not create workflow subdirectories.
2. Use `<target>-<purpose>.yml` filenames. Targets are `product`, `upstream`, `experiments`, `ffmpeg`, `test-data`, `docs`, `security`, and `maintenance`.
3. Workflow display names should use the same target prefix, e.g. `[PRODUCT] Release`, `[UPSTREAM] Release`, `[EXPERIMENTS] Release`.
4. Keep Release workflows independent by source tree, tag namespace, package names and publication permissions.
5. Do not delete a workflow solely because another workflow has a similar name. First compare triggers, source paths, jobs, test coverage, artifacts, and recent run history.
6. Before renaming a workflow, update every self-referential `paths` entry and every other workflow's path filters (especially the main release workflow), then verify the resulting workflow runs.
7. The two validation workflows marked for review are not declared obsolete here. Removal requires a coverage and run-history check.
