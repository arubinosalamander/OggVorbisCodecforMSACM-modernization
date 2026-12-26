# FFmpeg integration status

Tags: STS / SCP / BLD / TST / CI | Owner: `ffmpeg/INTEGRATION-STATUS.md` | Updated: 2026-12-26

## Current implementation

- FFmpeg 9.1 is pinned to immutable upstream commit `74e4393595cf2b5857f0da925c4e0dd74ea306e`.
- `ffmpeg/patches/n9.1/` contains only OVCM-owned integration patches and patch tooling. The upstream FFmpeg source is not vendored into the repository: Linux and Windows restore a bare Git object cache keyed by the exact commit, then create clean worktrees. Compiler outputs are reused through ccache.
- The Windows package workflow also restores the MSYS2 package environment and FFmpeg compiler cache. Configure, linking, packaging, and tests still run; unchanged compilation units are reused.

## Verified results

- **Linux runtime:** [run 51908355425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51908355425), source `fff9616`, passed. The bridge and FFmpeg CLI built; all six WAV/Wave64/AVI fixtures passed decode and seek checks; 22.05 kHz mono cases and non-seekable pipe round trips passed. No WAV/AVI fixture failures. ccache reported 252/324 cacheable calls (77.78%).
- **Windows standalone package:** [run 51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579), source `2051a6e`, passed. It validated all six WAVE/Wave64 seek cases, all six AVI headers and full decodes, and execution without the MSYS2 runtime PATH. ccache reported 64/84 cacheable calls (76.19%).
- **Patch check:** [run 51909301585](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909301585), source `5eb22c3`, passed patch application, idempotency, adapter compilation, registration and six-tag checks.
- **Coordinated Windows packages:** [run 51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) built and validated the MFT/CLI and FFmpeg packages, and passed the DirectShow package job. The FFmpeg package was staged and passed its clean-PATH runtime test; all six compressed-WAVE and AVI fixtures were decoded, and all six tags were encoded. Windows ccache reported 84/108 cacheable calls (77.78%).
- **DirectShow Windows matrix:** in run 51907701620, CTest passed 19/19: six AVI graph seeks, six temporary duration-normalized WAV graph seeks, six A/V-sync tests, and one additional test. sccache reported 59/59 hits (100%).
- The coordinated workflow's overall conclusion was `cancelled` because its upstream FATE job did not complete and tag-only publication jobs were not applicable to this branch run. Do not treat this as an FATE pass or a published release.
- A newer coordinated run [51909497299](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909497299) is pending. Its DirectShow CTest command uses `--parallel 6` to avoid the sequential 11-minute test stage.

## Validation boundaries

- The Windows FFmpeg package gate validates WAVE/Wave64 random access, AVI header metadata, and AVI full decode. It does **not** claim FFmpeg 9.1 AVI random-seek success: the n9.1 AVI demuxer has shown inconsistent mapping of OVCM VBR index entries to the byte-clock. DirectShow graph tests are the current Windows AVI random-seek authority.
- The canonical non-plus WAVE headers retain their legacy nominal `nAvgBytesPerSec`. Windows WAVE Parser seek tests use temporary duration-normalized copies because the unchanged header makes the parser estimate only about three seconds for a twelve-second stream. Passing the normalized test does not establish seek compatibility with the unchanged file.
- Do not infer DirectShow or ACM behavior from FFmpeg CLI/API results. The original ACM driver is reference-only and is not part of this product integration.

## Next actions

1. Finish the current PR #19 FFmpeg runtime check on the latest documentation-only head; confirm the canonical fixture integrity, FFmpeg build, six-tag/container/seek matrix, independent native-Vorbis PCM comparison, and preserved diagnostics.
2. Keep this component's automated results linked from [PROJECT-STATUS.md](../docs/project/PROJECT-STATUS.md). Do not create new WMP/ACM manual-test tasks for this integration candidate.
3. After PR #19 is promoted, handle vulnerability/dependency review and additional FFmpeg features on a separate, explicitly scoped branch. Keep those changes out of the current integration PR.

WMP-specific parser behavior and Vorbis ACM implementation/seek work are deferred; neither is an FFmpeg integration acceptance gate.

Last updated: 2026-12-27
Working branch: `development`
