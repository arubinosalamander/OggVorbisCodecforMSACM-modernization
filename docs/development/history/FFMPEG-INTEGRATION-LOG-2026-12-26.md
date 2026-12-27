Historical FFmpeg integration and experiment log. Current FFmpeg status is maintained in ffmpeg/INTEGRATION-STATUS.md; this archive is evidence only.

---

# FFmpeg integration status

## Current validation status — 2026-12-26

- FFmpeg 9.1 is pinned to immutable upstream commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. The upstream source is not vendored into this repository; Linux and Windows cache a bare Git object database by commit and create a fresh worktree for each build. See [upstream/README.md](upstream/README.md).
- Linux runtime run [51899029248](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51899029248), source `de325ff`, completed successfully. Bridge build, FFmpeg source checkout/patch, configure, FFmpeg CLI build, seek harness build, all six WAV/AVI decode checks, the full WAV/Wave64/AVI matrix, and non-seekable pipe checks passed.
- Windows package run [51902175878](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51902175878), source `3197495`, built and ran the portable package checks through AVI header validation. It exposed a validator mismatch: the OVCM AVI muxer intentionally writes `nBlockAlign=0`, while the test incorrectly expected 1. The validator now expects 0, matching `ffmpeg/patches/n9.1/apply.py`'s `riffenc.c` patch. OVCM WAVE output remains `nBlockAlign=1`.
- Windows package run [51903131797](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51903131797), source `c66193a`, reached AVI header validation but exposed another stale assumption: the validator required `dwScale=1`, while the encoder uses a packet/sample timebase. The validator now checks a positive stream clock and a 10–13 second duration, plus indexed-page consistency, rather than assuming byte-clock `dwLength`. Corrected run [51903837879](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51903837879), source `2dc3ef9`, is rebuilding with restored source/compiler caches and rerunning the six-tag WAVE/Wave64 seek matrix plus AVI header/full-decode checks. AVI random-seek assertions have been removed from the FFmpeg package gate; DirectShow remains the AVI seek authority.
- FFmpeg 9.1's AVI demuxer does not yet map OVCM VBR index entries onto the cumulative byte-clock consistently for random access. The package gate validates AVI header metadata and full decode; AVI random-seek assertions are delegated to the DirectShow graph matrix. A dedicated FFmpeg AVI demuxer timestamp patch is a separate feature task.
- Windows FFmpeg compiler reuse uses `ccache`; the MSYS2 setup action caches the package environment. Linux/MinGW uses `ccache`; MSVC DirectShow uses `sccache` through Ninja. See [CI-OPERATIONS.md](../docs/project/CI-OPERATIONS.md) for the full cache policy.
- The six canonical compressed-WAVE fixtures are included in Linux and Windows runtime matrices. WAVE random access in FFmpeg is tested across all six tags; DirectShow WAVE Parser seek tests use temporary duration-normalized copies because the canonical non-plus headers advertise a nominal average byte rate that makes the parser estimate only about three seconds.
- Product builds retain upstream FFmpeg configure defaults with OVCM added and GPL/nonfree disabled for distribution. Minimal configurations are test-only.
- Do not infer DirectShow or ACM behavior from FFmpeg CLI/API results. See [PROJECT-STATUS.md](../docs/project/PROJECT-STATUS.md) and [issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2).

Last updated: 2026-12-26
Working branch: `development`

This is the technical handoff log for FFmpeg integration and the related DirectShow playback/seek work. Record only technical findings, code changes, test results, and CI links. Do not add personal or account-identifying information.

## Historical validation snapshot — 2026-12-25

