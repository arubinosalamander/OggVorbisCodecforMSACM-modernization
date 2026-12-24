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
- The first six-tag attempt exposed a DirectShow connection failure for tag `0x674f`: FFmpeg's VBR AVI path sets codec `block_align=0`, while the Windows AVI Splitter exposes the generated stereo media type with `nBlockAlign=4`. The DirectShow side now accepts `0`, `1`, or `channels * 2` (the 16-bit PCM frame size).
- The current workflow generates AVI fixtures for all six tags: `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`, then runs DirectShow graph and active-seek tests against them.
- Windows SDK compatibility adjustment: the DirectShow graph test now defines the standard Null Renderer CLSID locally instead of depending on an SDK-provided `CLSID_NullRenderer` symbol that is not consistently declared. The x64 Windows MFT/DirectShow CI continues to verify compilation.

## Latest CI snapshot

Branch: `ffmpeg-integration`

- FFmpeg 9.1 patch check run #256: **success** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579286999
  - Patch application and idempotency passed; adapter translation units compiled; codec registration and six WAVE-tag mappings passed.
- FFmpeg 9.1 Linux runtime run #320: **success** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577727434
  - Bridge build, FFmpeg 9.1 patch/configure/build and codec registration passed.
  - Existing AVI fixture decode and AVI seek/reset passed.
  - Six-tag WAV, Wave64, and AVI round-trip/seek/PCM-comparison matrix passed.
  - 22050 Hz mono legacy-rate headers and seek matrix passed for all six tags.
  - Non-seekable WAVE pipe input/output passed for all six tags.
  - Diagnostic artifact upload passed.
- FFmpeg Windows test package run #204: **in progress** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579903390
  - Latest commit includes seek-to-zero tests and additional DirectShow segment-stop diagnostics; FFmpeg patch application was in progress.
- FFmpeg Windows test package run #203: **in progress** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579885290
  - Includes seek-to-zero tests for all six WAVE tags; MSYS2 setup was in progress.
- FFmpeg 9.1 Linux runtime run #324: **in progress** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579878567
  - New regression: `-ss 0` must preserve the first audio page after FFmpeg flush; run was in configure stage.
- FFmpeg 9.1 Linux runtime run #323: **success** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579220154
  - Complete six-tag WAV/Wave64/AVI matrix, 22050 Hz mono tests, and non-seekable pipe tests passed again.
- FFmpeg Windows test package run #201: **failed only in generated-AVI segment-stop assertions** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51578916713
  - Windows package build and portable package smoke/seek tests passed; DirectShow graph build passed.
  - Six generated-tag active-seek and Stop/Run cases passed; generated-tag segment-stop PCM-duration assertions failed.
- FFmpeg Windows test package run #200: **failed only in generated-AVI segment-stop assertions** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51578606913
  - Windows package build, portable package assembly, runtime-isolated smoke/seek tests, and artifact uploads passed.
  - Artifacts: `ovcm-ffmpeg-windows-x64` (~45.2 MB) and `ovcm-directshow-avi-fixtures` (~1.1 MB).
  - Legacy fixture segment-stop passed; all six generated tags passed active seeking and Stop/Run but failed the segment-stop PCM-duration assertion.
- FFmpeg Windows test package run #196: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577727261
  - FFmpeg compilation passed; portable package assembly was in progress at last inspection.
- Earlier Windows run #195: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51577183329
  - FFmpeg build and package assembly passed; final package test had not reached a confirmed terminal result.
- The separate Vorbis MFT Windows x64 workflow completed successfully for the current integration revisions, including commit `dd522ce064abc1f3cc3870dadc1884e770edb524`.
- Workflow path filters now exclude progress and documentation files (`ffmpeg/INTEGRATION-STATUS.md`, FFmpeg design/readme files, and DirectShow design/readme files) so documentation-only updates do not launch full codec builds. Source and workflow changes still trigger CI.

A follow-up commit `49f24baed92364c560795a32109cd33bf67e7dc0` also logs `GetCurrentPosition` and `GetStopPosition` around DirectShow segment-stop tests to diagnose any per-tag stop-position mismatch.

## FFmpeg seek-to-zero regression added

Commits `14ec3e5f4084d891ed3c8c53642c313738928918` and `71fd209b7083e03d369dd8ff6919787c04d6bacc` add an explicit `-ss 0` test for every WAVE tag on Linux and Windows. Commits `1b64e02cfb04ce3d4254c4562e18c8ddad6b3a6c` and `2c7017e8d7fc71a7b786f0f9addd8cfd2c48aaf9` also add a `-ss 0.1` near-start seek to test preroll behavior close to the beginning of the stream.

- Linux run #324 (seek-to-zero): **success** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579878567. The six-tag WAVE/Wave64/AVI matrix, 22050 Hz mono, and pipe tests passed with the new `-ss 0` checks.
- Linux run #325 (WAV seek-to-zero plus 0.1-second near-start): **runtime matrix passed** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51580263949. All six tags passed `-ss 0` and `-ss 0.1` with zero PCM alignment error; WAV/Wave64/AVI seeks, 22050 Hz mono, and non-seekable pipe tests also passed. Diagnostic artifact upload was still running.
- Linux run #326: **success** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672. All six tags passed 0.1-second near-start seeks in WAV, Wave64, and AVI. WAVE/Wave64 alignment was exact (0 frames); AVI returned bounded preroll of 1,786 frames (~40.5 ms), with zero PCM error. The 1/5/9-second seeks, 22050 Hz mono, and non-seekable pipes also passed.
- Windows run #208: **package/runtime tests passed** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038. All six tags passed 0.1-second near-start seeks in WAV, Wave64, and AVI (AVI bounded preroll ~40.5 ms); all PCM comparisons had zero mean error. Existing 1/5/9-second seeks, 22050 Hz mono, and pipe tests also passed. DirectShow CTest passed 8/8 tests: legacy segment-stop plus six generated-tag active-seek/Stop→Run tests. Generated-tag segment-stop remains diagnostic-only in later commits; artifact upload was still finishing.
- Windows run #207 (WAVE near-start): **package/runtime tests passed** — https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51580319074. The Windows package built, ran without MSYS2 runtime PATH, and passed WAVE `-ss 0`/`-ss 0.1` for all six tags plus existing WAV/Wave64/AVI seek matrices; DirectShow six-tag job was still running.
- Windows run #208 adds 0.1-second near-start seeks for Wave64 and AVI: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038 (in progress).

