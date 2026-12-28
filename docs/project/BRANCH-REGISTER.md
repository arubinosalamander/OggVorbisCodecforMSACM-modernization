# Branch register

Snapshot: 2026-12-28. This register lists **only branches that currently exist on GitHub**. It is not a branch-history log; deleted or absent refs are not recorded here.

Routine development takes place on `development`. `master` is the release/entry-point branch. Update this table when the live branch inventory changes.

| Branch | Purpose | Role |
|---|---|---|
| `master` | Release/entry-point branch; receives approved release candidates from `development`. | Long-lived |
| `development` | Canonical branch for routine implementation, documentation, and CI work. | Long-lived |
| `archive/master-20261227` | Exact pre-merge `master` backup for the 2026-12-27 promotion. | Archive |
| `archive/master-20261226` | Earlier `master` recovery snapshot. | Archive |
| `archive/master-legacy` | Historical `master` baseline. | Archive |
| `directshow-v0.1.0-20261224` | Historical DirectShow snapshot. | Archive |
| `ffmpeg-v0.1.0-20261225` | Historical FFmpeg feature snapshot. | Archive |
| `ffmpeg-v0.1.1-20261226` | FFmpeg v0.1.1-era integration snapshot. | Archive |
| `ffmpeg-v0.1.1-20261227` | Exact pre-merge `development` backup for the 2026-12-27 promotion. | Archive |

## Current backup pointers

Only `master` is a backup target for promotion. These pointers are the canonical record; update them after verifying the actual refs and SHAs. A skipped pre-merge backup does not replace the latest pre-merge pointer.

| Role | Ref | Exact SHA | Date / interpretation |
|---|---|---|---|
| Latest pre-merge master backup | `archive/master-20261227` | `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688` | 2026-12-27; exact pre-PR #19 master tip |
| Latest post-merge backup (effective baseline) | `archive/master-20261227` | `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688` | 2026-12-27; operator-designated equivalent for the next comparison, not an exact post-merge snapshot |

For this transition only, the operator accepts the one-commit difference between `archive/master-20261227` and the post-PR #19 `master` as effectively equivalent. This is an explicit exception, not a general one-commit tolerance. The historical `ffmpeg-v0.1.1-20261227` is a development snapshot, not a master backup.

## Backup lifecycle

- Before promotion, compare the current `master` tree with the latest post-merge backup (or the explicitly recorded transition baseline). Ignore commit-only differences when trees match. If content differs, propose `archive/master-yyyymmdd` at the exact pre-merge master SHA; if equal, skip creation.
- After a successful promotion, always propose a backup of the exact post-merge master SHA named `<main-product>-<release-version>-yyyymmdd`, e.g. `ffmpeg-v0.1.1-20261228`. Use the actual backup date and release version.
- Before creating either ref, record the proposed name and base SHA and obtain explicit operator GO for that exact creation. Verify the resulting ref and update the pointers and inventory after creation. Do not create a development backup as part of this procedure.
- Verify merge parents and resulting tree against the merged development tip; do not require commit-SHA equality. Stop on unexpected differences. See [RELEASING.md](../../RELEASING.md) for the operator procedure.

Branch creation and deletion must be deliberate and approved. Do not create or delete a branch merely to tidy the repository. Before changing the live branch inventory, verify open PRs, unique commits, workflow dependencies, and release/tag dependencies. Obtain explicit user approval for the specific branch operation, then update this table to match the resulting live refs.
