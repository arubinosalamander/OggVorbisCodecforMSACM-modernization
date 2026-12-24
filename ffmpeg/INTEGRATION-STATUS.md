# FFmpeg integration status

Last updated: 2026-12-24

This file is the technical progress log for FFmpeg integration and the related DirectShow playback/seek validation. Keep entries limited to technical information. Do not add personal or account-identifying information.

## Scope

- Integrate the OVCM codec with FFmpeg.
- Validate FFmpeg decode/encode, container interoperability, and random-access seeking.
- Validate the DirectShow playback path against FFmpeg-generated AVI fixtures for all six legacy OVCM tags.
- Track Windows SDK/toolchain compatibility.

## Confirmed findings

- DirectShow seek assertions were corrected. A new segment may reset output sample timestamps, so checking for a timestamp beyond five seconds is not a valid success criterion.
- Seek success should instead be checked using the segment discontinuity flag, the requested seek position, and PCM comparison.
- Earlier Windows CI passed the supplied `0x6771` AVI fixture for normal playback, return to start, seek after Stop, and active-playback seek to five seconds.
- The first six-tag attempt exposed a DirectShow connection failure for tag `0x674f`: FFmpeg's VBR AVI output may set `nBlockAlign=0`. The DirectShow side was changed to accept `nBlockAlign=0` or `1`.
- The current workflow generates AVI fixtures for all six tags: `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`, then runs DirectShow graph and active-seek tests against them.
- Windows SDK compatibility adjustments are part of this integration effort and remain in the verification scope.

## Latest CI snapshot

- Branch: `ffmpeg-integration`
- Commit: `45633924d2026179553dac090e1083c892647301`
- Workflow: FFmpeg Windows test package, run #195.
- [GitHub Actions run](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577183329)
- At the time of this update, the bridge build and FFmpeg fetch/patch steps had passed. The FFmpeg compilation step was still running.
- The separate Vorbis MFT Windows x64 workflow for the same commit had completed successfully.

## Next checks

1. Confirm FFmpeg compilation and portable package assembly.
2. Confirm portable package tests, including fixture decode and random-access seek comparisons.
3. Confirm the dependent Windows 2022 DirectShow six-tag graph/active-seek matrix.
4. On failure, inspect and preserve CTest logs/artifacts; record the failing tag, seek mode/position, HRESULT or assertion, and relevant log excerpt.
5. Recheck Windows SDK compatibility changes against the current Windows runner/toolchain.

## Update policy

Append dated technical findings, test outcomes, and relevant commit/run links here. Keep personal data out of this file, commit messages, and test artifacts.