# Branch register and lifecycle handoff

Snapshot: 2026-12-27  
Canonical registry: this file on `development`; keep the current copy synchronized to `master` through the operating-documentation PR. Update it before creating or deleting any branch.

## Operating rule

A branch must never appear without a recorded purpose and handoff. Branch creation and deletion are repository changes with lifecycle records, not informal cleanup. **The assistant must not create or delete branches on its own initiative.** The default is to continue on the canonical `development` branch. A separate work branch is not categorically prohibited, but may be created only after the user explicitly authorizes its creation and specifies its purpose and scope.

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

## Standard release-backup branch roles

The operator procedure in [RELEASING.md](../../RELEASING.md) requires two immutable backups before each `development` → `master` release promotion:

- `archive/master-yyyymmdd`: exact pre-merge `master` HEAD. This is mandatory because urgent or important changes may mean `master` differs from the previous development snapshot.
- `(main-change-deliverable)-release-version-yyyymmdd`: exact pre-merge `development` HEAD. This is mandatory because `development` is the sole routine development branch.

These are standard archive roles, not pre-authorized branch refs. For each release, add the exact planned names, base SHAs, purpose, and archive disposition to this register before creating either ref; commit that registry entry first. Then present the exact proposed refs and base SHAs to the operator and wait for an explicit GO covering those specific creations. **Backup creation is never automatic** and must not be triggered merely by starting the release procedure. After a history-preserving merge, do **not** require `master`, `development`, and the development backup to resolve to the same commit SHA. Verify the expected parent topology, that the development backup still resolves to the exact pre-merge development SHA, and that the resulting `master` tree equals the development backup tree. The merge commit on `master` is expected to make its ref one commit ahead. The master backup intentionally remains at its pre-merge commit. Retain both backups unchanged.

## Completed promotion record — 2026-12-27

PR #19 was merged with a history-preserving merge. At the time of post-merge verification, the refs were:
- `master`: `e1b10744e0ab13abf5f33e1e699bc6ac687882a6` (merge commit).
- `development`: `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`.
- `ffmpeg-v0.1.1-20261227`: `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120` (exact pre-merge development backup).
- `archive/master-20261227`: `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688` (exact pre-merge master backup).

At merge verification, the `master` merge commit had the same tree as the pre-merge development backup. Thus content/tree equality was verified, while commit identity differed by the expected merge commit. Subsequent documentation-only commits have advanced the live `development` HEAD; consult [PROJECT-STATUS.md](PROJECT-STATUS.md) or GitHub for its current SHA. Both backup refs remain unchanged. The promotion-time refs above supersede the older inventory below where it conflicts.

## Tracked refs and branch dispositions

| Branch | Purpose and role | Successor / handoff | Disposition and deletion criterion |
|---|---|---|---|
| `archive/master-20261227` | Exact pre-merge master backup at `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`; immutable recovery point for PR #19 promotion. | Pre-merge `master`; no forward handoff. | `archive`; retain unchanged. |
| `ffmpeg-v0.1.1-20261227` | Exact pre-merge development backup at `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`; preserves the promoted three-product integration. | Promoted to `master` by PR #19; remains a pre-merge snapshot. | `archive`; retain unchanged. |
| `master` | Default/entry-point and release branch. Carries current startup instructions, project handoff, branch policy, and CI branch-management configuration; receives approved product release candidates from `development`. | `development` is the sole routine work branch; reviewed operating docs/CI config are synchronized here through PRs. | `long-lived`; never delete. |
| `development` | Canonical active development line for all implementation and CI fixes. | Release candidates are promoted to `master` after validation and approval. | `long-lived`; current work branch. |
| `ffmpeg-integration` | Legacy name for the former active work line; the ref was absent from the complete branch listing checked after PR #16. Its disappearance time and actor are unverified. | Replaced by `development`. | `absent-unverified`; do not infer who deleted it or when. |
| `ffmpeg-v0.1.1-20261226` | Release snapshot matching `master` at `2b9d85b9fb350f6175425e67de009e53e57f035e`. | `master` release candidate baseline. | `archive`; retain unchanged. |
| `ffmpeg-v0.1.0-20261225` | Frozen feature snapshot from 2026-12-25; preserves the pre-follow-up state for comparison/rollback evidence. | `development` is the continuing work line. | `archive`; retain even though behind. Do not fast-forward or repurpose. |
| `archive/master-legacy` | Historical master baseline preserved for archaeology and comparison; HEAD `65e5a9dc4de4f4bd8e1e5c00f7c77b90fbf13238`. | No successor; read-only reference. | `archive`; retain. |
| `archive/master-20261226` | Backup of the pre-reconciliation master at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. | Superseded by the reconciled release line; read-only recovery point. | `archive`; retain. |
| `archive/ffmpeg-integration-20261226` | Backup of the pre-reconciliation development line at `ebb07879ac718839f7767f416419410bac1d939b`. | Superseded by `development`; read-only recovery point. | `archive`; retain. |
| `directshow-v0.1.0-20261224` | Historical DirectShow snapshot from 2026-12-24. | Current DirectShow implementation is maintained through the coordinated work on `development`. | `archive`; retain as historical evidence. |