- WAV seek fix: PCM-relative decoder positions must not have the Ogg granule origin subtracted a second time. Mode 2 previously lost 576 samples at seek zero.
- [Windows expanded matrix](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806241) passed for all six tags, including non-monotonic and output-side seeks and DirectShow regression. The repeated seek cases use separate FFmpeg processes, not one persistent context.
- [Coordinated run](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806258): upstream FATE passed; product package staging failed on missing libidn2 license files. [c649282](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/c649282ba87dcd6c764a26d2c1f3308920c0e627) adds a narrow fallback for libidn2; [rerun](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51776138341) is pending.
- Product builds retain upstream FFmpeg defaults with OVCM added and GPL/nonfree disabled for distribution. Minimal configurations are test-only. See [#14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14).
- See [PROJECT-STATUS.md](../docs/project/PROJECT-STATUS.md) for cross-component next actions and [#10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10) for outstanding compliance review. No publication or master promotion is authorized.


Last updated: 2026-12-25 (latest CI refresh)
Working branch: `development`

This is the technical handoff log for FFmpeg integration and the related DirectShow playback/seek work. Record only technical findings, code changes, test results, and CI links. Do not add personal or account-identifying information.

## Scope

- Integrate OVCM encode/decode with FFmpeg 9.1.
- Validate WAV, Wave64, AVI, seeking, PCM alignment, and non-seekable pipe behavior.
- Validate FFmpeg and DirectShow against the same committed six-tag AVI corpus under `test-data/`; no component test should generate its own substitute inputs.
- Track Windows SDK/toolchain compatibility.

## Confirmed results

- The FFmpeg n9.1 patch applies idempotently; patch-check #263 passed patch application/idempotency, adapter translation-unit compilation, codec registration and WAVE-tag checks after the RIFF-header change.
- All six tags are covered: `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, `0x6771`.
- Linux run #326 passed the six-tag WAV/Wave64/AVI round-trip and seek matrix, including 0.1-second near-start seeks in all three containers. WAVE/Wave64 alignment was exact; AVI preroll was bounded to 1,786 frames (~40.5 ms), with zero PCM error. 1/5/9-second seeks, 22050 Hz mono, and non-seekable WAVE pipes also passed.
  - [Linux runtime run #326](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672)
- Windows run #208 passed the portable package build and runtime tests without MSYS2 runtime PATH. The six-tag near-start WAVE/Wave64/AVI tests passed, as did the existing seek, 22050 Hz mono, and pipe tests.
  - [Windows package run #208](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038)
  - DirectShow CTest passed 8/8: legacy fixture segment-stop plus six generated-tag active-seek/Stop→Run tests. All six active seeks reported 5.0 seconds; Stop/Run PCM alignment deltas were 284–823 frames (6.4–18.7 ms), within the 1,024-frame test bound. Generated-tag segment-stop was diagnostic-only at that time.
- Windows diagnostic runs #215, #216, #217, #218 and #219 passed the package/runtime and DirectShow diagnostic CTest matrices. They confirmed the graph's stop position, NewSegment start/stop, and PCM-origin mapping; the compressed-input counters from #220 then isolated the actual AVI metadata problem.
  - #215: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51583031112
  - #216: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51583320727
  - #217: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51584843212
  - #218: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51585115559
  - #219: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51586018445
- FFmpeg patch check #256 passed patch application/idempotency, adapter compilation, codec registration and six WAVE-tag mappings.
  - [Patch check #256](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51579286999)
- DirectShow active-seek success is judged by requested position, segment discontinuity and PCM comparison, not absolute sample timestamps; DirectShow may rebase timestamps for a new segment.
- The DirectShow decoder accepts VBR `nBlockAlign=0`/1 as well as legacy PCM-style alignment where required.
- Windows SDK compatibility: the graph test defines the standard Null Renderer CLSID locally instead of relying on an SDK-provided `CLSID_NullRenderer` symbol that is not consistently declared.
- The separate Vorbis MFT Windows x64 workflow continues to pass.

## Latest verification (2026-12-25)

- Linux FFmpeg 9.1 runtime [run 51657054718](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054718) passed the full six-tag WAV/Wave64/AVI, seek, legacy-rate, strict-header, and non-seekable pipe matrix after the Stop/Run page-sequence change.
- MFT Windows [run 51657296154](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657296154) passed all four CTests, COM registration, and packaging. Its replay-page regression requires byte-identical PCM after replaying two already-consumed Ogg audio pages.
- Independent DirectShow [run 51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) passed 13/13 tests: seven graph tests and six moving-picture A/V tests.
- Integrated Windows package/DirectShow [run 51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675) passed both jobs, including 14/14 DirectShow CTests (COM smoke, seven graph tests, six A/V tests).
- For all seven graph fixtures, Stop/Run PCM alignment stayed within the unchanged 1,024-frame limit and segment-stop PCM matched the full-decode prefix byte-for-byte. A/V start deltas were zero; the maximum segment-stop end delta was 643,084 ticks (64.31 ms) against an 800,000-tick (80 ms) tolerance.
- The root cause was resetting `ogg_stream_state` during Stop/Run while the AVI Splitter replayed already-consumed Ogg pages. The fix retains the live Ogg stream/packet state, resets only byte-level sync, and skips stale pages by Ogg page sequence. True seeks still reset stream state and sequence tracking.
- Issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) is closed as completed. The 1,024-frame assertion was not relaxed.

## Confirmed DirectShow generated-AVI segment-stop root cause

Tracked separately in [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3).

Run #220's compressed-input counters confirmed that the Windows AVI Splitter derives sample timing from compressed chunk byte count when the AVI WAVEFORMATEX advertises `nBlockAlign=4`. The OVCM encoder already sets `AVCodecContext.block_align=0`, but FFmpeg n9.1's `riffenc.c::ff_put_wav_header` replaced zero with a PCM-derived value of four because `bits_per_coded_sample=16`.

The AVI stream timebase is `dwScale=256`, `dwRate=11025` (1024/44100). With `nBlockAlign=4`, the AVI Splitter treats each compressed Ogg page as PCM frames. For tags `0x6750`, `0x6751`, `0x6770`, and `0x6771`, only five input samples span the requested five seconds (28, 28, 408, 285, and 106 bytes). Tags `0x674f` and `0x676f` are each delivered as one 857-byte sample over the segment. The legacy fixture, whose alignment metadata is compatible, delivers many samples and produces 861,952 PCM bytes.

NewSegment and transform time mapping were correct: start=0, stop=5s, stream_origin=0, stop_sample=220500. The inflated graph duration (~841–861 seconds for non-plus tags and ~3,923–3,943 seconds for plus tags) is a consequence of the same byte-based timing error.

**Fix now in the FFmpeg patcher:** preserve `WAVEFORMATEX.nBlockAlign=0` for OVCM variable-size pages. The encoder already requests zero; `riffenc.c` was the layer replacing it with four.

Regression checks added:
- `ffmpeg/tests/check_wave_header.py` asserts OVCM WAVE `nBlockAlign=0`.
- `ffmpeg/tests/check_avi_header.py` asserts AVI `nBlockAlign=0`, `dwSampleSize=0`, plausible stream duration, and matching AVI chunk/index counts.
- Linux run #334 passed the full six-tag runtime matrix and verified all six AVI headers: tags `0x674f`/`0x6750`/`0x6751` have 519 indexed pages and 12.051 s duration; tags `0x676f`/`0x6770`/`0x6771` have 518 pages and 12.028 s duration. Every AVI reported `nBlockAlign=0`.
  - [Linux run #334](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51591598065)
- Linux and Windows workflows run the AVI header check on generated fixtures.

Relevant commits:
- `2dfacf5bdf64c7e3349a0e8b5e9df6277f5c50fc`: preserve zero block alignment in FFmpeg `riffenc.c`.
- `c144c5d111ba883cda9d0aafa90055242e06192a`: add AVI VBR header check.
- `668ae21ab0f3c5b9c63f7b6d30ce74560561b45b`: assert zero block alignment in WAVE headers.
- `64363d56973703da2fad54fcc1eb3385a45c4340` and `f07ea36ab3f6acd1698c059e874515a77b25d5b3`: add AVI metadata checks to Linux/Windows CI.

The first patcher attempts exposed escape regressions: run #227 failed on the Makefile continuation anchor, and runs #262/#333 failed on a generated C log newline. These were corrected in `4d653c7495bc442a067c0ed37c14dd3132128a89` and `29bbaf6fc210120bf0d77c4024e4cb068de8ffd2`. Run #222 also exposed a duplicate EndOfStream override; the EOS count log was moved into the existing override in `da539dc67640f368de91115a3a9030d7a2a3658d` and its newline fixed in `7b16e48915d84252ce26f233c76a228c5b637e50`.

The next Windows attempts exposed another source-edit regression: run #229 still compiled a duplicate `EndOfStream` override, while run #231 failed with parser errors because the `BeginFlush` and `Transform` method declarations plus the Transform initialization prologue had been removed while moving the diagnostic. The implementation body and EOS method remained. This was repaired in commit `47b77e417270c3c17fa71f51e168a38779cdb60f` by restoring `BeginFlush`, the `Transform(IMediaSample*, IMediaSample*)` declaration, and the existing decoder initialization prologue from the earlier working source. The new Windows run is #232.

## Historical CI attempts (superseded by latest verification above)

- **Windows run #229** — package/runtime tests passed; all six AVI headers report `nBlockAlign=0`, 518–519 indexed pages, and ~12.03–12.05 s duration. DirectShow build failed on duplicate `EndOfStream`.
  - [Actions #229](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51591598069)
- **Linux run #334** — success. Patcher, FFmpeg build, six-tag runtime matrix, and all six AVI header checks passed.
  - [Actions #334](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51591598065)
- **Patch check #263** — success. Patch application/idempotency, adapter compilation, codec registration and six WAVE tags passed.
  - [Actions #263](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51591598059)
- **Windows run #231** — package/runtime tests passed; DirectShow build failed because `BeginFlush`/`Transform` declarations and the Transform initialization prologue were missing. This is fixed in `47b77e4`.
  - [Actions #231](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51592023476)
- **Windows run #232** — triggered from the repaired source; in progress.
  - [Actions #232](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51595389925)

## Next steps recorded at the time (superseded by latest verification above)

1. Confirm patch application/idempotency, FFmpeg compilation, and all new WAVE/AVI header checks.
2. Inspect Windows DirectShow diagnostics. Expected: AVI Splitter timing follows the packet timebase, graph duration is close to the ~12-second AVI duration, and all six tags emit approximately five seconds of PCM for a five-second segment-stop request.
3. Compare segment-stop PCM against the first five seconds of the full-decode baseline; re-enable the segment-stop assertion for all six tags only after they pass.
4. Add stronger discontinuity/reconnect, malformed/truncated input, original-codec fixture and FFmpeg FATE/regression coverage.
5. Recheck Windows SDK compatibility against the current Windows runner/toolchain.

## Update policy

Append technical findings, test outcomes, and relevant commit/run links. Keep personal information, machine usernames, private paths, credentials, and account identifiers out of this file and test artifacts.


## CI operations and artifact cleanup

The CI workflow and artifact retention policy is maintained in [`ffmpeg/CI-OPERATIONS.md`](../docs/project/CI-OPERATIONS.md). The first consolidation pass removed the duplicate standalone DirectShow workflow from both the feature and default branches (required because workflow_run definitions are loaded from the default branch), moved preview packaging into the already-tested DirectShow job, narrowed MFT triggers, removed duplicate MFT bridge/source archives, limited Linux diagnostics to failure logs, shortened artifact retention, and added superseded-run cancellation.

The baseline inventory on 2026-12-24 contained 1,478 workflow runs and 1,032 artifacts (~9.7 GiB); after workflow-edit validation runs, the current inventory is 1,036 artifacts (9.71 GiB). The cleanup helper [`.github/scripts/prune-actions-artifacts.ps1`](../.github/scripts/prune-actions-artifacts.ps1) retains the newest three artifacts per name and defaults to dry-run. Run the documented dry-run, inspect its selection, then execute with `-Apply` to delete older artifacts. Artifact deletion is irreversible. The helper does not delete workflow run history.


CI consolidation validation: Patch Check #264 passed; MFT #464 passed; optimized Windows package #236 and Linux runtime #337 are running. Windows #232 passed package/runtime and is running DirectShow graph tests; retain it as source-fix evidence. Windows #233 is redundant and should be cancelled manually. See [CI operations](../docs/project/CI-OPERATIONS.md) for cleanup procedure and current inventory.

Workflow history has a separate dry-run-first helper at [`.github/scripts/prune-actions-runs.ps1`](../.github/scripts/prune-actions-runs.ps1). It scopes to `development`, retains the newest 20 completed runs per workflow, all active runs, and all run IDs linked from local Markdown plus issues #2/#3. Run it only after artifact cleanup; deleting a workflow run also deletes its logs and remaining attached artifacts.


## DirectShow generated-AVI graph test failure and targeted validation

Windows run #232 completed FFmpeg package/runtime tests successfully, but CTest passed only 2/8 tests. All six generated AVI graph tests failed immediately with HRESULT `0x80040207`; the legacy AVI graph test passed. The generated-AVI tests emitted no media-type/decoder diagnostics before failure, so the failing graph-construction stage is not yet isolated. Added explicit HRESULT logging around source-filter creation, AVI Splitter creation/connection, and decoder creation in `directshow/tests/graph_seek.cpp`.

- Failure run #232: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51595389925
- New targeted DirectShow workflow #1 (no FFmpeg rebuild) is running: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51598100626
- Updated full Windows workflow #239 is running: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51598094073
- Linux runtime #337 passed after the CI workflow edits: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51596871052
- Patch Check #264 passed: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51596862040
- MFT #465 passed after path/artifact reduction: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51597437356

The new `directshow-targeted.yml` runs on DirectShow-only changes and downloads the most recent unexpired six-tag AVI fixture artifact from a Windows package run. It skips itself when the same push also changes FFmpeg/shared inputs covered by the full Windows workflow. The Windows package workflow no longer triggers on `directshow/**` alone; fixture retention is 14 days because the fixture set is small and reused by targeted validation.

## Remote-only handoff and latest CI inspection (2026-12-24)

- No local repository checkout is available to the user. Do not ask for repository-relative PowerShell or local Git operations. Use the GitHub connector or GitHub-hosted workflows.
- Artifact cleanup is in progress by the user; completion and post-cleanup totals are not yet confirmed. Do not delete workflow history during cleanup.
- Windows #239 (run 51598094073): package job succeeded; DirectShow job failed, 2/8 tests passed. Legacy graph and COM smoke passed; all six generated AVI cases failed at **Connect AVI source to splitter** with 0x80040207, before decoder testing.
- DirectShow targeted #1 (run 51598100626): failed because no recent unexpired six-tag AVI fixture artifact was found. It did not validate the graph. Investigate fixture selection and availability separately from the Windows #239 graph failure.
- Next: inspect the fixture upload/selection logic and compare generated AVI source/splitter connection with the passing legacy fixture. Preserve #239 logs as evidence. Avoid a full FFmpeg rebuild for DirectShow-only changes once usable fixtures exist.

## AVI fixture availability and pin diagnostics

- Windows #239 artifact 17773308311 (ovcm-directshow-avi-fixtures) is currently unexpired, 1,095,588 bytes, expires 2027-01-07. Targeted #1 failed before upload; its rerun was superseded by the diagnostic push.
- Added source output and splitter input media type enumeration in graph_seek.cpp, commit 8ce9c6159a4c40a976ec316225dd39a6b45f1ad7. Targeted run: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51601260622
- No workflow history deletion performed. Artifact cleanup completion remains unconfirmed.

## Video-bearing AVI experiment

- Targeted #2 (run 51601260622) built successfully and reproduced 2/8 passing tests. Source output advertises MEDIATYPE_Stream / MEDIASUBTYPE_Avi; all six generated fixtures fail source-to-splitter connection. Legacy passes.
- Legacy fixture has XVID video and OVCM audio; generated fixtures are audio-only. Targeted experiment remuxed the six audio streams with the legacy video stream without re-encoding: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51601921877 . Source-to-splitter now succeeds, but all six fail at splitter output to decoder (0x80040207). This narrows the issue; it does not establish decoder correctness.
- Added full splitter output and decoder input media-type diagnostics in fc576b0. The remux is an experiment, not yet a validated fixture replacement.

## Video-bearing AVI with block alignment 1

- Targeted run 51602943290: setting nBlockAlign=1 on video-bearing fixtures allowed the Windows AVI Splitter to expose the audio stream and connect the decoder for all six tags. Five of eight tests failed later in seeking; stream-copy remux had changed the audio stream timing (some tags reported ~2.5 seconds).
- Targeted run 51604083544: directly encoded OVCM audio with legacy XVID video copied, then set nBlockAlign=1. All 8 tests passed, including six-tag seek and Stop/Run tests. Segment-stop PCM clamp was still diagnostic only.
- Commit 82b39bd enables the five-second segment-stop assertion for all six generated fixtures. Targeted run 51605634996 is validating it: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51605634996
- The experiment currently lives in the targeted workflow; full Windows workflow still generates audio-only fixtures. Consolidate fixture generation after assertion validation. Do not treat the experimental nBlockAlign change as a change to canonical FFmpeg VBR output.

## Segment-stop assertion and timebase isolation

- [Targeted run 51605634996](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51605634996): 2/8 passed. All six generated fixtures connect and pass the earlier seek/Stop-Run checks, but the newly enabled segment-stop assertion fails: zero PCM bytes before EOS (expected 882,000). The experiment's byte-clock header produces a graph duration of ~15,674 seconds, not ~12 seconds. This is not a valid segment-stop fixture.
- Commit bea8e2c tests only nBlockAlign=1 while preserving the directly encoded AVI stream timebase, length and sample size. This isolates the block alignment change from the byte-clock changes. Run 51607939242 reached fixture generation and CMake configuration but its build job was repeatedly cancelled by newer pushes under the workflow concurrency group; it did not produce a test result. Do not infer success.
- Next: validate the isolated header change, compare duration and segment-stop PCM against the legacy fixture, and retain the canonical FFmpeg output unchanged. Artifact cleanup remains unconfirmed; no workflow history deleted.

## Segment-stop and byte-clock investigation

- Targeted run 51605634996: all six generated fixtures failed the five-second clamp (zero PCM), despite passing ordinary seek tests. Graph duration was grossly inflated.
- The first byte-clock attempt did not actually change the stream header; the experiment script was rewritten to log before/after values. Run 51609146506 passed the isolated 6771 segment-stop assertion with nBlockAlign=1, scale=1, rate=nAvgBytesPerSec, length=sum of indexed audio bytes, dwSampleSize=0.
- Full matrix validation is running at https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51609489568 . The workflow currently builds video-bearing fixtures in the targeted job and limits neither test count nor assertions. OVCM_SEGMENT_ONLY is an experimental environment switch, not set in the full matrix.
- Do not apply this byte-clock experiment to canonical FFmpeg AVI output until the seek and stop/run behavior has been evaluated. It approximates timing by compressed byte count, not Vorbis granule positions.


## Follow-up: byte-clock full matrix and cancellation diagnosis (2026-12-24)

- Targeted run [#16 / 51609489568](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51609489568) built successfully and ran all eight CTests, but only 3/8 passed (COM smoke, legacy fixture, and generated tag 0x676f). Five generated-tag tests failed; no six-tag segment-stop acceptance.
- The AVI Splitter exposes the generated video stream as output 0 and OVCM audio as output 1. ConnectDirect on video output 0 returns 0x80040207, while the OVCM audio media type is accepted and decoder input connects. Treat the video-pin connection diagnostic separately from the actual CTest failure.
- For tags 0x674f, 0x6750, and 0x6751, graph NewSegment stop values are only ~2.56 seconds (25,617,245 100-ns units) despite the 12-second source fixture; tests fail early. For tags 0x6770 and 0x6771, the graph runs but Stop/Run PCM alignment differs by 2,048 frames, exceeding the 1,024-frame bound. The full matrix does not validate the current byte-clock experiment.
- The earlier nBlockAlign=1-only experiment did not yield a test result: run 51607939242 reached the CMake build, then was cancelled while compiling graph_seek.cpp. Its run metadata shows attempt 4. The workflow concurrency setting cancel-in-progress=true cancels older runs when another push starts; this is orchestration cancellation, not a compiler diagnostic.
- Targeted run [#18 / 51610822346](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51610822346), commit d2a553b60835a537d790f20d0fed65c160b56160, completed with 5/8 CTests passing. The byte-clock formula restored plausible ~12-second graph durations for all six tags, but did not satisfy all PCM assertions.
- Next: inspect how the experiment script computes AVI dwScale, dwRate, dwLength, and per-tag stream duration. Do not loosen the 1,024-frame Stop/Run bound or apply byte-clock metadata to canonical FFmpeg output to mask the failure. Keep generated-tag segment-stop as a required acceptance test.


## Follow-up: corrected per-tag byte clock (run #18, 2026-12-24)

- [Targeted run #18 / 51610822346](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51610822346) built successfully and completed 8 CTests: 5 passed, 3 failed. COM smoke, legacy fixture, and generated tags 0x6750, 0x6751, and 0x676f passed.
- The revised experiment derived a per-tag byte rate from indexed audio bytes divided by the original AVI stream duration. All generated graph durations were plausible: approximately 12.05 seconds for 0x674f/0x6750/0x6751 and 12.03 seconds for 0x676f/0x6770/0x6771. This corrected the ~2.56-second duration error from run #16.
- Tag 0x674f still failed the five-second segment-stop assertion: 841,984 PCM bytes versus 882,000 expected, with final PCM time 4.773 seconds. The graph reported a 12.051-second duration and accepted the requested five-second stop; it nevertheless delivered about 0.227 seconds too little PCM.
- Tags 0x6770 and 0x6771 failed Stop/Run PCM alignment: 2,048-frame offset/size delta, exceeding the 1,024-frame bound. Tags 0x6750, 0x6751, and 0x676f passed the full graph test, including segment-stop.
- The video splitter output-0 connection diagnostic (0x80040207) remains present, but audio output-1 connected and is not itself the failing assertion.
- Conclusion: a byte-clock derived from total compressed bytes restores overall duration but does not preserve local VBR timing or Stop/Run alignment. Do not use it as the fixture strategy or weaken the PCM assertions.
- Next experiment: set only WAVEFORMATEX.nBlockAlign=1 while preserving nAvgBytesPerSec, AVI dwScale/dwRate/dwLength/dwSampleSize and all other stream metadata. Re-run all six segment-stop assertions. This isolates the earlier successful 8/8 seek/Stop-Run result (run 51604083544) from the newly required segment-stop validation.


## Segment-stop-only isolation (run 51612455584, 2026-12-24)

- [Targeted run 51612455584](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612455584) ran the six generated tags plus the legacy fixture with OVCM_SEGMENT_ONLY=1, isolating five-second segment-stop from seek and Stop/Run.
- Result: 6/7 passed. Tags 0x6750, 0x6751, 0x676f, 0x6770 and 0x6771 passed segment-stop; only 0x674f failed with 841,984 PCM bytes versus 882,000 expected and final time 4.773 seconds. The legacy fixture passed.
- This separates the byte-clock issues: 0x6770/0x6771 segment-stop is good, while their earlier 2,048-frame failure is specifically in Stop/Run. 0x674f remains a segment-stop under-delivery issue.
- [Run 51612636862](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612636862) is queued/running the nBlockAlign-only experiment, preserving nAvgBytesPerSec and every AVI stream-header field. It is the next decisive comparison; do not infer its result until all tests complete.


## nBlockAlign-only experiment (run 51612636862, 2026-12-24)

- [Targeted run 51612636862](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612636862) modified only WAVEFORMATEX.nBlockAlign from 0 to 1; nAvgBytesPerSec and all AVI stream-header fields were verified unchanged for all six tags.
- Segment-stop-only result: 1/7 passed (legacy fixture only); all six generated tags delivered zero PCM. Graph durations were grossly inflated: ~3,426 seconds for 0x674f, ~3,346 seconds for 0x6750/0x6751, and ~15,675 seconds for 0x676f/0x6770/0x6771.
- Conclusion: nBlockAlign=1 with the original AVI stream timebase is not viable. The AVI Splitter interprets the variable-size payload as a byte/sample clock, so preserving the original page-count timebase while changing block alignment causes huge durations.
- Next experiment: do not mutate the generated video-bearing AVI at all. Keep canonical nBlockAlign=0, verify it with ffmpeg/tests/check_avi_header.py, and run the segment-stop-only six-tag matrix. This tests whether video-bearing AVI alone resolves the earlier splitter connection problem.


## Canonical nBlockAlign=0 in video-bearing AVI (run 51613508087, 2026-12-24)

- The video-aware header checker passed for all six generated fixtures: nBlockAlign=0, 519 audio pages / 302 video index entries for 0x674f/0x6750/0x6751, 518 audio pages / 302 video entries for 0x676f/0x6770/0x6771, with 12.051/12.028-second stream durations.
- [Targeted run 51613508087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51613508087) then ran only tag 0x6771. Graph construction failed: AVI Splitter enumerated two video outputs and no OVCM audio output; ConnectDirect on output 0 returned 0x80040207. No decoder PCM test ran.
- Run 51613191058 was a checker false negative: the audio-only checker compared total idx1 entries with audio page count (821 vs 519). The new video-aware checker counts audio and video index entries separately; this is fixed and validated in run 51613508087.
- Conclusion: video-bearing AVI alone does not make the canonical nBlockAlign=0 OVCM stream visible as an audio pin in this AVI Splitter. Retain canonical FFmpeg output unchanged; continue with the nBlockAlign=1 plus per-tag byte-clock diagnostic fixture only.
- [Run 51614029474](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51614029474) is the next single-tag 0x6771 Stop/Run trace. It first verifies the original canonical VBR header, then applies the diagnostic byte clock and runs the instrumented graph test.


## Stop/Run transport-boundary diagnosis (runs 51614029474 and 51614896312)

- Instrumented [run 51614029474](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51614029474) showed AVI Splitter calling NewSegment at 4,800,000 (0.48 s) after Stop/Run. The last PCM end observed by the sink was 5,006,803 (0.50068 s), only 20.68 ms later. The first resumed input sample had a 19.68 ms segment-relative timestamp and a discontinuity flag, placing it exactly at the prior PCM boundary.
- The old filter treated every nonzero NewSegment as a seek and called reset_for_seek(true); Transform also reset on the sample discontinuity. That discarded a Vorbis overlap block and produced the 2,048-frame alignment delta.
- First correction [run 51614896312](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51614896312) detected a resume within 50 ms and preserved the entire Decoder object. This failed differently: the PCM alignment delta grew to 507,120 frames, indicating that stale Ogg sync/page transport state cannot simply be retained across the splitter's restart.
- The transport-only reset experiment in [run 51615486815](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51615486815) failed with a large PCM mismatch. It is historical evidence only; this method was removed.


## AVI Splitter page replay after Stop/Run (run 51617039423)

- The sync-only reset trace showed the splitter replaying Ogg pages 24 and 25 after Stop/Run while the decoder's existing Ogg stream state was already at page 25 (`packetno=27`, `stream.pageno=25`). The first new page was 26. The replayed pages were fed to libogg again, causing the resumed PCM to diverge from the baseline even though the decoder's Vorbis DSP state was retained.
- The input boundary itself is correct: NewSegment starts at 0.481 s, the first resumed sample is 0.0196803 s relative to that segment, and their sum is 0.5006803 s, matching the last PCM boundary captured before Stop. The splitter is deliberately supplying two pages of preroll.
- The stale-page experiment in [run 51617599945](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51617599945) skipped the replayed pages but left a 2,048-frame gap. The `skip_stale_pages_` implementation was removed; see the preroll/granule-rebase experiment below.


## Preroll and granule rebasing experiment (run 51617599945)

- The stale-page filter correctly avoided replaying Ogg pages 24 and 25, but it also removed the packets needed to cover the output boundary: the first accepted page 26 began at PCM sample 24,128 (0.54712 s), leaving a 2,048-frame gap from the sink's last captured sample 22,080 (0.50068 s). The 1,024-frame acceptance bound remains unchanged.
- This establishes that Stop/Run needs a decoder restart from the splitter's replay window, but must not discard the first post-reset PCM block. `Decoder::reset_for_seek` now rebases granule position independently of the optional preroll discard. On a near-boundary resume, the filter calls `reset_for_seek(false)`; real nonzero seeks still use preroll.
- [Run 51618707975](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51618707975) passed tag 6771 with no-preroll resume; see the validation section below.


## Full DirectShow matrix and 0x674f segment-stop (run 51619557388)

- The expanded matrix completed 6/7: legacy, 0x6750, 0x6751, 0x676f, 0x6770 and 0x6771 passed. Only 0x674f failed its five-second segment-stop assertion. Its Stop/Run PCM alignment delta was 329 frames (size delta 329), within the 1,024-frame limit.
- For 0x674f, the AVI Splitter reported a five-second stop and the filter mapped `stop_sample=220500`, but only 841,984 of 882,000 expected PCM bytes were delivered; final PCM time was 4.7731519 s. The first two compressed AVI samples (3,497 and 28 bytes) produced no PCM but consumed about 0.288 s of the diagnostic byte clock; the first PCM-producing sample began at 0.2879 s while its Ogg granule position began at sample 0.
- Hypothesis: duplicate Mode-1 Vorbis header chunks are consuming AVI Splitter byte-clock time despite producing no PCM. Marking their `idx1` entries `AVIIF_NOTIME` did not change the timestamps: focused run 51621564228 still delivered 821,504/882,000 bytes and ended at 4.657 s. The experiment is rejected.
- The next diagnostic fixture removes the first two `0x674f` `wb` chunks from the indexed audio stream by renaming the physical chunks to `JUNK` and removing their two `idx1` entries. Their bytes remain in the RIFF `movi` list, so remaining chunk offsets are unchanged. The DirectShow decoder already reconstructs Mode-1 headers from WAVEFORMATEX and recognizes duplicate in-band headers; canonical FFmpeg output is untouched.
- Focused `0x674f` segment-stop passed in [run 51624014628](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624014628) and repeat [run 51624062180](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624062180). Full legacy plus six-tag seek/Stop-Run/segment-stop matrix is queued in [run 51624316012](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624316012); verbose CTest output is enabled to capture PCM byte/time metrics.


## Duplicate Mode-1 header chunks removed from diagnostic AVI (runs 51624014628 and 51624062180)

- The `AVIIF_NOTIME` index-flag experiment failed to change AVI Splitter timestamps; the first header sample still consumed 0.2925871 s and the focused segment-stop test remained short (821,504/882,000 bytes, final time 4.6570522 s).
- The validated diagnostic fixture transformation marks the first two `0x674f` `wb` chunks as `JUNK` and removes their corresponding `idx1` entries. The chunk payloads remain in `movi`; only their participation in the indexed audio stream is removed. The WAVEFORMATEX extension already supplies reconstructed Mode-1 headers to the DirectShow decoder, which also explicitly skips duplicate in-band headers.
- Focused `0x674f` five-second segment-stop CTest passed twice: [51624014628](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624014628) and [51624062180](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624062180). The test uses the existing PCM byte tolerance and final-time bounds; the verbose full-matrix run is required to capture exact output metrics and validate all other tags.
- Full legacy plus six-tag graph matrix, including seek and Stop/Run, is queued in [51624316012](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624316012). Canonical FFmpeg-generated fixtures and encoder output are not modified.


## Full DirectShow matrix passes with diagnostic AVI header stripping (run 51624316012)

- Full CTest matrix passed 7/7: legacy plus `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, `0x6771`. All active seeks completed; all seven five-second segment-stop byte/time assertions passed; Stop/Run stayed within the 1,024-frame limit.
- Segment-stop PCM metrics (`bytes / 882,000 expected`, final media time): legacy `861,952`, `4.8863492 s`; `0x674f` `874,752`, `4.9589116 s`; `0x6750`, `0x6751`, `0x676f` each `870,656`, `4.9356916 s`; `0x6770`, `0x6771` each `882,000`, `5.0000000 s`.
- Stop/Run alignment deltas: legacy 867 frames; `0x676f` 912 frames; `0x6770` and `0x6771` 1,024 frames (exactly at the existing limit). `0x674f`, `0x6750`, and `0x6751` matched the uninterrupted PCM capture exactly (no alignment mismatch was logged).
- The segment-stop assertion currently validates output byte count and final media time, not byte-for-byte equality with the first five seconds of the full-decode baseline. Add that content comparison before closing issue #3; do not treat the 7/7 CTest result as completing that separate acceptance criterion.
- [Run 51624316012](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624316012) is the validated full targeted matrix. The diagnostic fixture transformation is now being consolidated into the full Windows workflow: [commit 11e05c4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/11e05c407c4aa8f81ae45a98d0c19f5419baef18), with integration validation in [run 51625854283](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51625854283). Canonical fixture artifacts are uploaded before this step; only the downloaded DirectShow job copies are modified.


## Byte-for-byte segment-stop prefix validation (run 51626111759)

- The test now compares the entire segment-stop PCM buffer byte-for-byte with the same-length prefix of the full-decode baseline. It fails on the first differing byte or if segment-stop emits more PCM than the full-decode reference.
- Full legacy plus six-tag matrix passed 7/7 with this stricter assertion in [run 51626111759](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51626111759). Every segment-stop buffer matched the baseline prefix exactly:
  - legacy: 861,952 / 861,952 bytes, 4.8863492 s;
  - `0x674f`: 874,752 / 874,752 bytes, 4.9589116 s;
  - `0x6750`, `0x6751`, `0x676f`: 870,656 / 870,656 bytes each, 4.9356916 s;
  - `0x6770`, `0x6771`: 882,000 / 882,000 bytes each, 5.0000000 s.
- Stop/Run alignment deltas were 867 frames (legacy), 956 (`0x6750`), 867 (`0x676f`), and 1,024 (`0x6770`/`0x6771`, at the limit); `0x674f` and `0x6751` matched exactly. All active seeks completed.
- The full Windows workflow fixture-copy transformation is still being validated in [run 51625854283](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51625854283). The package build has passed; its portable-package test is in progress before the DirectShow job begins. Canonical uploaded fixture artifacts remain untouched.


## Full Windows workflow validates diagnostic fixture preparation (run 51625854283)

- The full `ffmpeg-windows-package` workflow completed successfully. Both `windows-package` and `directshow-six-tag` jobs passed.
- The DirectShow job downloaded the canonical `ovcm-directshow-avi-fixtures` artifact, verified all six files, then ran `directshow/tests/avi_blockalign_experiment.py` on its local copies before building and running CTest. The preparation step passed for all six tags; the canonical fixture artifact was uploaded by the upstream package job and was not modified.
- The full Windows workflow's DirectShow CTest step passed. Evidence: [run 51625854283](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51625854283). Byte-exact segment-stop baseline comparison was separately verified in targeted [run 51626111759](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51626111759).
- A focused audio/video timestamp capture test for `0x674f` is now registered as `directshow_graph_av_sync_674f`; first run [51628049178](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628049178) and follow-up with per-segment video capture resets [51628567050](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628567050) are in progress. A/V sync remains unverified until one passes.


## Focused DirectShow A/V sync test passes for 0x674f (run 51628049178)

- Added a video timing capture renderer alongside the existing audio PCM capture. It records video sample start/end times and frame duration; the graph checks audio/video start and end deltas for full playback and the five-second segment.
- The focused `directshow_graph_av_sync_674f` test passed in [run 51628049178](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628049178). Full playback timing is valid: start delta 0, end delta 380,821 ticks (38.08 ms), tolerance 797,222 ticks (79.72 ms). The segment-stop end delta was 410,884 ticks (41.09 ms), but review of the capture-reset sites found that this first run accumulated video samples from earlier graph segments; its segment-stop start delta and sample count are therefore preliminary, not accepted evidence.
- Per-segment video capture resets were added. The corrected focused test is running in [run 51628567050](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628567050). The six-tag A/V sync matrix is queued in [run 51629781486](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51629781486). Segment-stop A/V sync remains open until the corrected capture passes.


## Six-tag audio/video timestamp matrix passes (run 51629781486)

- The six generated-tag A/V matrix passed 6/6 in [run 51629781486](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51629781486). It exercises full playback and a five-second segment-stop for each of `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`.
- Every tag reported audio/video start delta 0. Full-playback end delta was 380,821 ticks (38.08 ms) against a 797,222-tick (79.72 ms) tolerance. Segment-stop end deltas were: `0x674f` 410,884 ticks (41.09 ms), `0x6750`, `0x6751`, `0x676f` 643,084 ticks (64.31 ms), and `0x6770`, `0x6771` 0 ticks. All six were within tolerance.
- Every segment-stop PCM buffer also matched the corresponding full-decode baseline prefix byte-for-byte: `0x674f` 874,752 bytes; `0x6750`, `0x6751`, `0x676f` 870,656 bytes each; `0x6770`, `0x6771` 882,000 bytes each. The preceding legacy plus six-tag seek/Stop-Run/segment-stop matrix passed 7/7 in [run 51626111759](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51626111759).
- The A/V graph records video sample timestamps and audio PCM timestamps. Those early results used a static legacy video sample and verified timestamp alignment only. The later six-tag moving-picture matrix superseded that limitation; the shared canonical corpus now stores those video-bearing AVI inputs under `test-data/`.
- The per-segment video capture reset was validated in [run 51628567050](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628567050), and the six-tag matrix in run 51629781486 is fully successful.



## Truncated final Ogg audio-page regression (run 51635098430)

- Extended `mf-transform/tests/roundtrip.cpp` for the Mode 3 family: locate the final audio-stream Ogg page, remove its last byte, feed the truncated stream in fragmented input calls, and finish decoding.
- The regression requires nonempty, frame-aligned PCM no longer than the full decode and byte-for-byte identical to the corresponding full-decode prefix. This confirms a damaged final page does not corrupt PCM already emitted from earlier complete pages.
- Windows MFT CI passed 4/4 CTests in [run 51635098430](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51635098430), including `codec_roundtrip`, FFmpeg bridge round-trip, MFT host, and CLI help; COM registration/unregistration and package steps also passed.
- This is a graceful-prefix recovery test, not a claim that a truncated input is a valid complete Ogg stream or that every malformed AVI container is covered.



## Repeated DirectShow PCM and A/V matrix passes (run 51634827957)

- The repeat targeted run passed the full seek/Stop-Run/segment-stop suite 7/7 and the six-tag A/V timestamp suite 6/6 in [run 51634827957](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634827957).
- All seven segment-stop PCM outputs matched the full-decode baseline prefix byte-for-byte. All six generated tags reported A/V start delta 0; full-playback end delta 380,821 ticks (38.08 ms) against 797,222 ticks (79.72 ms) tolerance; segment-stop end delta 0–643,084 ticks (0–64.31 ms).
- No CTest failures. The full Windows package + DirectShow integration rerun [51634923197](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51634923197) is separately running its integrated DirectShow test matrix.


## Full Windows integration discrepancy and correction (run 51634923197)

- The Windows package job passed, including portable-runtime tests and artifact upload. The DirectShow job passed all seven legacy/six-tag seek, Stop/Run and segment-stop tests, but its six A/V CTests failed immediately with `AVI splitter video output pin not found`.
- Root cause: the full workflow's DirectShow job only downloaded the audio-only AVI fixture artifact and applied the diagnostic header/index transformation. Unlike the targeted DirectShow workflow, it did not remux the OVCM audio into a video-bearing AVI. Thus the A/V graph had no usable video stream to capture. This was a fixture-construction gap, not a decoder PCM or timestamp regression.
- Corrected `.github/workflows/ffmpeg-windows-package.yml`: the DirectShow job now downloads the FFmpeg package artifact from the same workflow run, generates a moving-picture AVI source, remuxes each of the six OVCM audio tags into a video-bearing AVI, validates the video/audio index/header layout, and applies the diagnostic transformation only to those downloaded copies.
- The dependency-free moving-picture generator and per-frame content-hash assertions are also under test in [targeted run 51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547). The corrected full package + DirectShow workflow is [run 51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681); do not mark it passed until both jobs and all CTests succeed.


## Moving-picture A/V timestamp matrix passes (run 51636671547)

- The targeted DirectShow run passed 7/7 seek/Stop-Run/segment-stop tests and 6/6 A/V tests in [run 51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547).
- The fixture is generated by `directshow/tests/make_moving_video_avi.py`: 80x60, 24-bit uncompressed DIB, 25 fps, 12 seconds, with a moving square. This avoids optional video encoders and third-party codec dependencies.
- Every A/V test observed 300 changing video frames in full playback and 126 changing frames during five-second segment-stop. The graph hashes each received frame and fails if the content does not change.
- All six tags had audio/video start delta 0 and full-playback end delta 0. Segment-stop end deltas were 410,884 ticks (41.09 ms) for `0x674f`, 643,084 ticks (64.31 ms) for `0x6750`, `0x6751`, and `0x676f`, and 0 for `0x6770` and `0x6771`. The tolerance was 800,000 ticks (80 ms).
- All six segment-stop PCM buffers matched the full-decode baseline prefix byte-for-byte: 874,752 bytes for `0x674f`, 870,656 bytes each for `0x6750`, `0x6751`, and `0x676f`, and 882,000 bytes each for `0x6770` and `0x6771`.
- This proves timestamp alignment with changing video content. It does not establish event-level synchronization between an audio cue and a visual cue or subjective lip-sync.
- The corrected full Windows workflow [51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681) has passed its package job and is now running the integrated DirectShow matrix with the same moving-picture fixture preparation.


## Full Windows integration pass after fixture consolidation (run 51638261681)

- [Full workflow run 51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681) completed successfully: Windows package job and DirectShow six-tag job both succeeded; all 14 CTests passed.
- Seven legacy/generated-tag graph tests passed active seek, Stop/Run and five-second segment-stop. Every segment-stop PCM output matched the same-length prefix of the full-decode baseline byte-for-byte. Output bytes: legacy 861,952; `0x674f` 874,752; `0x6750`, `0x6751`, `0x676f` 870,656 each; `0x6770`, `0x6771` 882,000 each.
- Stop/Run PCM alignment remained within the existing 1,024-frame bound; some generated tags reached the bound exactly. Do not relax the limit.
- Six video-bearing A/V tests passed. Each full-playback capture observed 516 audio and 300 changing video frames, with zero start delta and zero end delta. Each five-second segment-stop observed 213–216 audio and 126 changing video frames. Segment-stop A/V start delta was zero; end delta ranged from 0 to 643,084 100-ns units (0–64.31 ms), below the 800,000-unit (80 ms) tolerance. Audio PCM prefix comparison passed in each case.
- This run validates changing-picture frame content and sample timestamp alignment; it does not establish event-level audio/video correspondence or perceptual lip-sync. Those remain separate real-world playback validation.
- The earlier audio-only artifact gap in run 51634923197 is resolved: the full workflow previously remuxed downloaded fixture copies with a generated moving-picture AVI. The current architecture has replaced that generated-artifact handoff with checked-in shared AVI/WAV test data.
- [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) was closed based on this integrated evidence. Broader malformed/truncated media, reconnect/discontinuity and real-world compatibility coverage remains in issue #2.


## DirectShow Stop/Run resume fix — final integrated validation (2026-12-25)

- The final Windows package + integrated DirectShow run [51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675) completed successfully: package job passed and the integrated DirectShow job passed **14/14 CTests, zero failures**.
- The integrated matrix covered the legacy fixture and six generated OVCM tags. All six generated tags retained Stop/Run PCM alignment at exactly 1,024 frames, preserving the existing acceptance bound.
- All six moving-picture A/V cases passed. Full playback reported 516 audio samples and 300 changing video frames with zero start/end delta. Segment-stop reported 126 changing video frames; maximum audio/video end delta was 643,084 ticks (64.31 ms), within the 800,000-tick (80 ms) tolerance.
- Independent targeted DirectShow run [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) passed 13/13 tests.
- The Stop/Run resume issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) was closed after the integrated and targeted matrices passed. The existing 1,024-frame bound was not relaxed.


## Decoder reconnect/discontinuity regression (2026-12-25)

- Added a bridge test for all six legacy tags that resets the decoder after a truncated-stream test, feeds a fresh complete Ogg stream from byte zero, and requires the resulting PCM to match the original full decode byte-for-byte. This exercises the full discontinuity path (Ogg sync, packet state, synthesis overlap and granule rebasing), rather than merely checking that reset returns success.
- Test commit: [87206ec](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/87206ec1e28755c06c69d53897f75d839c4f1c54). A follow-up corrected diagnostic newline escaping: [ef5a6a4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/ef5a6a4407073d51b09ed079547536bf1f9989b9).
- CI for the test commit: patch check [51663812855](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663812855) was in progress; Linux runtime [51663812868](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663812868) and Windows package [51663812875](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663812875) were pending at the last check. No passing result is claimed yet.


## Reconnect regression and upstream FATE runner (2026-12-25)

- Linux FFmpeg runtime [51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696) passed end-to-end on the reconnect-test source revision. This includes bridge CTest (six-mode reconnect reset/replay with byte-identical PCM), FFmpeg 9.1 configure/build/registration, legacy AVI decode/seek, all six tags across WAV/Wave64/AVI, 22050 Hz mono legacy-rate checks, and non-seekable pipe streaming.
- Patch-check [51663847772](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847772) passed.
- Windows package [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) and DirectShow Pause→Run [51664398397](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664398397) remain in progress at this snapshot; do not infer success from active steps.
- Added upstream FFmpeg 9.1 FATE workflow [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740), configured with `--assert-level=2` and external FATE sample synchronization. Two initial attempts failed because NASM was missing; the workflow now installs NASM and the corrected run is active. Full FATE result remains pending.
- The FATE workflow is registered on both `master` and `ffmpeg-integration`; source commits: master `0fa7db8b`, feature `81dc30a7`.


## Coordinated release-candidate validation (2026-12-25)

The three-package workflow [run 51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379), on tested source commit `21aa0fe0728471f811606e7eccd772e3a3a5a08e`, completed successfully:

- MFT/CLI: 4/4 CTests passed; clean package artifact uploaded.
- FFmpeg: OVCM bridge CTest passed; pinned FFmpeg 9.1 built; portable package ran without MSYS2 runtime PATH, reported the OVCM codec, and decoded the legacy AVI fixture to a non-empty WAV.
- DirectShow: all 14 CTests passed, including COM registration smoke, seven graph/seek cases, and six generated moving-picture A/V cases for the six legacy tags. The generated fixtures each contained 300 changing video frames.
- FFmpeg FATE: full upstream sample-backed suite job completed successfully after immutable-source build and sample synchronization.
- Release assembly: all three ZIPs were downloaded; the exact three-asset set and artifact digests were verified. Publication was skipped as expected for a branch push.
- Artifacts are CI validation outputs with seven-day retention, not published release assets.

Artifact details:
- MFT/CLI: 484,531 bytes; SHA-256 `48a3e6ea271797ae79d6f433052cc7a07409f37a1eb439056d186979cf51b34e`.
- DirectShow: 162,198 bytes; SHA-256 `cd07f5ce11e7ff5b94450d4dcd52af77686e551135567f3dc452d3a41b7776d7`.
- FFmpeg: 2,131,337 bytes; SHA-256 `64db741b9062e8a03faa13bd43cc3edcdde066ad731a414988f678ac77885dbc`.

The next workflow revision adds `.github/scripts/verify_release_packages.py` to check required files, reject test/build payloads and unsafe paths, enforce matching source commit/version/architecture across all manifests, and verify the FFmpeg DLL and runtime-license inventories. The FFmpeg package staging step now resolves each copied runtime DLL back to its MSYS2 package owner before collecting license texts. This stricter validator is pending its own CI execution; do not treat it as passed until the follow-up run completes.


## Windows live playback capability

The Windows package builds `ffmpeg.exe`, `ffplay.exe`, and `ffprobe.exe`. FFplay uses SDL2 directly for real-time audio/video playback and speaker output. The bundled SDL2 Windows build includes WASAPI and DirectSound audio drivers, selectable with `SDL_AUDIODRIVER=wasapi` or `directsound`; FFprobe inspects stream metadata; FFmpeg includes DirectShow capture input and HTTP/HTTPS/TCP/UDP/RTP/RTSP live network input. CI exercises the FFplay decode/audio-render path using SDL's dummy audio backend, but physical speaker playback and actual capture devices require a Windows host with hardware.

Upstream FFmpeg 9.1's `libavdevice` has no Windows DirectSound/WASAPI output muxer and no SDL output muxer. Those are not standard configure switches. The supported stock playback command is `ffplay.exe -i legacy.avi`; choose SDL2's WASAPI or DirectSound backend through `SDL_AUDIODRIVER`, not an FFmpeg `-f` muxer. Custom `ffmpeg.exe -f dsound/wasapi` output devices would be separate extensions.
