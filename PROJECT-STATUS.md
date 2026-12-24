# Project status and handoff

Snapshot: 2026-12-25 (latest Actions inventory checked)  
Working branch: ffmpeg-integration  
Branch HEAD at snapshot: 84da430129cb00ddc09ef77ec25bfcf60235544d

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
| Security / quality | Default CodeQL setup is already enabled; custom workflow removed after detecting a configuration conflict. Dependabot and private reporting guidance added. | The two advanced CodeQL runs [51641575951](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641575951) and [51641898061](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51641898061) failed because GitHub reports that default setup is enabled. The conflicting custom workflow was removed. Logs also recorded a CodeQL internal diagnostic in cpp/redundant-null-check-simple; review the existing default CodeQL tool status when available. `.github/dependabot.yml` configures weekly GitHub Actions updates and `SECURITY.md` documents private reporting; both are on ffmpeg-integration and become active/public after merge to master. Security alert counts and private reporting settings remain unverified because the connector cannot read those endpoints/settings. Repository rulesets API returned none; branch-protection reads for master and ffmpeg-integration returned 403, so required reviews/status checks are unknown. Default CodeQL setup is verified working on master: run 51622269084 passed both C/C++ and Actions analysis and uploaded SARIF. No CodeQL check-run was visible on recent ffmpeg-integration commits, so feature-branch coverage remains unestablished. |

## Current verified technical results

- The diagnostic AVI preparation is limited to DirectShow test copies. Canonical FFmpeg-generated fixture artifacts remain unchanged.
- Legacy plus all six generated tags pass active seek, Stop/Run and five-second segment-stop. Segment-stop PCM is byte-for-byte identical to the same-length prefix of the full-decode baseline.
- Stop/Run alignment remains within the established 1,024-frame limit; two generated tags reached the limit exactly. Do not relax this bound.
- Six generated tags pass A/V timestamp alignment with changing video content in full playback and segment-stop. Integrated run 51638261681 observed 300 changing frames per tag during playback and 126 during segment-stop; A/V start delta was zero and the maximum segment-stop end delta was 64.31 ms against an 80 ms tolerance.
- The shared decoder regression suite now truncates the final audio Ogg page by one byte and verifies that previously decoded complete-page PCM remains an exact prefix. Windows MFT CI passed 4/4 with this test.
- The full Windows integration [51638261681](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51638261681) is now complete: package job succeeded and all 14 DirectShow CTests passed. Its six moving-picture A/V cases each observed 300 changing playback frames and 126 changing segment-stop frames; A/V starts and full-playback ends aligned, and the maximum segment-stop end delta was 64.31 ms against an 80 ms tolerance. Every segment-stop PCM capture matched the full-decode prefix byte-for-byte. The separate targeted run [51639423907](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51639423907) remains in progress.

## Open work, in priority order

1. Review CodeQL alerts on master and confirm whether ffmpeg-integration should be included in coverage. Default scan 51622269084 passed both C/C++ and Actions analysis; feature-branch coverage is not visible. Alert counts/details remain inaccessible through the connector.
2. Verify the remaining Node 24-upgraded workflow matrix: patch check [51642063641](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642063641), Linux runtime [51642072548](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642072548), Windows package [51642081482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642081482), MFT [51642089227](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642089227), and DirectShow [51642056248](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642056248).
3. Targeted DirectShow run [51639423907](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51639423907) also passed; no outstanding DirectShow run remains.
4. Expand pause/resume, reconnect/discontinuity, malformed/truncated AVI and Ogg, original-codec fixture, FFmpeg FATE and real-world media coverage.
5. Recheck portable packaging and compatibility before any stable release.

## Operations

- Live Actions artifact inventory: 117 unexpired artifacts / 757,735,126 bytes total; ffmpeg-integration: 89 / 739,863,893 bytes; master: 28 / 17,871,233 bytes. Queried 2026-12-25 across both API pages.
- Feature-branch workflow-run count: 1,338 at the same snapshot. Artifact/run retention policy: newest 3 artifacts per name and newest 20 completed runs per workflow; preserve active and documented references; leave master untouched. Latest dry-run [51642048252](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51642048252): 1,186 run-history candidates and 20 artifact candidates; no deletion performed.
- No artifacts or workflow runs were deleted. Do not prune history without reviewing the current candidate set and obtaining explicit user approval.
- Use GitHub connector and hosted CI; do not assume a local checkout or ask the user to run local commands.

