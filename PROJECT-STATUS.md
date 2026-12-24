# Project status and handoff

Snapshot: 2026-12-25 (latest Actions inventory checked)  
Working branch: ffmpeg-integration  
Branch HEAD at snapshot: a43bad95b915649a8018c31ad88ab2c3b6cf48f6

Start here for current cross-component work. Verify branch HEAD, issue state and Actions results at the start of each session.

## Objective

Preserve the original ACM codec while developing Windows x64 MFT/CLI, DirectShow and FFmpeg 9.1 integration. See [README](README.md) for entry points and [AGENTS.md](AGENTS.md) for working rules.

## Component status

| Component | Status | Evidence / next step |
|---|---|---|
| Original ACM | Preserved | [Original README](readme.txt) |
| MFT / CLI | CI passing | Windows run [51635098430](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51635098430): 4/4 CTests, COM registration and packaging passed. Added regression for truncation of the final Ogg audio page across Mode 3 format/quality combinations; complete PCM from preceding pages remains byte-identical. |
| DirectShow | Full Windows integration passed 14/14; issue #3 resolved | [Run 51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681) passed all seven seek/Stop-Run/segment-stop and seven moving-picture A/V tests. Segment-stop PCM matched full-decode prefix byte-for-byte for legacy plus six tags; Stop/Run max delta 1,024 frames. All six A/V tests saw 300 changing frames in playback and 126 in segment-stop, zero start delta, and max end delta 64.31 ms within 80 ms. [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) closed on this evidence. A separate targeted run remains in progress but is not required for this full-workflow pass. |
| Full Windows package | Passed; fixture generation and integrated DirectShow matrix validated | [Run 51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681): both Windows package and DirectShow jobs succeeded; all 14 CTests passed. |
| FFmpeg | Six-tag round-trip/runtime and portable Windows package baselines pass; stable-release qualification remains open | [Technical log](ffmpeg/INTEGRATION-STATUS.md); [Linux baseline 51581097672](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672). |
| CI / operations | Least-privilege permissions added to FFmpeg patch/runtime workflows; retention policy documented | [CI operations](ffmpeg/CI-OPERATIONS.md). No workflow runs or artifacts deleted in this work. |
| Security / quality | Initial CodeQL C/C++ scan running; Dependabot and private reporting guidance added | [CodeQL run 51641575951](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641575951) is in progress. `.github/dependabot.yml` checks GitHub Actions weekly; `SECURITY.md` documents private reporting. Live Code Scanning/Dependabot/secret-scanning alert endpoints are not exposed by the current GitHub connector, so alert counts and settings remain unverified. |

## Current verified technical results

- The diagnostic AVI preparation is limited to DirectShow test copies. Canonical FFmpeg-generated fixture artifacts remain unchanged.
- Legacy plus all six generated tags pass active seek, Stop/Run and five-second segment-stop. Segment-stop PCM is byte-for-byte identical to the same-length prefix of the full-decode baseline.
- Stop/Run alignment remains within the established 1,024-frame limit; two generated tags reached the limit exactly. Do not relax this bound.
- Six generated tags pass A/V timestamp alignment for full playback and segment-stop. This checks sample timestamps; it does not prove visible synchronization with moving picture content because the current AVI video track is static.
- The shared decoder regression suite now truncates the final audio Ogg page by one byte and verifies that previously decoded complete-page PCM remains an exact prefix. Windows MFT CI passed 4/4 with this test.
- The full Windows integration [51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681) is now complete: package job succeeded and all 14 DirectShow CTests passed. Its six moving-picture A/V cases each observed 300 changing playback frames and 126 changing segment-stop frames; A/V starts and full-playback ends aligned, and the maximum segment-stop end delta was 64.31 ms against an 80 ms tolerance. Every segment-stop PCM capture matched the full-decode prefix byte-for-byte. The separate targeted run [51639423907](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51639423907) remains in progress.

## Open work, in priority order

1. Verify the first CodeQL result [51641575951](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641575951) and review any resulting code-scanning alerts.
2. Verify Linux runtime matrix [51641556832](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641556832) and patch check [51641551204](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641551204); patch check has passed, Linux runtime is in progress.
3. Inspect the still-running targeted DirectShow run [51639423907](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51639423907); the integrated full Windows workflow is already green.
4. Expand pause/resume, reconnect/discontinuity, malformed/truncated AVI and Ogg, original-codec fixture, FFmpeg FATE and real-world media coverage.
5. Recheck portable packaging and compatibility before any stable release.

## Operations

- Live Actions artifact inventory: 117 unexpired artifacts / 757,735,126 bytes total; ffmpeg-integration: 89 / 739,863,893 bytes; master: 28 / 17,871,233 bytes. Queried 2026-12-25 across both API pages.
- Feature-branch workflow-run count: 1,338 at the same snapshot. Artifact/run retention policy: newest 3 artifacts per name and newest 20 completed runs per workflow; preserve active and documented references; leave master untouched.
- No artifacts or workflow runs were deleted. Do not prune history without reviewing the current candidate set and obtaining explicit user approval.
- Use GitHub connector and hosted CI; do not assume a local checkout or ask the user to run local commands.

## Issues and evidence

- [#2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [#3 DirectShow segment-stop investigation](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)
- Detailed experiment history and metrics: [ffmpeg/INTEGRATION-STATUS.md](ffmpeg/INTEGRATION-STATUS.md)
- CI policy and live inventory: [ffmpeg/CI-OPERATIONS.md](ffmpeg/CI-OPERATIONS.md)

Update this snapshot after meaningful changes. Record exact run IDs and verified conclusions; never treat queued or running workflows as passed.