## Non-current branch records

The following refs are **not present in the live branch list checked on 2026-12-27**. They are retained here only as lifecycle/history records, not as active or retained branches. Their absence does not establish who deleted them or by what mechanism.

| Branch | Last recorded purpose / HEAD | Current status |
|---|---|---|
| `archive/ffmpeg-integration-20261226` | Pre-reconciliation development snapshot; last recorded HEAD `ebb07879ac718839f7767f416419410bac1d939b`. | Absent from the live branch list on 2026-12-27. Last known disposition was archive; current absence and deletion timing/actor are unverified. |
| `dependabot/github_actions/actions/github-script-9.0.0` | Dependabot update branch for PR #7; PR #7 was merged to `master` at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. | Absent from the live branch list on 2026-12-27. The dependency update is already present on `development`; deletion timing/actor are not attributed. |
| `backup/pre-directshow-asc-s-2026-12-27` | Unplanned duplicate of `development`; last recorded HEAD `a6c7ccc12c3640bee00216f7fa51464074c2d553`. | Absent from the live branch list on 2026-12-27. Its content was already present on `development`; deletion timing/actor are not attributed. |

## Historical ref snapshot — 2026-12-26

This table records the branch inventory before the 2026-12-27 PR #19 promotion. It is retained as historical context and is not the current ref inventory. For the promotion-time refs and subsequent development documentation commits, see the completed promotion record above and [PROJECT-STATUS.md](PROJECT-STATUS.md).

| Branch | HEAD SHA | Role |
|---|---|---|
| `development` | See [PROJECT-STATUS.md](PROJECT-STATUS.md) for the current code HEAD | Sole routine work branch |
| `master` | `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688` | Default / release branch |
| `ffmpeg-v0.1.1-20261226` | `2b9d85b9fb350f6175425e67de009e53e57f035e` | Immutable v0.1.1 release snapshot |
| `ffmpeg-v0.1.0-20261225` | `84037dd7820d8c670d327d9005ceeae5e7547987` | Immutable historical snapshot |
| `directshow-v0.1.0-20261224` | `c10ad8bf8dcd1212d6d795b7b674781455ae942b` | Immutable historical snapshot |
| `archive/ffmpeg-integration-20261226` | `ebb07879ac718839f7767f416419410bac1d939b` | Immutable recovery snapshot |
| `archive/master-20261226` | `19cf891aacf5a7e7738c40f4c314fdefbad493cf` | Immutable recovery snapshot |
| `archive/master-legacy` | `65e5a9dc4de4f4bd8e1e5c00f7c77b90fbf13238` | Immutable historical baseline |


2026-12-26 branch-history note: commit `5c743b830f07127e8fb1427191caa746dca19a09` briefly added the ACM Manager probe file to `master` because the creation operation omitted the target branch. Commit `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688` immediately deleted that file. The file is absent from the current `master` tree; the add/delete commits remain in history, and no force rewrite was performed. The development branch now contains master as a second parent through the PR #19 synchronization merge.

2026-12-27 corrective record: the backup ref above was created without the required pre-creation registry entry. GitHub comparison confirmed it was identical to `development` at `a6c7ccc12c3640bee00216f7fa51464074c2d553` (zero ahead/behind commits); no PR targeted it, and no development work was moved to it. A later GitHub branch search verified the ref absent on 2026-12-27. The deletion actor and mechanism are unknown; this record does not attribute the deletion.

Refresh the tracked-ref table whenever a live branch is created, deleted, or promoted. Keep absent/deleted refs in the non-current or historical records, never mixed into the live inventory. Detailed prior cleanup decisions are retained in [branch register history](../development/history/BRANCH-REGISTER-HISTORY-2026-12-26.md).
