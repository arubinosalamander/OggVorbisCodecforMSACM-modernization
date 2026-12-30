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

- **FFmpeg OVCM encoder presets — implemented; runtime-validation-pending:** omitted mode selects Mode 2+ (`0x6770`); omitted quality and bitrate select q=5 from the 88-profile table. Explicit mode/tag and quality/bitrate selection remain supported, with conflicts rejected and preset choices logged. Added `ffmpeg/tests/encoder-presets.sh`; it has not yet run against a rebuilt FFmpeg 9.1 binary.
- **CLI Mode 2+ default — implemented and MFT/CLI-validated:** `vorbis.exe` now selects Mode 2+ (`0x6770`) when encode mode is omitted. Explicit `-m` values remain authoritative; decode continues to select the mode from the input WAVE tag. Added CTest coverage for the omitted-mode default and an explicit Mode 1 override. MFT/CLI Windows x64 workflow [52744879323](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52744879323) passed all 10 CTest cases, the six-tag CLI encode/decode matrix, COM smoke test, and package build. This is a CLI default only; it does not change MFT media-type negotiation, DirectShow, FFmpeg, or historical-file decoding.
- **Mode 3/3+ external profile sidecar — implemented; release-pending:** The `vorbis.exe` CLI and FFmpeg 9.1 adapter can export/import the exact complete three-header Ogg-page bundle. Import bypasses the fixed profile-table lookup. The sidecar is bounded to 1 MiB and validated as exactly the three Vorbis headers; there is no silent table fallback. Default fixed-table behavior is unchanged. DirectShow and MFT do not expose this option. Cross-component validation is recorded in [PROJECT-STATUS.md](../project/PROJECT-STATUS.md) and [the external-profile experiment](MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).
- **Mode 2/2+/3/3+ in-band header compatibility — implemented; release-pending:** The MFT/CLI and FFmpeg 9.1 encoders now retain the original in-band BOS page and three Vorbis header packets for all six legacy tags. Mode 2/2+ continues to duplicate the two header pages in WAVEFORMATEX extra data; Mode 3/3+ continues to provide profile-derived out-of-band setup for seek. This corrects the previous headerless Mode 2/3 product output. Product MFT/CLI validation passed 8/8 tests in [run 52733938840](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938840); DirectShow integration passed in [run 52733938858](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938858), and the Linux FFmpeg runtime matrix passed in [run 52734633482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633482). The coordinated Windows package workflow is still running. Full format/experiment evidence is in [LEGACY-ACM-CODEC-FORMAT.md](LEGACY-ACM-CODEC-FORMAT.md) and [PROJECT-STATUS.md](../project/PROJECT-STATUS.md).
- **RC3 Vorbis coupling arithmetic — implemented; release-pending:** The product and isolated experiment RC3 `psy.c` paths preserve legacy float arithmetic for normal finite sums and use double recomputation only for zero, subnormal, or overflowing float sums. This avoids changing normal encoded output while hardening exceptional arithmetic. A/B/C packet and PCM comparisons, numerical boundary/random probes, product CI, experiment codec CI, CodeQL, and the libvorbis ASan regression passed; exact run/commit evidence is retained in [PROJECT-STATUS.md](../project/PROJECT-STATUS.md). This has not been published in a Release.

## Excluded from this memo

- Documentation taxonomy/hand-off maintenance and issue wording: repository-management changes, not user-visible product changes.
- `experiments/` reverse-engineering results: internal specification evidence; keep them in the experiment/design documents.
- `OVCM-repair/` and the experimental mode converter: separate unshipped utility/prototype, not part of the three product packages.
- CI-only changes and historical compatibility limitations already documented in v0.1.3: do not repeat them as new release changes.
