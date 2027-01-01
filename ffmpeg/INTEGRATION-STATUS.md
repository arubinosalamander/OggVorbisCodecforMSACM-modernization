# FFmpeg integration status

Tags: STS / SCP / BLD / TST / CI | Owner: `ffmpeg/INTEGRATION-STATUS.md` | Updated: 2027-01-01

## Current implementation

## Encoder preset policy (development, 2026-12-30)

- The FFmpeg OVCM encoder now selects Mode 2+ (`0x6770`) when neither `-m`/`-mode` nor `-tag:a` is supplied. An explicit mode or tag remains authoritative; conflicting `-m` and `-tag:a` values fail.
- If neither legacy quality `-q:a`/`-quality` nor `-b:a` is supplied, the encoder selects q=5 from the existing 88-profile rate table for the input sample rate and channel count. Explicit `-q:a`/`-quality` selects that profile; explicit `-b:a` is retained when quality is omitted. Quality takes precedence when both are explicit.
- FFmpeg 9.1 initializes the generic audio bitrate option `ab` to 128 kbps even when `-b:a` is omitted. The OVCM codec now sets its codec-specific `b` default to zero via `FFCodecDefault`, allowing q=5 to activate without interfering with an explicit CLI bitrate.
- `-q:a` must resolve to an integer legacy index from 0 through 10; fractional values are rejected rather than truncated. At info log level, the encoder reports each preset it selects.
- Added `ffmpeg/tests/encoder-presets.sh` and integrated it into Linux runtime CI and the Windows product FFmpeg package job. It generates deterministic PCM inputs and checks q=5 across all eight sample-rate/channel rows in the legacy 88-profile table, plus q=0 and q=10. It also checks explicit `-b:a 96k` independently from q=5 and quality-over-bitrate precedence. The expanded regression and complete Linux FFmpeg runtime matrix passed in [run 52757042374](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52757042374). The Windows FFmpeg package and preset-specific validation passed in [run 52757042201](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52757042201); the later coordinated Windows package run [52760644201](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52760644201) also passed its FFmpeg package and release-assembly checks. CodeQL passed in [run 52760644179](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52760644179). Documentation validation on the preceding documentation head passed in [run 52764524341](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52764524341); the rights-policy follow-up is being validated separately.
- Decode remains tag-driven. Encode/decode cannot be inferred safely from the `.wav` extension because both PCM WAV and OVCM-compressed WAV use RIFF/WAVE; FFmpeg's normal output codec selection remains the direction switch.

- FFmpeg 9.1 is pinned to immutable upstream commit `74e4393595cf2b5857f0da925c4e0dd74ea306e`.
- `ffmpeg/patches/n9.1/` contains only OVCM-owned integration patches and patch tooling. The upstream FFmpeg source is not vendored into the repository: Linux and Windows restore a bare Git object cache keyed by the exact commit, then create clean worktrees. Compiler outputs are reused through ccache.
- The Windows package workflow also restores the MSYS2 package environment and FFmpeg compiler cache. Configure, linking, packaging, and tests still run; unchanged compilation units are reused.

### Legacy profile metadata — current normative rule

The encoder resolves the requested mode/quality to the original 88-profile table and sets `AVCodecContext.bit_rate` from that profile. The WAVE muxer must retain the resulting nominal `nAvgBytesPerSec`; it is the legacy profile selector, not a measured payload-duration byte clock. Do not post-process seekable WAVE headers to replace it with `data_size / duration`. The `fact` field is separate wrapper metadata (canonical corpus: 529,200 for non-PLUS, 9,792 for PLUS; PLUS fact is not the true duration). Mode 3/3+ OVM3 metadata is supplemental; the original ACM ignores it and reconstructs setup from the ordinary WAVEFORMATEX fields.

The repository-wide immutable ACM oracle has observed tag/profile/duration-dependent EOF frame differences (45,632/48,000 for one tested one-second Mode 1 case; see [compatibility matrix](../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md)). This is not an FFmpeg runtime pass/fail result. FFmpeg's own cross-compatibility against immutable ACM remains part of the four-product oracle scope; its current runtime gate is blocked by pre-refresh corpus validation.

## Historical validation results (exact source revisions listed)