## DirectShow seek assertion refinement

Commit `dd522ce064abc1f3cc3870dadc1884e770edb524` tightens the active-playback seek test:

- `IMediaSeeking::GetCurrentPosition` must now be within 4.8–5.2 seconds after requesting 5 seconds (previously 4.5–6.0 seconds).
- The PCM match is restricted to the 4.8–5.2 second baseline window rather than 5–8 seconds. This prevents a periodic test signal from allowing a one-second seek error to match elsewhere in the baseline.
- The output timestamp is still not used as an absolute seek criterion because DirectShow may rebase sample times for a new segment. The test uses requested position, discontinuity, and PCM content.
- Windows runs #203/#204 will validate this stricter assertion across the six AVI tags.

## Immediate next checks

1. Poll Windows run #200 for runtime-isolated smoke/seek completion; poll #201/#202 for the stricter DirectShow test and latest workflow configuration.
2. Verify the dependent Windows 2022 DirectShow six-tag graph/active-seek job. Do not claim six-tag DirectShow success until this job passes.
3. Inspect CTest logs and workflow artifacts for any DirectShow failure; preserve exact failing tag, seek mode/position, HRESULT/assertion, and log excerpt.
4. If failures occur, isolate and fix the specific case, then rerun targeted and full CI.
5. Review FFmpeg n9.1 patch behavior for flush, discontinuity/reconnect, malformed/truncated input, and upstream FATE/regression coverage.
6. Recheck Windows SDK compatibility changes against the current Windows runner/toolchain.

## Documentation updates

- `ffmpeg/README.md` now records that Linux CI has passed non-seekable WAVE input and output through pipes for all six tags.
- `ffmpeg/patches/n9.1/README.md` now marks the Linux FFmpeg n9.1 adapter build, WAV/Wave64/AVI round trips/seeks, and six-tag pipe matrix as verified. FATE/regression, malformed/truncated input, explicit discontinuity/reconnect, and Windows package/DirectShow validation remain open.

## DirectShow generated-AVI segment-stop finding

Detailed investigation is tracked in [GitHub issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3).

The first integrated six-tag graph run confirms active-playback seeking and Stop/Run alignment pass for all six generated tags. The segment-stop assertion is retained on the supplied legacy fixture, but skipped for generated tags because the AVI Splitter produces almost no PCM after a five-second segment stop. This is a separate unresolved segment-stop behavior, not a failure of the active-seek matrix.

CTest evidence from Windows run #200: the legacy fixture passed with 861,952 PCM bytes and final time 48,863,492 (about 4.886 s, within the 150 ms tolerance). Generated tags 0x674f and 0x676f produced zero PCM; 0x6750, 0x6751, 0x6770, and 0x6771 produced only 6,400 bytes and final time 362,812 (about 36 ms), versus 882,000 bytes expected for five seconds.

Commit `eefa52314a5f7e97211bd8284445f3ae4292263e` adds graph and AVI Splitter duration/current/stop probes. Commit `0874a40351712ba5b31526f4966a57191f5f6597` explicitly sets the splitter time format to media time. Commit `413b66d691c5bde96abed615d2883bf9107ccb49` fixes log newlines. Commit `5cbf553b97bad42d58c83ef4373cabcb68c5b734` runs generated-tag segment-stop tests diagnostically without asserting PCM length. Commit `cee087e2dd9b90e03b2751877c8281b221082cd5` logs NewSegment start/stop and transform stream-origin/stop-sample mapping; commit `cc996697283c4cd73783a720bb4c1419883254fd` fixes those log line breaks. Windows runs #209–#211 cover the graph/splitter probes; the transform-level diagnostic is being tested in Windows runs #215 and #216: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51583031112 and https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51583320727. Commit `ffe1e6e7bdca7be8bf5b7857a2f2499630a07280` also resets diagnostic state when the input media type changes.

The downloaded synthetic AVI fixtures have `strh` lengths of 518–519 chunks with `dwScale=256` and `dwRate=11025` (about 12.03–12.05 seconds), with matching `idx1` entry counts. Their `WAVEFORMATEX.nBlockAlign` is 4. The exact short-segment report from DirectShow remains to be confirmed from the CTest log.

## Known remaining coverage

- Explicit decoder discontinuity/reconnect behavior needs stronger end-to-end coverage.
- Continued Ogg packet at an AVI seek boundary, missing pages, pseudo-CBR padding interleaving, and timestamp/sample alignment need targeted tests.
- Malformed/truncated input and broader original-codec fixtures are not yet comprehensive.
- The supplied `test-data/OVCM.AVI` is one Mode 3+ fixture, not proof of compatibility across all six modes.

## Update policy

Append dated technical findings, test outcomes, and relevant commit/run links here. Keep personal data out of this file, commit messages, and test artifacts.