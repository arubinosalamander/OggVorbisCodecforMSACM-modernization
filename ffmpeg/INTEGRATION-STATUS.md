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

Branch: `ffmpeg-integration`

- FFmpeg 9.1 Linux runtime run #320: **success** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577727434
  - Bridge build, FFmpeg 9.1 patch/configure/build and codec registration passed.
  - Existing AVI fixture decode and AVI seek/reset passed.
  - Six-tag WAV, Wave64, and AVI round-trip/seek/PCM-comparison matrix passed.
  - 22050 Hz mono legacy-rate headers and seek matrix passed for all six tags.
  - Non-seekable WAVE pipe input/output passed for all six tags.
  - Diagnostic artifact upload passed.
- FFmpeg Windows test package run #200: **in progress** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51578606913
  - Runner setup was in progress at last inspection; bridge, FFmpeg build, portable-package tests, and DirectShow matrix remain unconfirmed.
- FFmpeg Windows test package run #196: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577727261
  - FFmpeg compilation passed; portable package assembly was in progress at last inspection.
- Earlier Windows run #195: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577183329
  - FFmpeg build and package assembly passed; final package test had not reached a confirmed terminal result.
- The separate Vorbis MFT Windows x64 workflow completed successfully for commit `45633924d2026179553dac090e1083c892647301`.
- Workflow path filters now exclude `ffmpeg/INTEGRATION-STATUS.md` so progress-only updates do not launch full codec builds. Workflow-file changes still trigger CI as intended.

## Immediate next checks

1. Poll Windows run #200 and verify FFmpeg compilation, portable package creation, runtime-isolated smoke tests, and all seek comparisons.
2. Verify the dependent Windows 2022 DirectShow six-tag graph/active-seek job. Do not claim six-tag DirectShow success until this job passes.
3. Inspect CTest logs and workflow artifacts for any DirectShow failure; preserve exact failing tag, seek mode/position, HRESULT/assertion, and log excerpt.
4. If failures occur, isolate and fix the specific case, then rerun targeted and full CI.
5. Review FFmpeg n9.1 patch behavior for flush, discontinuity/reconnect, malformed/truncated input, and upstream FATE/regression coverage.
6. Recheck Windows SDK compatibility changes against the current Windows runner/toolchain.

## Known remaining coverage

- Explicit decoder discontinuity/reconnect behavior needs stronger end-to-end coverage.
- Continued Ogg packet at an AVI seek boundary, missing pages, pseudo-CBR padding interleaving, and timestamp/sample alignment need targeted tests.
- Malformed/truncated input and broader original-codec fixtures are not yet comprehensive.
- The supplied `test-data/OVCM.AVI` is one Mode 3+ fixture, not proof of compatibility across all six modes.

## Update policy

Append dated technical findings, test outcomes, and relevant commit/run links here. Keep personal data out of this file, commit messages, and test artifacts.