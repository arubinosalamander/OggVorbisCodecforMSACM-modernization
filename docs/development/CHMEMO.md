# Change Memo (CHMEMO)

Internal working notes for user-visible changes made after the most recent published GitHub Release and intended for the next release. This is not a task log, CI diary, experiment notebook, or user-facing changelog.

## Working rules

- Record only user-visible changes since the last successfully published Release.
- For each item, state the affected component, behavior, compatibility impact, limitations, and validation state.
- Keep implementation/experiment details and full run evidence in the owning technical document or `PROJECT-STATUS.md`; link rather than duplicate them.
- Keep provisional items marked as such until the relevant product validation is complete.
- At release preparation, compare this memo with the source diff and the last published tag, then reconcile it with the root `CHANGELOG.md` and the approved Release body.
- Do not clear entries until the coordinated Release is published and reconciled. Then retain this file as an empty template.

## Pending user-visible changes since v0.1.3

- **Mode 3/3+ external profile sidecar — implemented; release-pending:** The `vorbis.exe` CLI and FFmpeg 9.1 adapter can export/import the exact complete three-header Ogg-page bundle. Import bypasses the fixed profile-table lookup. The sidecar is bounded to 1 MiB and validated as exactly the three Vorbis headers; there is no silent table fallback. Default fixed-table behavior is unchanged. DirectShow and MFT do not expose this option. Cross-component validation is recorded in [PROJECT-STATUS.md](../project/PROJECT-STATUS.md) and [the external-profile experiment](MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).
- **RC3 Vorbis coupling arithmetic — implemented; release-pending:** The product and isolated experiment RC3 `psy.c` paths preserve legacy float arithmetic for normal finite sums and use double recomputation only for zero, subnormal, or overflowing float sums. This avoids changing normal encoded output while hardening exceptional arithmetic. A/B/C packet and PCM comparisons, numerical boundary/random probes, product CI, experiment codec CI, CodeQL, and the libvorbis ASan regression passed; exact run/commit evidence is retained in [PROJECT-STATUS.md](../project/PROJECT-STATUS.md). This has not been published in a Release.

## Excluded from this memo

- Documentation taxonomy/hand-off maintenance and issue wording: repository-management changes, not user-visible product changes.
- `experiments/` reverse-engineering results: internal specification evidence; keep them in the experiment/design documents.
- `OVCM-repair/` and the experimental mode converter: separate unshipped utility/prototype, not part of the three product packages.
- CI-only changes and historical compatibility limitations already documented in v0.1.3: do not repeat them as new release changes.
