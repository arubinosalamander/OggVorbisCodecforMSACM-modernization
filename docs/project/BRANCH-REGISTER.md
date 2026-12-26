# Branch register and lifecycle handoff

Snapshot: 2026-12-26  
Canonical registry: this file on `development`; keep the current copy synchronized to `master` through the operating-documentation PR. Update it before creating or deleting any branch.

## Operating rule

A branch must never appear without a recorded purpose and handoff. Branch creation and deletion are repository changes with lifecycle records, not informal cleanup.

### Before creating a branch

1. Add a `planned` entry here **before** creating the ref. Record:
   - exact branch name and intended base ref/commit;
   - purpose, scope, and why an existing branch cannot be used;
   - expected deliverable and acceptance criteria;
   - accountable workstream and intended successor/recipient;
   - disposition: `temporary-delete`, `archive`, or `long-lived`;
   - deletion trigger and evidence required if temporary.
2. Commit the registry entry on the canonical work branch.
3. Create the branch from the recorded base, then immediately update the entry with its actual starting SHA and creation date.
4. If the branch is created by an external automation (e.g. Dependabot), record it as soon as it is observed and before doing branch work.

### Before deleting a branch

1. Change its entry to `pending-delete` and record the exact branch HEAD SHA, reason, successor branch/commit or merged PR, and evidence that its work is preserved.
2. Verify there is no open PR, unique unmerged commit, active workflow dependency, required artifact/evidence, or release/tag dependency.
3. State the deletion criterion explicitly (for example: “PR #N merged into master at SHA …; branch HEAD … is contained in master; no remaining consumer”).
4. Obtain explicit user approval for the specific branch selection. Do not delete a branch merely because it looks stale.
5. After deletion, verify the ref is absent and update the entry to `deleted` with date and verification evidence.

### Disposition meanings

- `long-lived`: canonical or active work line; retain until the user changes the repository strategy.
- `archive`: immutable historical baseline/evidence; retain even when behind.
- `temporary-delete`: work branch whose changes are expected to land in a named successor; delete only after the recorded criterion is met and approval is given.
- `pending-delete`: criterion appears met, but deletion/approval/verification is still outstanding.

Do not rewrite a branch's purpose after the fact to justify deletion. Preserve the original intent and append the actual outcome. If a branch disappears outside this process, record it as `absent-unverified`; do not claim who deleted it or when.

## Current branch inventory

| Branch | Purpose and role | Successor / handoff | Disposition and deletion criterion |
|---|---|---|---|
| `master` | Default/entry-point and release branch. Carries current startup instructions, project handoff, branch policy, and CI branch-management configuration; receives approved product release candidates from `development`. | `development` is the sole routine work branch; reviewed operating docs/CI config are synchronized here through PRs. | `long-lived`; never delete. |
| `development` | Canonical active development line for all implementation and CI fixes. | Release candidates are promoted to `master` after validation and approval. | `long-lived`; current work branch. |
| `ffmpeg-integration` | Legacy name for the former active work line; the ref was absent from the complete branch listing checked after PR #16. Its disappearance time and actor are unverified. | Replaced by `development`. | `absent-unverified`; do not infer who deleted it or when. |
| `ffmpeg-v0.1.1-20261226` | Release snapshot matching `master` at `2b9d85b9fb350f6175425e67de009e53e57f035e`. | `master` release candidate baseline. | `archive`; retain unchanged. |
| `ffmpeg-v0.1.0-20261225` | Frozen feature snapshot from 2026-12-25; preserves the pre-follow-up state for comparison/rollback evidence. | `development` is the continuing work line. | `archive`; retain even though behind. Do not fast-forward or repurpose. |
| `archive/master-legacy` | Historical master baseline preserved for archaeology and comparison; HEAD `65e5a9dc4de4f4bd8e1e5c00f7c77b90fbf13238`. | No successor; read-only reference. | `archive`; retain. |
| `archive/master-20261226` | Backup of the pre-reconciliation master at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. | Superseded by the reconciled release line; read-only recovery point. | `archive`; retain. |
| `archive/ffmpeg-integration-20261226` | Backup of the pre-reconciliation development line at `ebb07879ac718839f7767f416419410bac1d939b`. | Superseded by `development`; read-only recovery point. | `archive`; retain. |
| `directshow-v0.1.0-20261224` | Historical DirectShow snapshot from 2026-12-24. | Current DirectShow implementation is maintained through the coordinated work on `development`. | `archive`; retain as historical evidence. |
| `dependabot/github_actions/actions/github-script-9.0.0` | Automation-created one-commit dependency update branch for PR #7. | PR #7 merged to `master` at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`; the same immutable v9 pin is already on `development`. | `deleted` (verified absent 2026-12-25 after merge; full branch search returned five refs and no continuation results). The exact deletion actor/mechanism is not attributed. |

## Previously tracked cleanup candidates

The following refs were previously reported as cleanup candidates, but were absent from the complete branch search on 2026-12-25. Their disappearance time and actor are not verified. Keep this history rather than silently erasing their purpose.

| Branch | Original purpose | Handoff / reason it became disposable | Current record |
|---|---|---|---|
| `fix/ffmpeg-fixture-reference` | Redundant follow-up for the legacy fixture reference duration. | Its PR #9 was closed unmerged; the 15-second reference fix was applied directly to `ffmpeg-integration` in `d9ae3cb1c9275eccf8db43d5018a1d84c2eaffe9`. | `absent-unverified`; ref not found in branch inventory. |
| `fix/ffmpeg-windows-fixture-reference` | Redundant Windows fixture-reference correction. | Its PR #8 was closed unmerged; the correction was consolidated directly into `ffmpeg-integration`. | `absent-unverified`; ref not found in branch inventory. |
| `integration/ffmpeg-release` | Earlier coordinated release/integration work line. | PR #6 merged to master; previous comparison showed no net file difference except a case-only `SystemRoot` spelling change. | `absent-unverified`; ref not found in branch inventory. |

## Current handoff

- PR #7: merged; merge commit `19cf891aacf5a7e7738c40f4c314fdefbad493cf`.
- The Dependabot source ref is absent from the complete branch listing after the merge. The merge preserves its one-line action-pin change; no separate deletion action was issued here. Deletion actor/mechanism is unknown.
- No new branch was created to finish PR #7 or establish this policy.
- Current extant refs verified 2026-12-26: `archive/ffmpeg-integration-20261226`, `archive/master-20261226`, `archive/master-legacy`, `development`, `directshow-v0.1.0-20261224`, `ffmpeg-v0.1.0-20261225`, `ffmpeg-v0.1.1-20261226`, `master`.
- 2026-12-26: created `development` at `2b9d85b9fb350f6175425e67de009e53e57f035e`; verified its starting HEAD matched `master` and `ffmpeg-v0.1.1-20261226`. Subsequent operating-documentation and CI branch-filter commits are intentionally maintained on `development` and synchronized to `master` through reviewed PRs.
- The legacy `ffmpeg-integration` ref was absent from the complete branch listing checked after PR #16 merged. Its disappearance time and actor are unverified; the register marks it `absent-unverified` rather than attributing deletion.
- Next: continue development only on `development`; inspect CI for the current shared HEAD and proceed with the next release-readiness task, independent legal review.

## Planned original ACM reference branch — 2026-12-26

- Status: `planned`; **not created**. Proposed name: `feature/legacy-acm-reference`.
- Base: `development` at the validated corpus baseline SHA, to be recorded before creation (not the current unvalidated HEAD).
- Purpose: investigate and implement original `legacy/vorbis.acm` encoding/decoding as an independent compatibility reference. A separate branch isolates Windows-specific tooling and legacy runtime investigation from the FFmpeg corpus work.
- Scope: inspect PE architecture, dependencies and driver exports; determine whether process-local ACM loading and PCM-to-Vorbis conversion work; implement inspect/encode/decode and cross-decoding where supported. Do not install a system-wide driver by default or include the original binary in release ZIPs.
- Deliverable: documented capability results for all six tags, reproducible original-generated fixtures where supported, provenance and cross-decoder tests. Do not claim original encoding support until demonstrated.
- Owner/workstream: ACM reference work; handoff to `development` for reviewed tooling and validated fixtures.
- Disposition: `temporary-delete`; only after integration into `development`, evidence preserved, no unique commits or active dependencies, and explicit user approval for deletion.
- Creation gate: first complete the FFmpeg-generated canonical PCM, six WAVs and six AVIs, manifest validation, all component consumer tests and coordinated CI on the same baseline, and update the documentation. Record the exact base SHA here in a commit before creating the branch; immediately record actual creation and SHA afterward. Until then continue on `development`.
