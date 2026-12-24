# Project status and handoff

Snapshot: 2026-12-25 02:52 JST  
Working branch: ffmpeg-integration  
Branch HEAD at snapshot: 833d568ee444045b9508ee95d079c6cce35a3e0f

Start here for current cross-component work. Verify branch HEAD, issue state and Actions results at the start of each session.

## Objective

Preserve the original ACM codec while developing Windows x64 MFT/CLI, DirectShow and FFmpeg 9.1 integration. See [README](README.md) for entry points and [AGENTS.md](AGENTS.md) for working rules.

## Component status

| Component | Status | Evidence / next step |
|---|---|---|
| Original ACM | Preserved | [Original README](readme.txt) |
| MFT / CLI | CI passing | Windows run [51635098430](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51635098430): 4/4 CTests, COM registration and packaging passed. Added regression for truncation of the final Ogg audio page across Mode 3 format/quality combinations; complete PCM from preceding pages remains byte-identical. |
| DirectShow | Core seek/Stop-Run/segment-stop and A/V timestamp matrices pass | [PCM/seek matrix 51626111759](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51626111759): 7/7 legacy plus six tags; all segment-stop PCM matched the full-decode prefix byte-for-byte; Stop/Run alignment stayed within 1,024 frames. Repeat [run 51634827957](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634827957) passed 7/7 seek/Stop-Run/segment-stop and 6/6 A/V timestamp tests. The static-fixture A/V metrics remain 0 start delta, 38.08 ms full-playback end delta, and 0–64.31 ms segment-stop end delta. A dependency-free moving-picture AVI generator and per-frame content-variation assertion have been added; validation is running in [run 51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547). |
| Full Windows package | Prior run passed; latest rerun in progress | [Run 51625854283](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51625854283) passed both package and DirectShow jobs. Rerun [51634923197](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634923197): package job passed; DirectShow integration CTest is in progress. |
| FFmpeg | Six-tag round-trip/runtime and portable Windows package baselines pass; stable-release qualification remains open | [Technical log](ffmpeg/INTEGRATION-STATUS.md); [Linux baseline 51581097672](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672). |
| CI / operations | Retention policy documented; inventory current | [CI operations](ffmpeg/CI-OPERATIONS.md). No workflow runs or artifacts deleted in this work. |

## Current verified technical results

- The diagnostic AVI preparation is limited to DirectShow test copies. Canonical FFmpeg-generated fixture artifacts remain unchanged.
- Legacy plus all six generated tags pass active seek, Stop/Run and five-second segment-stop. Segment-stop PCM is byte-for-byte identical to the same-length prefix of the full-decode baseline.
- Stop/Run alignment remains within the established 1,024-frame limit; two generated tags reached the limit exactly. Do not relax this bound.
- Six generated tags pass A/V timestamp alignment for full playback and segment-stop. This checks sample timestamps; it does not prove visible synchronization with moving picture content because the current AVI video track is static.
- The shared decoder regression suite now truncates the final audio Ogg page by one byte and verifies that previously decoded complete-page PCM remains an exact prefix. Windows MFT CI passed 4/4 with this test.
- The full Windows package + DirectShow rerun is [51634923197](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634923197); the package job succeeded and the DirectShow matrix is running. The targeted static-fixture rerun [51634827957](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634827957) passed 7/7 and 6/6. The moving-picture frame-content matrix [51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547) is in progress. Do not mark the latter two workflows passed until their conclusions are success.

## Open work, in priority order

1. Verify full Windows rerun 51634923197, including the PCM-prefix and six-tag A/V CTests; inspect logs and artifacts.
2. Verify moving-picture generation and frame-content checks in run 51636671547; if successful, switch the full Windows workflow's video source to the generated moving AVI and rerun integration.
3. Once full integration is confirmed, close issue #3 if its segment-stop and seek/Stop-Run acceptance criteria remain satisfied.
5. Expand pause/resume, reconnect/discontinuity, malformed/truncated AVI and Ogg, original-codec fixture, FFmpeg FATE and real-world media coverage.
6. Recheck portable packaging and compatibility before any stable release.

## Operations

- Live Actions artifact inventory: 107 unexpired artifacts / 663,961,407 bytes total; ffmpeg-integration: 79 / 646,090,174 bytes; master: 28 / 17,871,233 bytes. Queried 2026-12-24 17:03 UTC across both API pages.
- Feature-branch workflow-run count: 1,326 at the same snapshot. Artifact/run retention policy: newest 3 artifacts per name and newest 20 completed runs per workflow; preserve active and documented references; leave master untouched.
- No artifacts or workflow runs were deleted. Do not prune history without reviewing the current candidate set and obtaining explicit user approval.
- Use GitHub connector and hosted CI; do not assume a local checkout or ask the user to run local commands.

## Issues and evidence

- [#2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [#3 DirectShow segment-stop investigation](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)
- Detailed experiment history and metrics: [ffmpeg/INTEGRATION-STATUS.md](ffmpeg/INTEGRATION-STATUS.md)
- CI policy and live inventory: [ffmpeg/CI-OPERATIONS.md](ffmpeg/CI-OPERATIONS.md)

Update this snapshot after meaningful changes. Record exact run IDs and verified conclusions; never treat queued or running workflows as passed.