## Issues and evidence

- [#2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [#3 DirectShow segment-stop investigation](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)
- Detailed experiment history and metrics, including integrated 14/14 Windows result: [ffmpeg/INTEGRATION-STATUS.md](ffmpeg/INTEGRATION-STATUS.md)
- CI policy and live inventory: [ffmpeg/CI-OPERATIONS.md](ffmpeg/CI-OPERATIONS.md)

Update this snapshot after meaningful changes. Record exact run IDs and verified conclusions; never treat queued or running workflows as passed.


## Latest continuation update (2026-12-25)

- UCRT64 package run [51644067149](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51644067149) succeeded, including portable runtime smoke test; integrated DirectShow failed only `directshow_graph_seek_6770` due 2,048-frame Stop/Run PCM alignment, above the 1,024-frame bound. All six moving-picture A/V tests passed. Regression tracked in [issue #4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4).
- A code-path fix now adds overlap-preserving `Decoder::resume_from_segment()` and uses it from DirectShow `NewSegment` when AVI splitter Stop/Run resume is detected. Validation is running in [DirectShow #51649114529](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649114529), [MFT #51649106662](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649106662), [Linux #51649106534](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649106534), and [Windows package #51649106438](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51649106438). Do not close issue #4 until all relevant tests pass.
- Code Scanning alert retrieval is possible through GitHub's REST API with `Code scanning alerts: read`, but the current connector blocks that API endpoint as unsupported. This is not evidence of a GitHub permission denial. Direct UI: [Security → Code scanning](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/security/code-scanning). Master CodeQL run [51622269084](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51622269084) succeeded and uploaded SARIF; feature-branch coverage and actual alert count remain unverified.


## Security hardening follow-up (2026-12-25)

- All external GitHub Actions references in workflows are now pinned to full commit SHAs, with version comments retained. Exact mapping and verification runs are recorded in [CI-OPERATIONS.md](ffmpeg/CI-OPERATIONS.md). Dependabot weekly Actions updates remain enabled.
- Code Scanning: GitHub exposes alerts through Security → Code scanning and `GET /repos/{owner}/{repo}/code-scanning/alerts`. The ChatGPT GitHub connector blocks this endpoint as unsupported, so actual alert counts cannot be read from this session. Required fine-grained permission is Code scanning alerts: read. See [GitHub's API documentation](https://docs.github.com/en/rest/code-scanning/code-scanning).
- The latest UCRT64 integrated run exposed one real DirectShow Stop/Run regression (tag 0x6770); issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) tracks the overlap-preserving resume fix. MFT and Linux validation of the shared decoder change passed; the latest-code DirectShow and full Windows runs are queued.


## Latest retention audit (2026-12-25)

- Workflow-history dry-run [51650401639](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650401639): 1,359 branch runs (1,354 completed, 5 active), 71 protected references, 1,194 candidates under keep-newest-20-per-workflow. No runs deleted.
- Artifact dry-run in the same run: 100 feature-branch artifacts (128 repository-wide), 46 unexpired / 0.84 GiB, 54 protected, 21 candidates / 0.05 GiB. No artifacts deleted.


## Validation follow-up (2026-12-25)

- [DirectShow 51650610056](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650610056) ended cancelled (detect succeeded; directshow cancelled). It does not establish a pass.
- [Windows integration 51650140720](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650140720) ended cancelled (windows-package and directshow-six-tag cancelled). It does not establish a pass.
- Issue #4 remains open. Next: obtain a completed DirectShow matrix and integrated Windows package run on the overlap-preserving resume change; retain the 1,024-frame limit. Earlier Linux and MFT successes remain evidence for their respective commits only.


## Validation retry (2026-12-25)

- Requested rerun of the cancelled DirectShow job 159655551475 in [run 51650610056](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650610056) and the cancelled Windows package job 159654023046 in [run 51650140720](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51650140720). GitHub accepted both requests. Results are pending; issue #4 remains open and the 1,024-frame bound is unchanged.


## Additional continuation work (2026-12-25)

- Updated [DirectShow seeking design](directshow/SEEKING_DESIGN.md) to document the actual overlap-preserving Stop/Run resume path, distinguish it from real seek resets, and record issue #4's acceptance gate. Documentation-only; no build required.
- Replaced the Linux FFmpeg runtime workflow's abbreviated inline WAVE header assertion with the shared [check_wave_header.py](ffmpeg/tests/check_wave_header.py) regression check. This adds the same strict checks used by the Windows package workflow, including `nBlockAlign=0`, exact extra-data length, and mode-specific header expectations. Commit [f8fa29f](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/f8fa29fc856fe916f51def32cb903aaf9aa726f0); Linux runtime CI result pending.


- CodeQL Default setup coverage: GitHub scans pushes to the default branch and protected branches, plus PRs targeting those branches. Since `master` is default but `GET /branches/ffmpeg-integration/protection` returned 403 `Resource not accessible by integration`, so branch-protection state for `ffmpeg-integration` could not be read, feature-branch push coverage remains unverified. A PR targeting master receives CodeQL PR coverage. Do not restore the conflicting custom CodeQL workflow while Default setup is enabled.

- Added a bridge regression in [bridge_roundtrip.cpp](ffmpeg/bridge/bridge_roundtrip.cpp) that corrupts the checksum of a middle audio Ogg page for each of the six modes, then requires decoding to recover later PCM with a valid granule-derived sample position. This tests the existing parser recovery behavior without changing codec output. Latest source commit: [54326fa](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/54326fadc79adfa47b9753a5087875cd2720ef23). CI has not yet reported a run for this exact commit; do not treat the test as passing until bridge/patch-check CI completes.

- Clarified the FFmpeg decoder contract in [IMPLEMENTATION.md](ffmpeg/IMPLEMENTATION.md): a checksum-invalid Ogg page is recoverable via resynchronization, while truncated terminal pages and unrecoverable malformed input remain deterministic errors. Commit [85b3f29](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/85b3f2911a3b3212cd11e965d161ce7321d7f05f).


## Decoder robustness continuation (2026-12-25)

- Added a six-mode bridge regression that corrupts the actual Ogg checksum field (bytes 22..25), verifies the bad page is discarded, and requires later PCM with a valid granule-derived sample position. The initial implementation accidentally flipped the final payload byte; corrected in [d11c586](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/d11c5862f8af0921dd6042b173707f19dc8c3e2e). Linux bridge CTest passed in run [51652865140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51652865140).
- Added a six-mode truncation regression: remove the final byte of the last audio page, require EOS to discard the incomplete tail, and compare all emitted PCM against the full-decode prefix. Extended the MFT codec roundtrip test so truncation is covered across all six modes, not only Mode 3. The shared decoder's existing EOF contract remains graceful truncation; an attempted strict rejection was reverted after MFT codec_roundtrip correctly exposed the compatibility regression in run [51652977578](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51652977578).
- Updated [FFmpeg implementation contract](ffmpeg/IMPLEMENTATION.md) to document CRC resynchronization and graceful incomplete-terminal-page handling. Latest test runs: Linux runtime [51653217216](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51653217216) (bridge build/CTest passed; FFmpeg integration still running), Windows package [51653217286](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51653217286) (running), DirectShow targeted [51653174970](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51653174970) (graph/A/V matrix running), and MFT [51653380752](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51653380752) (all-mode truncation regression queued/running).


## Terminal-page validation refinement (2026-12-25)

- Tightened Decoder::finish() to distinguish an incomplete terminal Ogg page from non-page container padding: it reports `truncated Ogg page` only when the unconsumed tail begins with an Ogg capture pattern. The first Linux attempt [51653929702](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51653929702) caught a C++ pointer-type mismatch in this new check; fixed in [8c78c50](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/8c78c506d8c15c8b4a41bff38d1fb5fb9ef9dd1f).
- The MFT Windows workflow [51654067139](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067139) passed build, all CTests (including the six-mode truncated-tail regression), COM registration, and packaging.
- Linux runtime [51654067162](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067162) passed bridge build/CTest and is continuing through FFmpeg build/runtime tests. Windows package [51654067054](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067054) is still running. DirectShow targeted [51654067044](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067044) correctly skipped because the full Windows package validation covers the same source changes; await the downstream six-tag graph result before closing issue #4.

- Added an upstream FFmpeg FATE procedure to [CI-OPERATIONS.md](ffmpeg/CI-OPERATIONS.md), linked to the [official FATE guide](https://www.ffmpeg.org/fate.html). It documents `make fate-list`, explicit external sample-suite paths for `make fate-rsync`/`make fate`, focused targets, assertion level, and the rule not to generate reference files during validation. This is documentation only; no FATE sample suite has been downloaded or full FATE run claimed.

## DirectShow Pause/Run coverage (2026-12-25)

- Added a Pause→Run phase inside the existing five-second segment-stop graph test. It verifies the graph reaches `State_Paused`, audio/video sample delivery settles and remains stable while paused, graph position advances by no more than 100 ms during the pause, and resumed playback still reaches the segment stop and matches the full-decode PCM prefix.
- First build attempt [51662030546](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51662030546) found a compile-time type mismatch (`FILTER_STATE` vs DirectShow `OAFilterState`); corrected in commit `e6e6a7b`.
- First runtime attempt [51662257087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51662257087) passed all 7 graph seek tests and 5/6 A/V tests. Only tag `0x6770` observed one video sample still in flight immediately after Pause, while graph position remained unchanged. The test now allows a 100 ms post-transition drain, then snapshots audio/video counts and requires them to stay fixed for another 250 ms. The diagnostic logs pre-/post-drain counts.
- Latest corrected Pause→Run validation [51664398397](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664398397) is queued. This is additional coverage; issue #4 remains resolved for the previously validated Stop/Run regression.
## DirectShow Stop/Run regression — resolved (2026-12-25)

- Root cause: `resume_from_segment()` reset `ogg_stream_state`, losing packet assembly state while the AVI Splitter replayed already-consumed Ogg pages.
- Fix: reset only byte-level Ogg synchronization on Stop/Run; retain live Ogg stream state and pending packet fragments; filter replayed audio pages by Ogg page sequence before `ogg_stream_pagein()`. True seeks still reset stream state and page-sequence tracking.
- MFT Windows run [51657296154](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657296154) passed all four CTests, COM registration, and packaging, including the replay-page regression.
- Linux FFmpeg 9.1 runtime run [51657054718](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054718) passed the complete six-tag WAV/Wave64/AVI, seek, legacy-rate, and non-seekable pipe matrix.
- Independent DirectShow run [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) passed 13/13 tests (7 graph and 6 moving-picture A/V).
- Integrated Windows run [51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675) passed the portable package and 14/14 DirectShow CTests (COM smoke, 7 graph, 6 A/V).
- Stop/Run PCM alignment was at or below the unchanged 1,024-frame bound for all seven fixtures; segment-stop PCM prefixes matched byte-for-byte. A/V start deltas were zero and the maximum end delta was 64.31 ms against an 80 ms tolerance.
- Issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) is closed as completed.
## Latest runtime validation (2026-12-25)

- Linux FFmpeg 9.1 runtime run [51654067162](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067162) passed the bridge build/CTest, legacy AVI decode and seek/reset, six-tag WAV/Wave64/AVI encode/decode/seek matrix, strict WAVE and AVI header checks, 22050 Hz mono legacy-rate header/seek matrix, and non-seekable pipe streaming.
- MFT Windows run [51654067139](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067139) passed all four CTests, COM registration, and packaging.
- Expanded terminal-page truncation coverage to four boundaries for all six modes (partial fixed header, complete header/lacing with no body, partial body, and one-byte-short page). Each case requires the exact `truncated Ogg page` diagnostic and byte-identical preservation of the complete PCM prefix. MFT Windows run [51655986137](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51655986137) passed build, CTests, COM registration, and packaging.
- Windows FFmpeg package run [51654067054](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067054) passed, including portable-package runtime validation without MSYS2 runtime PATH. Its downstream DirectShow six-tag job is queued; separate targeted DirectShow graph/A-V validation [run 51655184737](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51655184737) is building.
- DirectShow validation for the latest source revision remains pending; do not close issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) until the current integrated Windows/DirectShow graph matrix passes.
- Corrected stale DirectShow seeking documentation: the six-tag segment-stop graph now has an asserted PCM-duration and byte-identical-prefix result in [run 51626111759](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51626111759), rather than being diagnostic-only.


### Final DirectShow resume validation (2026-12-25)

- [x] Integrated Windows package and DirectShow run [51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675) passed. The package job succeeded and the integrated DirectShow job passed **14/14 CTests, zero failures**.
- [x] All six generated tags retained Stop/Run PCM alignment at 1,024 frames. All six moving-picture A/V cases passed; full-playback start/end deltas were zero, and segment-stop end deltas stayed within the 80 ms tolerance.
- [x] Independent DirectShow run [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) passed 13/13 tests.
- [x] Issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) closed as completed after both latest-code DirectShow matrices passed.


## Latest continuation (2026-12-25)

- Latest source/test commit: `ef5a6a4407073d51b09ed079547536bf1f9989b9`; subsequent commits update only project/test documentation and the issue tracker.
- Updated Bark analysis output in `src/libvorbis/lib/analysis.c` to promote `j` and `n` to `double` before arithmetic. Source types are both `int`; the change explicitly uses double-precision arithmetic. The commit is `2aa4e931c9dd330c41e28d8e743c7cd9b383572e`. MFT CI passed on that commit; FFmpeg runtime and Windows package workflows were still running at the last inventory.
- Added an all-six-mode bridge regression for decoder reconnect/discontinuity: reset parser, Ogg packet and synthesis state, replay the complete stream, and require byte-identical PCM to the initial decode. Test commit: `87206ec1e28755c06c69d53897f75d839c4f1c54`. Fixed diagnostic newline escaping in follow-up commit `ef5a6a4407073d51b09ed079547536bf1f9989b9`.
- CI for the reconnect test commit: patch check run [51663812855](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663812855) in progress; Linux runtime [51663812868](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663812868) and Windows package [51663812875](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663812875) pending. These runs target `87206ec1`; they do not include the subsequent diagnostic-only commit unless a new run is created.
- Remaining non-security work: obtain a legitimate original-`vorbis.acm` encoded fixture (the checked-in `test-data/OVCM.AVI` is locally authored and not documented as original ACM output); run upstream FATE with the external sample corpus; broaden malformed AVI/Ogg and real-world media coverage; validate release packaging. Do not fabricate the original-codec fixture.


## Release and active validation snapshot (2026-12-25)

- Current branch: `ffmpeg-integration`, HEAD `ac69dcb573ed5c8df9729197f5de73bf074840f6` (documentation and FATE workflow follow-ups after the tested source commit `ef5a6a4407073d51b09ed079547536bf1f9989b9`).. This supersedes the older HEAD recorded near the top of this document.
- Latest FFmpeg patch-check [51663847772](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847772) passed. Linux runtime [51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696) has now passed end-to-end, including bridge CTest (with the new six-mode reconnect regression), FFmpeg build/registration, legacy AVI decode/seek, six-tag WAV/Wave64/AVI matrix, 22050 Hz mono legacy-rate checks, and non-seekable pipe streaming. Windows package [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) remained in progress at package runtime testing; no Windows pass is claimed yet. 
- DirectShow Pause→Run follow-up [51664398397](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664398397) was running its full graph and moving-picture A/V matrix after a test adjustment that allows in-flight samples to drain before asserting pause stability. No pass is claimed yet.
- The decoder reconnect/discontinuity regression is implemented for all six tags in `ffmpeg/bridge/bridge_roundtrip.cpp`: after reset, a complete stream is replayed and PCM must match the original decode byte-for-byte. Commits: `87206ec1` plus diagnostic correction `ef5a6a44`. Its CI is the Linux and Windows run pair above.
- Release inventory: `v0.1.0-alpha.2` already exists (published 2026-12-23) with MFT and DirectShow ZIPs. It predates the current FFmpeg integration work and is not a release of the FFmpeg package. The release guide's statement that alpha.2 is the next tag is stale; alpha.2 is already published.
- Release source policy in `RELEASING.md` says releases must be built from `master`. The current `ffmpeg-integration` branch is not integrated: comparison reports 840 commits ahead and 20 behind master, and PR #1 was closed without merge. Do not tag this feature branch as a release source. A stable/next release requires an explicit integration plan to reconcile the branch history and land the intended commits on master, then run the release workflow from master.
- Remaining release qualification: complete current Windows package and DirectShow Pause→Run CI; validate the reconnect regression on Windows (Linux is now green); complete upstream FFmpeg FATE run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740); and complete the branch-to-master integration/release-candidate review. DirectShow remains explicitly an α preview. No release tag was created.
- Added an upstream FATE workflow on both the feature branch and master. It builds patched FFmpeg 9.1 with `--assert-level=2`, lists tests, syncs the external corpus, and runs the full FATE suite. Initial attempts [51664861872](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664861872) and [51664904311](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664904311) exposed the missing NASM build dependency; installed NASM and started corrected run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740), which is in progress. No FATE result is claimed yet.


