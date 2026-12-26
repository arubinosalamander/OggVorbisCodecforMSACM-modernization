# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-26

## Current hand-off

- Working branch: `development`.
- Product scope: MFT/CLI, DirectShow, and FFmpeg 9.1. The original ACM source/binary are reference-only; ACM variants are opt-in experiments, never installed or packaged.
- Latest HEAD when this hand-off was written: `2051a6efb0d4aedc46d70b55f0f7729c815abbca`.
- Canonical `test-data/` WAV/AVI fixtures and manifest remain immutable during ordinary tests.
- The user's observed behavior remains the acceptance target: WAV playback works but WAV seeking is problematic; AVI playback and seeking work in the tested player.

## Verified state

| Area | State | Evidence / boundary |
|---|---|---|
| DirectShow build + graph | Verified | Windows run [51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705): 12/12 graph seek tests passed (six AVI, six temporary duration-normalized WAV copies); 6/6 A/V sync tests passed. sccache: 59/59 compile requests hit (100%). |
| MFT/CLI | Verified on latest targeted run | Windows run [51904577166](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904577166) succeeded. |
| FFmpeg Linux | Verified at prior code state | Run [51905105817](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905105817) succeeded; bridge CTest passed and ccache reported 252/324 calls cacheable (77.78%). A fresh run is queued for current HEAD. |
| FFmpeg patch check | In progress | Run [51905667487](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905667487), current HEAD. |
| FFmpeg Windows package | In progress | Run [51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579), current HEAD. The previous run [51904587607](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904587607) failed because the AVI header validator required two unindexed Mode-1 JUNK header chunks, while a freshly encoded AVI correctly kept its header pages in the indexed audio stream. The validator now accepts either valid layout; this correction is awaiting a fresh Windows result. |
| Coordinated Windows validation | Pending | Run [51905667490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905667490), current HEAD. |
| FFmpeg upstream | Pinned | FFmpeg 9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`; bare Git objects and compiler caches are reused. Do not vendor a duplicate upstream source tree. |

## WAV seeking diagnosis

- The non-plus canonical WAVE tags `0x674f`, `0x6750`, and `0x6751` retain the legacy nominal `nAvgBytesPerSec=56,250`, but their compressed data sizes imply only about 2.95–3.01 seconds. Their `fact` chunks indicate 12 seconds. The Windows WAVE Parser therefore estimates the wrong duration/time-to-byte mapping.
- DirectShow WAV graph tests pass only on temporary copies whose average byte rate is normalized to the 12-second PCM reference. This isolates the decoder graph path; it does not establish seeking on the unchanged canonical headers.
- The canonical corpus must remain unchanged. The next user-level diagnostic is an original-file versus normalized-copy comparison in the actual player, while identifying whether it uses ACM or a WAVE Parser/other decoder.
- The original ACM's synchronous restart flag is `ACM_STREAMCONVERTF_START`. `ACMDM_STREAM_RESET` is not a synchronous seek fix. The baseline and opt-in START-reset variants exist but have not yet been built and behaviorally compared.

See [cross-component seeking design](../development/SEEKING-DESIGN.md) and [ACM experiment protocol](../development/ACM-SEEK-EXPERIMENT.md).

## Next actions

1. Poll the current-head FFmpeg patch check, Linux runtime, Windows package, and coordinated Windows runs. Record results only after completion.
2. If the corrected Windows AVI header validator passes, inspect the rest of the package matrix and close any remaining runtime failure rather than weakening checks.
3. Build the original ACM baseline and opt-in `ACM_STREAMCONVERTF_START` variant in the manual-only workflow; compare sequential decode and replay-from-zero after EOS, then reproduce the actual application's seek call sequence.
4. Reproduce the user's WAV seek issue with the exact player and unchanged file; compare against a temporary duration-normalized copy. Do not infer a player fix from DirectShow's normalized-copy test.
5. Keep FFmpeg AVI demuxer seeking separate from DirectShow and ACM. DirectShow remains the current Windows AVI seek test authority.
6. Update this file only when the verified state or next action changes. Keep detailed failed-run diagnostics in `docs/development/history/`, not appended here.

## Ownership and operating references

- [Documentation map and classification](../README.md)
- [Branch lifecycle](BRANCH-REGISTER.md)
- [CI policy and workflow map](CI-OPERATIONS.md)
- [Build/test commands](LOCAL-TEST-COMMANDS.md)
- [Current FFmpeg technical status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Issue #2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [PR #19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19)