- **Linux runtime:** [run 51908355425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51908355425), source `fff9616`, passed. The bridge and FFmpeg CLI built; all six WAV/Wave64/AVI fixtures passed decode and seek checks; 22.05 kHz mono cases and non-seekable pipe round trips passed. No WAV/AVI fixture failures. ccache reported 252/324 cacheable calls (77.78%).
- **Windows standalone package:** [run 51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579), source `2051a6e`, passed. It validated all six WAVE/Wave64 seek cases, all six AVI headers and full decodes, and execution without the MSYS2 runtime PATH. ccache reported 64/84 cacheable calls (76.19%).
- **Patch check:** [run 51909301585](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909301585), source `5eb22c3`, passed patch application, idempotency, adapter compilation, registration and six-tag checks.
- **Coordinated Windows packages:** [run 51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) built and validated the MFT/CLI and FFmpeg packages, and passed the DirectShow package job. The FFmpeg package was staged and passed its clean-PATH runtime test; all six compressed-WAVE and AVI fixtures were decoded, and all six tags were encoded. Windows ccache reported 84/108 cacheable calls (77.78%).
- **DirectShow Windows matrix:** in run 51907701620, CTest passed 19/19: six AVI graph seeks, six temporary duration-normalized WAV graph seeks, six A/V-sync tests, and one additional test. sccache reported 59/59 hits (100%).
- The coordinated workflow's overall conclusion was `cancelled` because its upstream FATE job did not complete and tag-only publication jobs were not applicable to this branch run. Do not treat this as an FATE pass or a published release.
- The later coordinated run [51909497299](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909497299) completed with conclusion `cancelled`; it is not pending and is not a successful full qualification.

## Validation boundaries

- The Windows FFmpeg package gate validates WAVE/Wave64 random access, AVI header metadata, and AVI full decode. It does **not** claim FFmpeg 9.1 AVI random-seek success: the n9.1 AVI demuxer has shown inconsistent mapping of OVCM VBR index entries to the byte-clock. DirectShow graph tests are the current Windows AVI random-seek authority.
- The canonical non-plus WAVE headers retain their legacy nominal `nAvgBytesPerSec`. Windows WAVE Parser seek tests use temporary duration-normalized copies because the unchanged header makes the parser estimate only about three seconds for a twelve-second stream. Passing the normalized test does not establish seek compatibility with the unchanged file.
- Do not infer DirectShow or ACM behavior from FFmpeg CLI/API results. The original ACM driver is reference-only and is not part of this product integration.

## Current hand-off — 2026-12-30

- PR #34 has been merged into `master`; the three-product integration baseline described above is included in the published v0.1.2 prerelease. The historical run IDs above remain evidence for the commits they actually tested; they are not claims about the current `development` HEAD.
- This document is the FFmpeg component status record, not the repository-wide release hand-off. Current release scope, branch state, and next repository actions are owned by [PROJECT-STATUS.md](../docs/project/PROJECT-STATUS.md).
- No new FFmpeg implementation or validation action is implied by the completion of PR #19. For a later FFmpeg change, first identify the changed component and exact source SHA, then run the applicable gates in [CI-OPERATIONS.md](../docs/project/CI-OPERATIONS.md) and record the resulting evidence here.
- Keep the established boundary: FFmpeg 9.1 CLI/API results do not establish DirectShow or ACM behavior; the AVI random-seek limitation remains separate from DirectShow graph-seek results.

Last updated: 2026-12-30
Working branch: `development`

WMP-specific parser behavior and Vorbis ACM implementation/seek work are deferred; neither is an FFmpeg integration acceptance gate.



## Mode 1 and external Mode 3 work (development, 2026-12-30)

- Mode 3 external profile support is implemented in the shared bridge, CLI, and FFmpeg 9.1 codec adapters. It exports/imports the exact complete three-header Ogg-page bundle; the fixed RC3 product table and generated upstream table remain the defaults. CLI sidecar parity and rejection tests passed in the Windows MFT workflow. FFmpeg Linux runtime run [52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed, including Mode 3/3+ sidecar export/import parity and malformed-profile rejection.
- The FFmpeg private options are `profile_out` (encoder) and `profile_in` (decoder), available only for Mode 3/3+. They use a bounded 1 MiB sidecar and fail without table fallback.
- The canonical Mode 1 674f AVI keeps its BOS/header pages in one unindexed JUNK chunk. The original file is rejected when the AVI demuxer does not deliver BOS. A derived test AVI indexes the preserved two-page header bundle; DirectShow passed the full graph suite (run 52596686316), and FFmpeg decoded the restored fixture with zero PCM error (full runtime run 52596686298).
- Mode 1 WAVE headers are in-band. The in-process seek test primes the decoder, and the adapter resets the existing decoder with zero preroll on start-seek metadata, preserving cached headers. Repeated same-context seeks and nonzero output-side trims passed in Linux runtime run 52596686298. Nonzero input-side seeks before the first Mode 1 header remain unsupported.
