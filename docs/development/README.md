# Development documentation

This directory owns cross-component engineering decisions, active investigations, and their evidence. It is not the user manual and not the project-wide task tracker.

## Classification vocabulary

Use these tags in document metadata or headings when useful. A document may have multiple tags, but each fact must have one canonical home.

| Tag | Name | Purpose | Canonical content |
|---|---|---|---|
| HND | Hand-off | Resume work with minimal context | Current task, exact next action, blockers, live evidence |
| MNG | Management | Govern repository/document/process ownership | Document map, update rules, branch/issue/PR process |
| STS | Status | Describe verified current state | Current behavior, supported scope, verified/unverified boundaries |
| SCP | Scope | Make impact visible | Components, consumers, interfaces, compatibility surface |
| CHG | Change history | Explain changes over time | User-facing release notes and notable engineering changes |
| DES | Design | Explain stable technical decisions | Architecture, invariants, rejected alternatives, rationale |
| EXP | Experiment | Record a bounded investigation | Hypothesis, controls, variables, method, results, conclusion |
| BLD | Build system | Describe how products and dependencies are configured and built | Toolchains, CMake targets, source pins, compiler options, package assembly |
| TST | Test strategy | Define what is tested and what constitutes evidence | Test matrix, fixture provenance, oracles, tolerances, negative cases |
| CI | Continuous integration | Automate and operate the validation strategy | Workflow map, triggers, caches, artifacts, failure triage |
| SEC | Security and supply chain | Track trust and distribution risks | Vulnerabilities, dependency provenance, licenses, signing, reporting |
| REL | Release | Define release lifecycle and publication gates | Versioning, release process, promotion and publication |
| USR | User documentation | Help users install and operate products | Installation, configuration, supported use, known limitations |

## Project objective and development tracks

The repository's highest-level engineering objective is to **reproduce the original Vorbis.acm specification and observable behavior faithfully, then use that verified understanding to maintain and improve compatible playback implementations**. This objective governs the investigation and the interpretation of evidence; it does not mean that the historical ACM binary or driver is to be replaced, installed, or shipped.

The engineering work is separated into three related but non-interchangeable tracks and delivered through four product deliverables:

| Track | Primary objective | Authoritative location | Output and hand-off |
|---|---|---|---|
| **Specification reproduction (experiments)** | Reproduce and test the original Vorbis.acm behavior/specification: format/profile selection, Mode 1/2/3 and plus-mode header behavior, packet/page handling, decoding, timing, and edge cases. Use isolated RC3-based source copies and preserved ACM source/data as reference material. | `experiments/` and its experiment-specific tests; detailed findings live in the owning `docs/development/*` design/experiment documents. | Reproducible observations, test oracles, compatibility boundaries, and explicit conclusions. Experiments are not a successor product and do not automatically replace root product code. |
| **Current products (four deliverables)** | Deliver playback-compatible modern components based on the RC3 codec baseline. | Root `mf-transform/`, `directshow/`, `ffmpeg/`, and `OVCM-repair/`, plus shared `src/libogg/` and `src/libvorbis/`. | MFT/CLI, DirectShow, FFmpeg 9.1, and the combined OVCM Repair package. The Repair ZIP contains separate `ovcm-repair.exe` and `mode-converter.exe` executables; qualify those scopes independently. Every deliverable requires old-ACM oracle evidence. |
| **Upstream migration** | Upgrade the codec dependency to current upstream libogg/libvorbis while resolving RC3 compatibility gaps, especially Mode 3/3+ setup/header compatibility. This is more than importing source snapshots. | Repository-level `upstream/` workspace and its adapters/tests. | A separately validated upstream-based compatibility implementation. It remains isolated from the RC3 current-product sources during development; once it passes the complete compatibility and release gates and is explicitly promoted, it is the intended successor release line that replaces the RC3-based product packages. |

The hand-off is evidence-driven:

