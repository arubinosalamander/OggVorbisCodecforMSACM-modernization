# Branch register

Snapshot: 2026-12-27. This register lists **only branches that currently exist on GitHub**. It is not a branch-history log; deleted or absent refs are not recorded here.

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

Branch creation and deletion must be deliberate and approved. Do not create or delete a branch merely to tidy the repository. Before changing the live branch inventory, verify open PRs, unique commits, workflow dependencies, and release/tag dependencies. Obtain explicit user approval for the specific branch operation, then update this table to match the resulting live refs.
