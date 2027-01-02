# Documentation index

This directory is the canonical index for project-wide documentation. Component-specific documentation remains beside the component it describes.

## Ownership and update rules

| Document | Canonical location | Scope | Update dependencies |
|---|---|---|---|
| Repository entry point | `README.md` | Project overview, navigation, current architecture | Keep links aligned with this index and `AGENTS.md`. |
| Working instructions | `AGENTS.md` | Repository-wide agent and contributor workflow | Update when branch policy, validation commands, or document locations change. |
| C/C++ formatting | `.clang-format` | Microsoft-based formatting defaults for new and edited code | Do not apply repository-wide; historical ACM and vendored sources retain their original formatting. |
| Pull request template | `.github/PULL_REQUEST_TEMPLATE.md` | Change summary, component impact, validation, compatibility, and reviewer notes | Keep aligned with component ownership and the six supported WAVE tags. |
| Release operator checklist | `RELEASING.md` | Human release procedure | Must agree with release design and workflow gates. After publication or replacement, verify release-state references and update the changelog and hand-off. |
| Legal bundle validation | `.github/workflows/legal-bundle-validation.yml` | Runs Python syntax validation and byte-identity/structure checks for current-product and upstream legal bundles | Keep path filters aligned with canonical legal files and source notices. |
| Project license notice | `LICENSE` | License terms for the project-owned code identified in the file | Keep scope explicit; do not treat it as replacing third-party or legacy notices. |
| Security policy | `SECURITY.md` | Vulnerability reporting and handling | Keep reporting route and supported versions current. |
| Project status / hand-off | `docs/project/PROJECT-STATUS.md` | One concise current state, blockers, verified evidence, next actions | Update after material validation or scope changes; never append a diary. |
| Branch register | `docs/project/BRANCH-REGISTER.md` | Branch purpose and handoff state | Update whenever branch lifecycle or release handoff changes. |
| Release design | `docs/project/RELEASE-DESIGN.md` | Package boundaries, release architecture, gates | Must agree with `RELEASING.md`, release workflow, and package validator. |
| Local test commands | `docs/project/LOCAL-TEST-COMMANDS.md` | Developer build, CTest, CLI, and manual verification commands | Update when local build/test procedures change. |
| CI operations | `docs/project/CI-OPERATIONS.md` | Repository-wide CI operation and run policy | Must agree with all active workflows and test-data maintenance procedure. |
| Development documentation | `docs/development/README.md` | HND/MNG/STS/SCP/CHG/DES/EXP/BLD/TST/CI/SEC/REL/USR taxonomy, ownership and archive rules | Keep aligned with canonical documents; avoid duplicate live status. |
| Cross-component seeking design | `docs/development/SEEKING-DESIGN.md` | Shared ACM/DirectShow/FFmpeg/WAVE Parser seeking constraints and verified boundaries | Update only when implementation or verified behavior changes. |
| OVCM Repair CLI and Mode Converter | `OVCM-repair/README.md` and `OVCM-repair/mode-converter/README.md` | Repair scope, separate six-direction converter, shared profile options, and combined ZIP packaging | Update when CLI behavior, package integration, or qualification changes. |
| OVCM codec reference (Japanese) | `docs/OVCM-CODEC-REFERENCE.ja.md` | 日本語のユーザー向けOVCM形式・Mode・PLUS・推奨出力プロファイルの説明 | Update when user-visible Japanese format guidance changes. |
| OVCM codec reference | `docs/OVCM-CODEC-REFERENCE.md` | User-facing explanation of OVCM, the six legacy WAVE tags, Modes 1/2/3, PLUS pseudo-CBR, and the recommended Mode 2+ output profile | Update when user-visible format guidance or compatibility recommendations change. |
| OVCM codec design | `docs/development/OVCM-CODEC-DESIGN.md` | Developer-facing format contract, profile mapping, encode/decode pipeline, PLUS padding, historical behavior, and evidence boundaries | Update when source analysis, experiment results, or format policy changes. |
| Legacy ACM codec and WAVE format behavior | `docs/development/LEGACY-ACM-CODEC-FORMAT.md` | Preserved RC3 profile selection, VBR encoding, mode-specific headers, dump regeneration path, and seek implications | Update when source analysis or empirical header-regeneration results change. |
| Vorbis setup generation and Mode 3 compatibility | `docs/development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md` | RC3 versus current upstream setup generation, Mode 3 compatibility, and comparison evidence | Update when source analysis or empirical setup-generation results change. |
| Superseded Mode 3 profile identity proposal | `docs/development/MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md` | Historical identifier/provenance/assignment proposal; superseded for the experimental file-I/O path by `MODE3-EXTERNAL-PROFILE-EXPERIMENT.md`. Keep as decision history, not current implementation guidance. | Update only if the historical decision record itself needs correction. |
| Mode 3 external profile experiment | `docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md` | Optional, non-legacy Mode 3/3+ sidecar path in the bridge, `vorbis.exe`, and FFmpeg 9.1; default fixed-table behavior remains unchanged. The normal Vorbis.acm-compatible PCM encode path still emits in-band headers for all six tags. Linux runtime passed; Windows package validation is being rerun after correcting the negative 0x674f AVI fixture checks. | Update when implementation, option names, or validation evidence changes. |
| Mode 1 AVI missing-BOS investigation | `docs/development/MODE1-AVI-MISSING-BOS-ANALYSIS.md` | Explains why the canonical 674f AVI's unindexed JUNK BOS pages are not delivered by AVI Splitter; records sample diagnostics and the repaired-fixture validation results. | Update when DirectShow/FFmpeg fixture validation results change. |
| ACM seek experiment | `docs/development/ACM-SEEK-EXPERIMENT.md` | Non-release baseline vs `ACM_STREAMCONVERTF_START` experiment | Keep opt-in and outside product/release gates. |
| User-facing changelog | `CHANGELOG.md` | Versioned changes and compatibility notes for users | On user-visible changes update Unreleased; on Release publication or replacement update the version, date, prerelease status, assets and compatibility notes to match the actual GitHub Release. Check alongside project hand-off, release design and release procedure. |
| License scope and notice map | `docs/legal/LICENSE-SCOPE.md` | Maps repository license texts to their known source/component scope; not a legal opinion. | Update when dependencies, source ownership, or package notices change. |
| Original ACM attribution | `docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` | Historical copyright and distribution terms for original vorbis.acm | The canonical current-product package copy is `docs/legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`; keep package NOTICE and staging paths aligned. |
| Current-product legal inventory | `docs/legal/current-product/README.md` | Exact canonical legal inputs and package-specific additions for MFT/CLI, DirectShow, FFmpeg, and the combined Repair/Mode Converter package | Update with current-product workflow and package validator changes. |
| Upstream legal inventory | `docs/legal/upstream/README.md` | Exact canonical codec notice inputs and package-specific additions for upstream MFT/CLI and DirectShow | Update with upstream release workflow changes. |
| OVCM-M and Repair development credit | `docs/legal/OVCM-M-AND-REPAIR-AUTHORSHIP.md` | Separates ChatGPT AI-assisted implementation / NARO project-developer credit from copyright ownership, source provenance, and distribution permission | Keep development credit distinct from legal copyright and license statements; unresolved derivative-work permissions remain explicit. |
| Upstream codec notices | `docs/legal/UPSTREAM-CODEC-NOTICES.md` | Records the separate upstream libogg 1.3.6 / libvorbis 1.3.7 copyright and BSD-style notices, imported revisions, and future distribution requirements | Keep separate from the RC3 original ACM and root product notices; update when upstream snapshots or local patches change. Package-ready upstream files live under `docs/legal/upstream/`. |