## Coordinated release target (2026-12-25)

The delivery objective is one coordinated GitHub Release from `master`, containing three separate Windows x64 packages built from the same tagged commit:

1. **MFT/CLI** — `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, install scripts, documentation and licenses.
2. **DirectShow** — `vorbis_dshow.dll`, install scripts, documentation and licenses.
3. **FFmpeg 9.1** — portable `ffmpeg.exe`, OVCM bridge DLL, required runtime DLLs, usage/compatibility documentation and all required license/source attributions. The test AVI and CI diagnostics must not ship in this release package.

These are three independent ZIP downloads attached to one GitHub Release, not one combined installer. The tag workflow must build and test all three packages independently, then publish only after all three jobs succeed. A partial release is not acceptable.

The release sequence is fixed: finish integration and qualification on `ffmpeg-integration` → reconcile/integrate the completed work into canonical `master` → run release-candidate validation against the exact `master` commit → create an annotated version tag on `master` → publish and inspect all three ZIP assets. Never release from the feature branch.

Version decision: `v0.1.0-alpha.2` remains the existing MFT/CLI + DirectShow release and is immutable. `v0.1.0-alpha.3` is the provisional next tag for the first coordinated three-package release. Alpha remains appropriate while FFmpeg is pinned to 9.1 and broad real-world compatibility is still being qualified; reassess only after FATE, component validation, and package review pass. No tag is to be created before those gates.

The release guide was corrected to record this plan in commit `e0650df33d1cf8782db15a551a9756339b8dad88`. Important implementation gap remains: the current tag-triggered `release.yml` on `master` still builds only MFT/CLI and DirectShow. It must be redesigned as three build/package jobs plus an all-success publish job before the coordinated release can be made.

Latest validation poll: Windows FFmpeg portable package job in run [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) has passed; its integrated DirectShow matrix is still running. DirectShow Pause→Run run [51664398397](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664398397) and upstream FATE run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740) are also still running. No complete FATE or full Windows integration pass is claimed.


## Release engineering and design refresh (2026-12-25, supersedes earlier snapshots)

- Canonical release source remains `master`; active engineering remains on `ffmpeg-integration`. Current compare: feature branch is **858 commits ahead and 23 behind** `master`, merge base `430e76b82e714f5466ce65b948d04496984cebb2`, 56 changed paths. Do not force-update either branch or tag the feature branch.
- Added the detailed, repository-tracked release architecture in [`RELEASE-DESIGN.md`](RELEASE-DESIGN.md), and linked it from [`RELEASING.md`](RELEASING.md). The design defines the three separate ZIPs, isolated package staging, runtime/license manifests, independent build/test jobs, all-success publication fan-in, qualification gates, branch reconciliation, and the provisional `v0.1.0-alpha.3` policy. Design commit: `47cd3cec`; checklist link commit: `cc2481f7`; later design updates inventory master-only history and record the FATE failure/correction.
- Master-only history was enumerated: 23 commits covering VS user-file cleanup, Windows CI and DirectShow BaseClasses checkout, MFT registration/package/runtime prerequisite fixes, DirectShow six-tag workflow reliability, duplicate-workflow removal, artifact-cleanup scope, release-doc correction, and FATE registration/NASM. Preserve these changes during reconciliation; the design specifies a temporary branch based on refreshed `master`, merge of `ffmpeg-integration`, explicit conflict review, then a PR to `master`.
- **Release workflow is not yet implemented:** both current branch versions of `.github/workflows/release.yml` still publish only MFT/CLI and DirectShow. The Windows FFmpeg artifact is a CI test package, not a clean release ZIP. No tag or release was created.
- FFmpeg Windows package job in run [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) passed its bridge CTest, FFmpeg build, portable package assembly, and runtime checks with MSYS2 runtime PATH removed. Artifact `ovcm-ffmpeg-windows-x64` (45,161,743 bytes) exists but expires 2026-12-27; it is a short-retention CI artifact and must not be mistaken for the release ZIP. The downstream DirectShow six-tag job in that same run was still active at the latest poll.
- Independent DirectShow Pause→Run run [51664398397](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51664398397) completed successfully. Its graph and moving-picture A/V matrix passed; the earlier integrated Windows run's downstream DirectShow matrix was still active at the latest poll.
- Linux FFmpeg runtime run [51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696) and patch-check [51663847772](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847772) passed on the reconnect-regression revision.
- Upstream FATE run [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740) failed at FFmpeg link time because the FATE workflow omitted the OVCM bridge build/link flags; the FATE suite and corpus sync did not run. The workflow now builds and CTests the bridge, links `ovcm_ffmpeg_bridge`, and sets `LD_LIBRARY_PATH` for FATE execution. Corrected run [51666397270](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51666397270) is in progress; no FATE pass is claimed. Workflow correction commits: `e9ec857f`, shell-continuation fix `298800e3`.
- The next release-engineering work remains: complete the corrected FATE run; complete the active integrated Windows matrix; implement and dry-run the three-package release workflow; then reconcile the two branch histories without dropping any of the 23 master-only commits. Do not publish until all gates pass.


## Branch lineage and coordinated release design audit (2026-12-25)

- Intended project progression is `archive/master-legacy` → `directshow-v0.1.0-20261224` → `ffmpeg-integration` → canonical `master`. Live refs are diverged rather than perfectly linear: archive/DirectShow compare is 179 ahead / 4 behind; DirectShow/FFmpeg compare is 861 ahead / 2 behind; master/FFmpeg compare is 859 ahead / 23 behind. Preserve behind-side history during reconciliation.
- After the qualified FFmpeg work is integrated into `master`, rename `ffmpeg-integration` to `ffmpeg-v0.1.0-YYYYMMDD`, verify the renamed ref points to the former feature-branch tip, and retain it as a historical snapshot. Do not rename before successful integration.
- Branch lineage, integration sequence, and post-merge retention are documented in `RELEASE-DESIGN.md` and `RELEASING.md`.
- Release workflow audit: both branch versions of `release.yml` still publish only MFT/CLI and DirectShow from one job. The FFmpeg Windows ZIP is a short-retention CI/test package containing fixtures and diagnostics; it is not suitable as a release asset. The clean FFmpeg package, three independent build/package jobs, and all-success publish fan-in remain unimplemented.
- Design audit recorded in `RELEASE-DESIGN.md` (commit `c184d7f9`). Branch lineage details recorded in commits `75d5293` and `061d45f`.


The master-only shared-change applicability audit is recorded in [RELEASE-DESIGN.md](RELEASE-DESIGN.md). Historical branches remain immutable snapshots; forward fixes are applied to the active integration line and then reconciled into master.