1. Record each hypothesis, baseline/control, changed variable, procedure, result, and conclusion in the owning experiment/design document. Keep raw observations and limitations; a passing test proves only its stated fixture and scope.
2. Classify each finding for the current product as **adopted**, **not applicable**, **deferred**, or **rejected**, with a reason and links to the relevant code/tests. Do not copy experimental code into the product merely because an experiment passes.
3. Propagate every applicable compatibility finding to both current product and upstream. Keep source trees isolated, but adapt the implementation to each architecture and record separate tests/evidence. Upstream is the future successor product line, not an unrelated parallel product; do not leave a shared fix in the RC3 tree only.
4. Update `PROJECT-STATUS.md` with only the current state and next actions. Keep detailed experiment logs in their owning documents; archive superseded status snapshots under `history/`.
5. **Four product deliverables are in scope:** MFT/CLI, DirectShow, FFmpeg 9.1, and the OVCM Repair package. The fourth package contains two separate executables: `ovcm-repair.exe` (Repair) and `mode-converter.exe` (Mode Converter); their behaviors and acceptance tests must be tracked separately even though they ship in one ZIP. `OVCM-repair/` is not merely an experiment. The repository-level `upstream/` tree remains the successor codec migration track, not a fifth product. The pinned FFmpeg 9.1 source checkout is distinct from `upstream/`.

## Canonical document map

| Document | Tags | Canonical responsibility |
|---|---|---|
| `LEGACY-ACM-COMPATIBILITY-MATRIX.md` | DES / STS / SCP / TST / CI | Normative legacy ACM oracle contract, four-product scope, Repair assessment and acceptance matrix |\n| `../project/PROJECT-STATUS.md` | HND / STS / SCP | One current repository-wide hand-off and verified status snapshot |
| `../project/BRANCH-REGISTER.md` | MNG / HND | Branch lifecycle, purpose, successor, retention, and latest pre-/post-merge master backup pointers |
| `../project/CI-OPERATIONS.md` | CI / MNG | Current CI policy and workflow map |
| `SEEKING-DESIGN.md` | DES / STS / SCP | Cross-component seeking architecture and known container limits |
| `OVCM-CODEC-DESIGN.md` | DES / STS / SCP | Developer reference for the OVCM WAVE wrapper, 88-profile map, encode/decode pipeline, Mode 1/2/3 behavior, PLUS padding, and recommended Mode 2+ default policy |
| `../OVCM-CODEC-REFERENCE.md` | USR | User-facing reference for OVCM formats, PLUS behavior, and the recommended output profile |
| `LEGACY-ACM-CODEC-FORMAT.md` | DES / STS / SCP / EXP | Preserved RC3 encoder/decoder modes, header reconstruction, and seeking constraints |
| `MODE12-HEADER-ORACLE-EXPERIMENT.md` | EXP / TST / STS | Mode 1/2 encoder header reproduction against all 176 original ACM Mode 2/2+ profile entries |
| `VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md` | DES / SCP / STS | RC3 versus current upstream setup generation, Mode 3 compatibility, and comparison evidence |
| `MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md` | DES / SCP / EXP | Agreed fixed-table generation identity and lifecycle contract across RC3/current-upstream tables; implementation status and open format details |
| `MODE3-EXTERNAL-PROFILE-EXPERIMENT.md` | DES / EXP / TST | Separate optional Mode 3/3+ complete-header-bundle sidecar path for CLI and FFmpeg; it bypasses tables only when explicitly selected and does not replace generation identity |
| `MODE1-AVI-MISSING-BOS-ANALYSIS.md` | DES / EXP / STS / TST | Missing/unindexed Mode 1 AVI BOS pages, actual DirectShow sample delivery evidence, and a repaired-fixture path validated by DirectShow and FFmpeg |
| `../../OVCM-repair/README.md` | DES / SCP / TST | Shared architecture for independent Mode 1 and Mode 3 repair, including RIFF/WAVE and RIFF/AVI boundaries |
| `../../OVCM-repair/mode1-repair/README.md` | DES / SCP / TST | Mode 1 WAVE/AVI header recovery and lossless Mode 2 WAVE reconstruction |
| `../../OVCM-repair/mode3-repair/README.md` | DES / SCP / TST | Mode 3/3+ WAVE profile discovery, packet-preserving Mode 2 output, and optional sidecar export |
| `../../OVCM-repair/mode-converter/README.md` | DES / SCP / TST | Supported separate Mode 1/2/3 WAVE converter executable, six directed conversions, profile sidecar contract, and qualification boundaries |
| `ACM-SEEK-EXPERIMENT.md` | EXP / DES | Original ACM baseline versus opt-in restart experiment |
| `PLAYER-SEEK-TEST-PLAN.md` | TST / EXP | Deferred manual MPC-HC/WMP/AVI seek matrix, evidence to capture, and interpretation rules |
| `PLAYER-SEEK-TRACE-MANIFEST.md` | TST / EXP | Blank evidence template for a future player/ACM API and file-I/O trace; not a completed test record |
| `history/` | EXP / CHG | Superseded status snapshots, detailed experiment logs, dated evidence, and explicitly historical release proposals/drafts |
| `../project/RELEASE-DESIGN.md` and `../../RELEASING.md` | MNG / SCP / CI / SEC | Release architecture and operator procedure. Keep design constraints separate from the step-by-step publication checklist. |
| `CHMEMO.md` | CHG / REL | Internal working memo for user-visible changes during development; source for preparing the next candidate entry |
| `CHANGELOG-POLICY.md` | CHG / MNG | Contributor-facing rules for the structure, wording, status labels, and maintenance of the public changelog |
| `../../CHANGELOG.md` | CHG / USR | User-facing changes by release |
| `../../SECURITY.md` and `../legal/` | SEC | Vulnerability handling and license/attribution scope |
| Component `README.md` files | USR / DES | Component-specific build, usage and stable interfaces |