## Canonical legal files

All legal records and package-input files are managed under `docs/legal/`.

- `docs/legal/current-product/` — canonical `LICENSE`, `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`, and `libogg/{COPYING, AUTHORS}` plus `libvorbis/{COPYING, AUTHORS}`. Its README lists the exact files staged into each current-product ZIP and the package-specific DirectShow/FFmpeg additions.
- `docs/legal/upstream/` — the same complete root-level `LICENSE` and `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` plus `libogg/{COPYING, AUTHORS}` and `libvorbis/{COPYING, AUTHORS}`. Only the component notices differ from current-product. Its README lists the exact files staged into upstream ZIPs and the DirectShow addition.
- `docs/legal/verify_bundles.py` — byte-identity checks for every canonical file against its source/provenance file, plus exact component-folder checks.

Both tracks use the same complete directory layout. The project-level license and original ACM attribution are carried into both product tracks; codec COPYING/AUTHORS remain product-specific and separate. `.github/workflows/product-release.yml` stages only the current-product bundle; `.github/workflows/upstream-release.yml` stages only the upstream bundle. The old root-level `legal/` management tree is retired.

## Component documentation

Component-specific design and operating instructions stay with their owner:

- `directshow/README.md` (the old `directshow/SEEKING_DESIGN.md` path is a redirect stub to the cross-component design in `docs/development/SEEKING-DESIGN.md`).
- `docs/development/PLAYER-SEEK-TEST-PLAN.md` and `docs/development/PLAYER-SEEK-TRACE-MANIFEST.md` — deferred manual player diagnostics and a blank trace-record template; neither is a current release gate or a completed test report.
- `ffmpeg/README.md`, `ffmpeg/IMPLEMENTATION.md`, `ffmpeg/INTEGRATION-STATUS.md`, `ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md`, and `ffmpeg/upstream/README.md`
- `mf-transform/README.md`
- `test-data/README.md`

