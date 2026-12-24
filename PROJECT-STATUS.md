# Project status and handoff

Snapshot: 2026-12-25 03:18 JST  
Working branch: ffmpeg-integration  
Branch HEAD at snapshot: 7eafc693900e6e698b8cdae4920333f368624e4a

Start here for current cross-component work. Verify branch HEAD, issue state and Actions results at the start of each session.

## Objective

Preserve the original ACM codec while developing Windows x64 MFT/CLI, DirectShow and FFmpeg 9.1 integration. See [README](README.md) for entry points and [AGENTS.md](AGENTS.md) for working rules.

## Component status

| Component | Status | Evidence / next step |
|---|---|---|
| Original ACM | Preserved | [Original README](readme.txt) |
| MFT / CLI | CI passing | Windows run [51635098430](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51635098430): 4/4 CTests, COM registration and packaging passed. Added regression for truncation of the final Ogg audio page across Mode 3 format/quality combinations; complete PCM from preceding pages remains byte-identical. |
| DirectShow | Core seek/Stop-Run/segment-stop and A/V timestamp matrices pass | [PCM/seek matrix 51626111759](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51626111759): 7/7 legacy plus six tags; all segment-stop PCM matched the full-decode prefix byte-for-byte; Stop/Run alignment stayed within 1,024 frames. Repeat [run 51634827957](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634827957) passed 7/7 seek/Stop-Run/segment-stop and 6/6 A/V timestamp tests. The static-fixture A/V metrics remain 0 start delta, 38.08 ms full-playback end delta, and 0–64.31 ms segment-stop end delta. Moving-picture matrix [51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547) passed 6/6; every test observed 300 changing frames during full playback and 126 during segment-stop, with A/V starts and full-playback ends aligned and segment-stop end deltas 0–64.31 ms. |
| Full Windows package | Prior run passed; latest rerun in progress | [Run 51625854283](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51625854283) passed both package and DirectShow jobs. Rerun [51634923197](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634923197): package job passed; seven seek/Stop-Run/segment-stop tests passed; six A/V tests failed because the full workflow supplied audio-only fixtures. The workflow fixture-generation gap is corrected in [run 51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681). |
| FFmpeg | Six-tag round-trip/runtime and portable Windows package baselines pass; stable-release qualification remains open | [Technical log](ffmpeg/INTEGRATION-STATUS.md); [Linux baseline 51581097672](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672). |
| CI / operations | Retention policy documented; inventory current | [CI operations](ffmpeg/CI-OPERATIONS.md). No workflow runs or artifacts deleted in this work. |

## Current verified technical results

- The diagnostic AVI preparation is limited to DirectShow test copies. Canonical FFmpeg-generated fixture artifacts remain unchanged.
- Legacy plus all six generated tags pass active seek, Stop/Run and five-second segment-stop. Segment-stop PCM is byte-for-byte identical to the same-length prefix of the full-decode baseline.
- Stop/Run alignment remains within the established 1,024-frame limit; two generated tags reached the limit exactly. Do not relax this bound.
- Six generated tags pass A/V timestamp alignment for full playback and segment-stop. This checks sample timestamps; it does not prove visible synchronization with moving picture content because the current AVI video track is static.
- The shared decoder regression suite now truncates the final audio Ogg page by one byte and verifies that previously decoded complete-page PCM remains an exact prefix. Windows MFT CI passed 4/4 with this test.
- The full Windows rerun [51634923197](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634923197) failed only in its six A/V tests because the DirectShow job had downloaded audio-only fixtures. The full workflow now regenerates video-bearing fixtures from the same-run FFmpeg artifact; corrected run [51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681) passed its package job and is running the DirectShow matrix. The targeted static-fixture rerun [51634827957](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634827957) passed 7/7 and 6/6. The moving-picture frame-content matrix [51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547) passed. Do not mark the latter two workflows passed until their conclusions are success.

## Open work, in priority order

1. Verify corrected full integration run 51638261681, including the six video-bearing A/V CTests.
2. Once the corrected full integration passes, close issue #3 if its segment-stop and seek/Stop-Run acceptance criteria remain satisfied.
5. Expand pause/resume, reconnect/discontinuity, malformed/truncated AVI and Ogg, original-codec fixture, FFmpeg FATE and real-world media coverage.
6. Recheck portable packaging and compatibility before any stable release.

## Operations

- Live Actions artifact inventory: 115 unexpired artifacts / 757,411,945 bytes total; ffmpeg-integration: 87 / 739,540,712 bytes; master: 28 / 17,871,233 bytes. Queried 2026-12-24 UTC across both API pages.
- Feature-branch workflow-run count: 1,335 at the same snapshot. Artifact/run retention policy: newest 3 artifacts per name and newest 20 completed runs per workflow; preserve active and documented references; leave master untouched.
- No artifacts or workflow runs were deleted. Do not prune history without reviewing the current candidate set and obtaining explicit user approval.
- Use GitHub connector and hosted CI; do not assume a local checkout or ask the user to run local commands.

## Issues and evidence

- [#2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [#3 DirectShow segment-stop investigation](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)
- Detailed experiment history and metrics: [ffmpeg/INTEGRATION-STATUS.md](ffmpeg/INTEGRATION-STATUS.md)
- CI policy and live inventory: [ffmpeg/CI-OPERATIONS.md](ffmpeg/CI-OPERATIONS.md)

Update this snapshot after meaningful changes. Record exact run IDs and verified conclusions; never treat queued or running workflows as passed.
