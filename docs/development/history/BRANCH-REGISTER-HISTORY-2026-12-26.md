Historical branch cleanup candidates, prior hand-off snapshots, and the superseded planned ACM reference-branch proposal. The current registry is docs/project/BRANCH-REGISTER.md.

---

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