## Update contract

1. **One fact, one owner.** Project status lives only in `PROJECT-STATUS.md`; CI policy only in `CI-OPERATIONS.md`; detailed experiment logs only in their experiment/history document. Other files link to the owner instead of copying its live state.
2. **Hand-off is short and actionable.** It contains the current branch/HEAD, latest relevant verified run IDs, what is in progress or blocked, and the next one to three concrete actions. Do not append dated diary entries.
3. **Status is evidence-qualified.** Label results as `verified`, `in progress`, `blocked`, `historical`, or `unverified`. Record platform and exact run/commit. A test on a normalized temporary file does not establish behavior on the unchanged canonical file.
4. **Experiments are separate from current specification.** Record hypothesis, baseline/control, changed variable, reproducible procedure, observations, conclusion, and follow-up. Once an experiment concludes, move its detailed log to `history/` and promote only the conclusion to the design/status document.
5. **Scope is explicit.** Every material change identifies affected components: MFT/CLI, DirectShow, FFmpeg, shared codec, test-data, docs/repository management, CI, and security/supply-chain as applicable.
6. **No stale live run lists.** Use GitHub Actions as the source of truth for live run state. The hand-off links the latest relevant runs and is refreshed after validation, not used as a substitute for polling.
7. **Release notes are maintained continuously.** Record developing user-visible changes in `CHMEMO.md` and maintain the next-release summary under `## Unreleased` in `../../CHANGELOG.md`. Follow `CHANGELOG-POLICY.md`; the operator selects the version and date at release preparation. Prepare the matching `.github/RELEASE_TEMPLATE.md` body and obtain approval of both documents before the promotion PR. Revise CHMEMO, CHANGELOG, and the Release body if validation fails or the candidate changes. After successful publication and final reconciliation against the live Release, clear the completed CHMEMO entries for the next cycle. Internal experiments and CI-only changes belong in history or PR descriptions, not the public changelog.
8. **Archive rather than delete useful evidence.** Old run inventories and failed experiments are retained under `history/` when they explain a decision or prevent repeating work. They must be labelled historical and excluded from current hand-off reading.

## Recommended document metadata

Use a compact line near the top of substantial engineering documents:

`Tags: DES, STS, SCP | Owner: docs/development/SEEKING-DESIGN.md | Updated: YYYY-MM-DD`

Do not add metadata to every short README or user guide. The canonical map above is sufficient for small documents.

## History archive

Files under `history/` are immutable snapshots or preserved records with continuing audit value; see the [history archive index](history/README.md). This includes explicitly historical release proposals/drafts when they document prior scope or decisions; label them unpublished/historical and exclude them from current hand-off and release instructions. Do not archive superseded operating guidance or append new status updates to history files. If a historical conclusion remains relevant after being superseded, explain the current conclusion in its owning document and retain only the evidence needed to understand the decision.
