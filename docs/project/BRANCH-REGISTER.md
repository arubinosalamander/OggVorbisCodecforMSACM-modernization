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
| `ffmpeg-v0.1.2-20261228` | Exact post-merge `master` snapshot for the v0.1.2 promotion. | Archive |

## Current backup pointers

Only `master` is a backup target for promotion. These pointers are the canonical record; update them after verifying the actual refs and SHAs. A skipped pre-merge backup does not replace the latest pre-merge pointer.

| Role | Ref | Exact SHA | Date / interpretation |
|---|---|---|---|
| Latest pre-merge master backup | `archive/master-20261227` | `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688` | 2026-12-27; exact pre-PR #19 master tip |
| Latest post-merge backup | `ffmpeg-v0.1.2-20261228` | `f84ae3c920b79d928769d02c43efba63f64ddb03` | 2026-12-28; exact post-PR #34 master tip for v0.1.2 |

The previous one-time transition exception has been consumed. Use the exact post-merge backup above as the comparison baseline for the v0.1.3 promotion.

## Backup lifecycle

- Before promotion, compare the current `master` tree with `ffmpeg-v0.1.2-20261228`. The trees differ: current `master` (`546520cea38d7783bfbfe2bfc7aa5de25d7ee14e`) includes a CodeQL workflow update after the v0.1.2 post-merge snapshot (`f84ae3c920b79d928769d02c43efba63f64ddb03`). A pre-merge backup is therefore required. Proposed ref: `archive/master-20261228`, based on exact current `master` SHA `546520cea38d7783bfbfe2bfc7aa5de25d7ee14e`. **Not created; waiting for explicit operator GO.**
- After a successful promotion, always propose a backup of the exact post-merge master SHA named `<main-product>-<release-version>-yyyymmdd`, e.g. `ffmpeg-v0.1.1-20261228`. Use the actual backup date and release version.
- Before creating either ref, record the proposed name and base SHA and obtain explicit operator GO for that exact creation. Verify the resulting ref and update the pointers and inventory after creation. Do not create a development backup as part of this procedure.
- Verify merge parents and resulting tree against the merged development tip; do not require commit-SHA equality. Stop on unexpected differences. See [RELEASING.md](../../RELEASING.md) for the operator procedure.

Branch creation and deletion must be deliberate and approved. Do not create or delete a branch merely to tidy the repository. Before changing the live branch inventory, verify open PRs, unique commits, workflow dependencies, and release/tag dependencies. Obtain explicit user approval for the specific branch operation, then update this table to match the resulting live refs.