## Legacy source material

Original ACM distribution documents and installer metadata belong in `legacy/`. These files are preserved as historical source material, not treated as current project-wide policy. Their internal relative references must remain valid.

## Release notes

Current, maintained version-specific release notes belong in `docs/releases/` when the project requires a repository copy. A superseded release proposal or unpublished draft may be retained under `docs/development/history/` when it has continuing historical value or records a prior scope/acceptance decision; label it explicitly as historical and unpublished. Such an archive is not a current release note, publication record, or active release instruction. The GitHub Release page is the publication record; keep maintained current release-note files aligned with the published page and package set.

## Development history

`docs/development/history/` stores useful superseded status snapshots, detailed experiment/CI evidence, and explicitly historical release proposals/drafts that explain prior decisions or scope. It is not a holding area for superseded operating guidance. Archived material is audit evidence, not current operating guidance; keep it out of the current hand-off and active release instructions. Never append new hand-offs there; update the canonical status/design document and retain only evidence with continuing audit value.

## Release package documentation

Only end-user documentation, applicable license texts, third-party notices, and required original-code attribution belong in release ZIPs. Every current-product ZIP must include both `docs/OVCM-CODEC-REFERENCE.md` and `docs/OVCM-CODEC-REFERENCE.ja.md` at its root. Internal project status, branch registers, CI operations, and release design documents are repository-only material. The current-product package contents are defined by `.github/workflows/product-release.yml` and checked by `.github/scripts/verify_release_packages.py`; upstream package contents are defined by `.github/workflows/upstream-release.yml`.

## Change checklist

When moving or changing a document:

1. Update links in all referencing documents.
2. Update workflow path filters, staging paths, and package validation if the file participates in CI or release assembly.
3. Check whether the document is authoritative or merely a historical copy.
4. Search for stale references to the old path.
5. Keep component-specific user/build documentation with its component. Cross-component design, investigations and shared status belong under `docs/development/` or `docs/project/` according to their purpose.
