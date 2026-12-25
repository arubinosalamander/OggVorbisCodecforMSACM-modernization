# Project status and handoff

## Latest continuation update — stream-copy closed; seek marker instrumentation (2026-12-25)

- Issue [#13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) is closed after Linux and Windows x64 all-six-tag stream-copy passes in [51764611387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611387). Both copy modes, exact compressed page retention, WAV tag/extradata/header retention, and decoded PCM equality passed on both platforms.
- Issue [#12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12) remains open. The seek-to-zero no-preroll marker has not yet fixed Mode 2's 576-frame offset. Commit [0544b1a20857ed7b46fdc02f685cda7af49c240c](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/0544b1a20857ed7b46fdc02f685cda7af49c240c) adds temporary logs for demuxer seek, marker attachment, decoder flush, and marker consumption. Diagnostic runs: [Linux runtime 51765225837](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225837), [patch check 51765225843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225843).
- Full-default Windows package/FATE run [51764611365](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611365) was superseded/cancelled by the diagnostic source change. The current coordinated full-default validation is [51765225835](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225835). Do not claim full-default package acceptance until that run passes.
## Latest continuation update — zero seek starts at WAVE data origin (2026-12-25)

- Commit [583def4b5104eb710462c57ade68999ee8c98f61](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/583def4b5104eb710462c57ade68999ee8c98f61) changes the OVCM seek-to-zero path: instead of selecting the first indexed key page (which can omit an initial continued Ogg page), it seeks directly to `ovcm_data_start`. The first audio granule page carries `ovcm_seek_preroll=0`, so the decoder does not discard the initial block. Nonzero seeks still use indexed preroll.
- New validation runs:
  - [Patch check 51764270322](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270322)
  - [Linux WAV/Wave64 seek matrix 51764270239](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270239)
  - [Linux + Windows copy regression 51764270247](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270247)
  - [Windows package 51764270235](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270235)
  - [Upstream FATE 51764270291](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270291)
  - [Coordinated full-default validation 51764270267](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270267)
## Latest continuation update — preserve initial audio block on seek-to-zero (2026-12-25)

- Linux runtime [51763309087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309087) confirmed that the remaining Mode 2 seek-to-zero loss is exactly one 576-frame PCM block. The cause is now identified in the decoder: every FFmpeg flush calls `reset_for_seek(true)`, which deliberately discards the first PCM block as overlap preroll. With Mode 2/3 headers installed out-of-band, the first page after a seek-to-zero is already the first audio page, so there is no earlier audio block to discard.
- Commit [3ae3a38f085e4c29f95520cb139963ebf3a4bcd1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/3ae3a38f085e4c29f95520cb139963ebf3a4bcd1) adds a demuxer marker `ovcm_seek_preroll=0` to the first granule page after a zero seek. The decoder adapter consumes this marker and resets with preroll disabled before decoding that first page. Nonzero seeks retain normal preroll. This applies to WAV and Wave64; AVI behavior is unchanged.
- Validation for the zero-seek marker:
  - [Patch check 51763867043](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867043)
  - [Linux six-tag WAV/Wave64 seek matrix 51763867060](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867060)
  - [Linux + Windows copy regression 51763866997](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763866997)
  - [Windows package 51763867031](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867031)
  - [Coordinated full-default validation 51763867009](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867009)
- Patch-check [51763867043](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763867043) passed on commit 3ae3a38: apply, idempotency, configure, adapter compile, codec registration and all six WAVE tags. Runtime and copy tests are still running.
- The seek-to-zero data-origin patch passes full patch validation in [51764270322](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764270322): apply, idempotency, configure, adapter compilation, registrations, and all six tags.
- Commit [46ec55da010cf8b3b4250489583a8ebde88941ce](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/46ec55da010cf8b3b4250489583a8ebde88941ce) also arms `ovcm_seek_preroll=0` for the first audio granule page on WAV/Wave64 open, not just explicit seek-to-zero. This handles FFmpeg's `-ss 0` path when it flushes the decoder without calling the demuxer seek callback. Nonzero seeks clear the marker. New validation:
  - [Patch check 51764611361](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611361)
  - [Linux WAV/Wave64 seek matrix 51764611352](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611352)
  - [Linux + Windows copy regression 51764611387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611387)
  - [Windows package 51764611356](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611356)
  - [Upstream FATE 51764611347](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611347)
  - [Coordinated full-default validation 51764611365](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611365)
- Stream-copy Issue [#13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) is now closed. Dual-platform run [51764611387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51764611387) passed on Linux and Windows x64 for all six tags, both `-c copy` and explicit `-c:a copy -tag:a`, byte-identical compressed Ogg page data, unchanged WAVEFORMATEX/extradata with `nBlockAlign=1`, and byte-identical decoded PCM (2,116,800 bytes per fixture).
- Diagnostic run [51765225837](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765225837) showed Mode 1's no-preroll marker is attached and consumed, but Mode 2's marker is absent. Commit [45ff22181f6a45cdf63eb20ca8f5916873fb393c](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/45ff22181f6a45cdf63eb20ca8f5916873fb393c) now builds the Ogg index before deciding whether a request is a start seek, logs `timestamp` and first-granule origin, and treats `timestamp <= first_granule` as a seek to `ovcm_data_start`. Current validation: [runtime 51765596456](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596456), [patch check 51765596501](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596501), [copy regression 51765596454](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596454), [coordinated full-default 51765596460](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596460).
- Correction: the prior missing Mode 2 warning logs were not evidence that the demuxer path was bypassed; the seek-zero runtime command used `-v error`, suppressing the temporary AV_LOG_WARNING diagnostics. The instrumented runtime [51766296381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766296381) compiled but failed in the WAV seek matrix. Commit [5dc6476952c778d1b34a16370bbeb269b687c47a](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/5dc6476952c778d1b34a16370bbeb269b687c47a) changes the seek-zero test to capture and print warning logs for Mode 2. Diagnostic runtime [51766716792](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766716792).
- The first-page marker change is still under test. Commit [089469a7f8b855765ca85f316e8d9270ddbd320b](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/089469a7f8b855765ca85f316e8d9270ddbd320b) adds a bounded first-12-page trace including serial number, granule, flags and page sequence, including serial -1 pages. New validation: [runtime 51767559655](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767559655), [patch check 51767559560](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767559560).
- The warning-level trace isolated the 576-frame loss: Mode 2's first audio packet spans an initial Ogg page and a continued page. The old marker was attached only to the first page with a nonnegative granule; resetting the decoder there discarded the already-buffered first-page fragment. Commit [8a8a68b6d0927ff3f04fde53cefcbae5da5288c7](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/8a8a68b6d0927ff3f04fde53cefcbae5da5288c7) moves the marker to the first Ogg page packet, before any page fragments are fed to the decoder, and merges it with granule-origin metadata. Validation: [patch check 51767171894](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767171894), [Linux seek runtime 51767172026](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767172026), [Windows package 51767172054](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767172054), [copy regression 51767171981](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767171981), [coordinated full-default 51767172070](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51767172070).
- The WAV page diagnostic compile initially failed because its logger referenced a block-local serial variable. Commit [b1b6ef23bd481fbae604aefcf67cc841ae8466c0](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/b1b6ef23bd481fbae604aefcf67cc841ae8466c0) reads serial directly from the page header. New runs: [runtime 51766296381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766296381), [patch check 51766296309](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766296309).
- The first WAV header/page diagnostic patch had a Python quoting error and failed before applying; commit [63a19f17b02ff4ba850391954d4967c4a567912c](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/63a19f17b02ff4ba850391954d4967c4a567912c) fixes the generated C string escaping. New diagnostics: [runtime 51766169177](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766169177), [patch check 51766169196](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766169196).
- Mode 2 still bypasses the no-preroll marker path: [runtime 51765596456](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51765596456) logged marker attachment/consumption for Mode 1 but neither for Mode 2. Commit [dba16543e452c3c0aa9d48085ffbd2290dee4871](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/dba16543e452c3c0aa9d48085ffbd2290dee4871) adds temporary WAV header and first-eight-page diagnostics to identify why. Runs: [runtime 51766054703](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766054703), [patch check 51766054778](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766054778), [coordinated release 51766054735](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51766054735).
- Issue [#12 WAV/Wave64 seeking](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12) remains open; the latest seek-to-zero marker attempt is still under investigation.

## Latest continuation update — copy tests green, WAV seek refinement (2026-12-25)

- The dedicated Linux copy matrix [51762439834](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439834) passed all six OVCM tags for both `-c copy` and `-c:a copy -tag:a`: compressed Ogg data and WAVEFORMATEX/extradata are byte-identical; decoded PCM is byte-identical. This verifies the serial -1 pseudo-CBR page timestamp fix.
- The same workflow now has a Windows x64 copy job. Run [51762774358](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762774358): Linux job passed; Windows bridge build and patch application passed, with focused FFmpeg configure/build/copy checks still in progress.
- Commit [b76a11fcd180eba27c7499a84b276500f006630d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/b76a11fcd180eba27c7499a84b276500f006630d) separates the two patcher anchors correctly: W64 uses the `avio_seek(data_ofs)` anchor; RIFF/WAV uses the preceding metadata-conversion block. This avoids the duplicate-anchor/argument issue in the first internal-normalization attempt. New validation runs are queued:
  - [Patch check 51763309078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309078)
  - [Linux runtime 51763309087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309087)
  - [Copy regression 51763308889](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308889)
  - [Windows package 51763308987](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308987)
  - [Coordinated release 51763308923](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308923)
- Commit [603c4580e6cb284191345dfc210f87b44727fb58](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/603c4580e6cb284191345dfc210f87b44727fb58) now normalizes OVCM's internal `codecpar->block_align=0` before generic packet sizing in both WAV and Wave64 demuxers, while preserving the CLI-compatible on-disk `nBlockAlign=1`. Validation is running:
  - [Patch application/idempotency/compile 51763143964](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143964)
  - [Linux six-tag seek runtime 51763143883](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143883)
  - [Linux + Windows copy regression 51763143898](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143898)
  - [Windows package 51763143904](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143904)
  - [Coordinated full-default release validation 51763143866](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763143866)
- Patch check [51763309078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309078) passed again with the WAV/W64 internal block-alignment normalization: integration apply, idempotency, FFmpeg adapter configure/compile, registration, and six WAVE tags all succeeded. The Linux seek matrix [51763309087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309087) and dual-platform copy matrix [51763308889](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763308889) are running.
- With the corrected distinct WAV/W64 anchors, patch check [51763309078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51763309078) now passes end-to-end on commit b76a11f: integration apply, idempotency, configure, adapter compile, registration, and six tags.
- The WAV/Wave64 writer now emits the CLI-compatible on-disk `nBlockAlign=1`, while AVI remains zero. However, Linux runtime run [51762439826](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439826) found a Mode 2 seek-to-zero regression: output begins 576 PCM frames late. This indicates the WAV/Wave64 demuxers must normalize OVCM's *internal* `codecpar->block_align` back to zero after reading the file header, before `set_max_size()`, while preserving the on-disk value of one. Issue #12 records this refinement. No seek fix is claimed yet.
- The product full-default Windows build and upstream FATE validation in coordinated run [51762439895](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439895) are still running. Do not treat the earlier run 51761375112 as evidence; it was superseded.
- Open acceptance: [#12 WAV seeking](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12), [#13 stream copy](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13) (Linux green; Windows pending), [#14 full FFmpeg product features](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14).

## Latest continuation update — WAV seek and stream-copy fixes committed (2026-12-25)

- Commit [fc95f0f5db35a03de9f85454322dae67ff4919b0](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/fc95f0f5db35a03de9f85454322dae67ff4919b0) updates the FFmpeg 9.1 patcher:
  - WAV/Wave64 OVCM `nBlockAlign=1` to match the standalone CLI; AVI retains `nBlockAlign=0` for DirectShow AVI Splitter.
  - Every Ogg page receives a valid timestamp. Pseudo-CBR serial -1 pages and granule-less continuation pages inherit the latest audio granule (or zero before audio), so stream copy does not discard them as `AV_NOPTS_VALUE`.
  - Updated the six-tag WAV header validator, FFmpeg integration documentation, and stream-copy regression checks.
- Commit [a86b22b41b3e79c3c441e476feebdbf4dc00719d](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/a86b22b41b3e79c3c441e476feebdbf4dc00719d) corrects escaping in the patcher's generated RIFF source line. The fc95f0f run group is being superseded; use the a86b22b run group for validation:
  - [WAV copy regression 51762340563](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340563)
  - [Linux runtime matrix 51762340571](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340571)
  - [Patch/idempotency check 51762340567](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340567)
  - [Windows package 51762340677](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340677)
  - [Upstream FATE 51762340581](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340581)
  - [Coordinated release validation 51762340570](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762340570)
- Commit [6c93deb7817b23f8383cdbcac4045570207461aa](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/6c93deb7817b23f8383cdbcac4045570207461aa) corrected newline escaping in the generated RIFF patch. Patch-check run [51762439856](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439856) has now passed both "Apply integration" and "Verify idempotency"; adapter configure/compile and registration checks are still running. The new copy run [51762439834](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439834) has also fetched FFmpeg and applied the corrected patch successfully.
- Patch-check run [51762439856](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51762439856) has now passed end-to-end: patch application, idempotency, FFmpeg configure, OVCM encoder/decoder translation-unit compilation, codec registration, and all six WAVE tag registrations.
- Do not close Issues #12 or #13 until their respective WAV seek and six-tag copy regressions pass. Do not mark Issue #14 complete until the upstream-default Windows package, feature smoke checks, dependency/license staging, FATE, DirectShow, and assembly pass.

## Latest continuation update — OVCM WAV format and stream copy (2026-12-25)

- Stream-copy workflow [51761587273](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761587273) built FFmpeg and passed the Mode 1 (0x674f) copy tests: both `-c copy` and `-c:a copy` retained the format/extradata and compressed Ogg bytes exactly, and decoded PCM was byte-identical. The test failed at Mode 2 (0x6750) because its output data chunk differed. Diagnostic rerun [51761825775](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761825775) adds per-page serial/sequence/granule/size comparisons and uploads generated WAV diagnostics; it is still running.
- A source-level differential has also identified a likely explanation for the reported FFmpeg-vs-CLI WAV seek behavior: `mf-transform/tests/interop_wav.cpp` writes OVCM `nBlockAlign=1`, while the current FFmpeg `riffenc.c` patch forces `nBlockAlign=0` for all OVCM WAVEFORMATEX output. Zero was required for AVI/DirectShow packet indexing, but applying it to WAV/Wave64 is unnecessary and differs from the known-good CLI header. This is documented in Issue #12. Planned correction: keep zero only for AVI and use one for WAV/Wave64, then update the WAV header validator and rerun the six-tag seek matrix plus AVI DirectShow tests.
- The full-default product configure change remains under validation in coordinated run [51761375112](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761375112): source guard and MFT/CLI passed; the FFmpeg Windows package and upstream FATE builds are still running. The Linux focused runtime matrix [51761374829](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761374829) passed all jobs. This Linux success does not validate the new Windows full-default package profile or legacy-player WAV seeking.
- Issues: [#12 WAV seek](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12), [#13 WAV stream copy](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13), [#14 upstream FFmpeg feature profile](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14). All remain open.

## Latest continuation update — FFmpeg product feature policy (2026-12-25)

- User clarified the intended scope: add OVCM to FFmpeg without arbitrarily reducing FFmpeg's existing capabilities. Issue [#14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14) tracks restoring the normal upstream feature profile in the distributable product.
- Commit [95d90fdd32b1dd6d6f43c593c401af15a645acc7](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/95d90fdd32b1dd6d6f43c593c401af15a645acc7) removes `--disable-everything` and the hand-maintained component allowlist from the Windows product configure command. It keeps LGPL policy exclusions (`--disable-gpl --disable-nonfree`), shared DLL linking, FFmpeg tools, SDL2/DirectShow integration, and explicit OVCM encoder/decoder enablement. NASM is installed so normal x86 assembly optimizations are not disabled.
- The Linux runtime workflow retains its small component set strictly as a focused CI test profile; a comment now explicitly separates it from the distributable product build.
- The package now records a generated `FFmpeg-FEATURES.txt` inventory, declares the upstream-default feature profile in its manifest, and smoke-tests representative H.264 decode, AAC encode, MP4 mux, Matroska demux, scale/aresample filters, network protocols, and OVCM registration. The release ZIP validator rejects `--disable-everything` in the product recipe/log and checks the feature inventory.
- `ffmpeg/README.md` now documents the distinction between the minimal Linux test profile and the full-default Windows product profile. Optional external-library integrations remain dependent on build-environment availability; GPL/nonfree components remain excluded by explicit distribution policy.
- The preceding WAV seek regression CI run [51760846368](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51760846368) completed successfully, including the all-six-tag WAV seek matrix. Coordinated run [51760846287](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51760846287) has MFT/CLI and source verification passed; the FFmpeg package build and upstream FATE build were still in progress at last inspection. These runs predate commit 95d90fd and do not validate the new full-default product build.
- Follow-up commit [74b60fe36e489e144927ef0a6ed079fcf1dfbf00](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/74b60fe36e489e144927ef0a6ed079fcf1dfbf00) adds a dedicated six-tag WAV stream-copy workflow at [run 51761587273](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51761587273). It tests both `-c copy` and `-c:a copy`, automatic and explicit tag propagation, byte-identical Ogg-page payloads, unchanged WAVEFORMATEX/extradata, and byte-identical decoded PCM. The job is running; do not claim copy works until it passes.
- No merge, tag, publication, or branch operation was performed. The new full-default product build must pass its Windows package smoke, dependency/license staging, FATE, DirectShow, and release-assembly checks before this change is accepted.

## Latest verified continuation — 2026-12-25

- Coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) completed successfully: source guard, FFmpeg shared-DLL package, MFT/CLI package, upstream FFmpeg FATE suite, DirectShow package, and release-assembly check all passed. The tag-only publish job was skipped on this branch push. No tag or publication occurred.
- FFmpeg package portable build, clean staging, clean-PATH smoke, and artifact upload passed. FATE explicitly ran and passed the upstream suite. DirectShow fixture generation, build, registration/test/unregister, and package upload passed.
- All three run artifacts were downloaded and inspected. Outer artifact ZIPs and inner product ZIPs pass integrity checks. All three manifests identify source commit `fb268cd0dc24bb747adfd392323ffc5aa4e3593a`, Windows x64, and version `ffmpeg-integration`. FFmpeg manifest identifies n9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5` and shared linkage.
- FFmpeg package contains 57 entries, including shared DLLs, OVCM bridge, ffmpeg/ffplay/ffprobe, exact corresponding source tarball, OVCM patch, configure recipe/log, LGPL text, per-file FFmpeg license summary, notices, and runtime license inventory. Source tar integrity passed; no absolute or parent-traversal paths were found. Reverse dry-run of the supplied OVCM patch against the packaged source passed for all 12 patched files. Archive SHA-256: `8046b3384c72b6b8c67332ef878d4c729807e9527f3615375b7ea706fd9c1d06`; patch SHA-256: `4c0d89afed64b91b773e3afa52f86038b53d1120557479c61c7caf814a034735`.
- PE import-table inspection of all 24 packaged EXE/DLL files found no missing third-party imports: FFmpeg shared DLLs, SDL2/SDL3, libgcc, libiconv, libwinpthread, and zlib are present. Remaining imports are Windows system DLLs/API sets. License texts/inventory for bundled runtime libraries are present.
- This is successful engineering/package validation and substantial LGPL source/relink evidence, not a legal opinion. Still pending: qualified LGPL 2.1 compliance review; physical Windows speaker/backend, live network input, and DirectShow capture acceptance. Do not merge, tag, or publish without explicit approval.

### Active task queue (refreshed 2026-12-25)
0. Investigate FFmpeg-generated OVCM WAV seek regression ([issue #12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12)). Added repeated non-monotonic input seeks and output-side `-ss` PCM comparisons for all six tags in commit `822a17322a94b28cc582540bfa9f0b1fe218e26d`. Removed the unrelated AVI-specific test expansion in commit `71fb648da5f5cee1fe772ae576592da957239d7f`. CI is running on the latest branch commit; do not claim tests pass until it completes.
1. Restore and validate the full upstream FFmpeg default feature profile in the distributable Windows package ([issue #14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14)); latest implementation commit 95d90fd, CI pending.
2. Diagnose and support OVCM WAV stream copy with `-c:a copy` ([issue #13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13)).
3. Obtain qualified LGPL 2.1 compliance/legal review before public distribution. Issue #10 remains open pending this review.
4. Complete physical Windows speaker/backend, live network-input, and DirectShow capture acceptance on real Windows hardware; see [WINDOWS-LIVE-PLAYBACK-TEST.md](ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md).
5. No branch creation/deletion, PR, merge to master, tag, or release publication without explicit approval.

---

## Current work directive (2026-12-25)

This section is authoritative; older historical statements below are retained only as chronology and must not override it.

- Active FFmpeg work branch: `ffmpeg-integration`. Make ongoing FFmpeg changes directly here. Do not create fix branches or replacement PRs.
- Canonical `master` already contains PR #6 at merge commit `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. Do not make another master merge, tag, or release without explicit user approval.
- PRs #8 and #9 are closed unmerged. Their redundant branches are user deletion candidates. The full-duration reference correction has now been applied directly on `ffmpeg-integration` in commit `d9ae3cb1c9275eccf8db43d5018a1d84c2eaffe9` by decoding the supplied legacy AVI for up to 15 seconds before comparing seeks at 5 and 9 seconds.
- PR #7 (`actions/github-script` 8.0.0 → 9.0.0) was merged into `master` after its complete coordinated PR validation passed: run [51727582055](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727582055) passed source verification, FFmpeg FATE, FFmpeg package, MFT/CLI package, DirectShow package, and release assembly. Merge commit: `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. The action is pinned to immutable commit `3a2844b7e9c422d3c10d287c895573f7108da1b3`. The Dependabot branch ref is absent after the merge; see the verified handoff in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
- LGPL distribution path: shared FFmpeg DLL linking, pinned n9.1 corresponding source, OVCM patch, configure recipe/log, and runtime license notices are implemented on `ffmpeg-integration`. Earlier run [51750675674](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51750675674) was superseded/cancelled by a README path-filter trigger. Replacement coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) completed successfully: all source, FFmpeg package, MFT/CLI, FATE, DirectShow, and release-assembly jobs passed. The publish job was skipped because this was a branch push. All three artifacts were downloaded and inspected; see the authoritative latest continuation section above. Legal review and physical Windows hardware acceptance remain outstanding. Do not merge, tag, or publish.
- Malformed Ogg regression tests were expanded on `ffmpeg-integration` in commit `c0d3a4c6e15738a6dcbb129f4828c4feaa85a80a`: fixed-header, lacing-table, and page-body truncation plus capture-pattern recovery, for all six tags. Patch-check [51740651433](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651433) passed. The bridge CTest suite containing the new malformed-page cases passed on Linux in FATE run [51740651386](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651386) and on Windows in package run [51740651387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651387). Full Linux FFmpeg runtime [51740651422](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651422) also passed the WAV/Wave64/AVI, seek/reset, mono legacy-rate, and non-seekable pipe matrix. The shared-link Windows package [51740651387](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651387) is still building; full upstream FATE [51740651386](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740651386) is also still running.
- Validation after the direct fixes: Windows package [51736896227](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736896227) reached the generated-tag AVI matrix but its 3-minute step timeout fired during OVCM 0x6770 AVI 1-second seek; the legacy fixture 5s/9s comparisons passed, and all six DirectShow fixtures were uploaded as artifact 17829746594. This is a test-time-budget failure, not a seek-content assertion failure. Raised that step timeout from 3 to 10 minutes in commit `9a3a389e3f4d70b176d880ffb12d980d720f1781`; Windows package job in [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143) passed, including the full portable package smoke/seek checks. Its separate six-tag DirectShow job is still running. Coordinated release [51736911496](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911496) passed FFmpeg and MFT/CLI package jobs but was cancelled when the timeout update triggered a fresh run. Replacement coordinated run [51738671089](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671089) has passed source verification, FFmpeg package, and MFT/CLI package; upstream FATE and DirectShow package tests are still running. Post-PR-#7 master run [51740016246](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740016246) is also running; source verification and MFT/CLI passed, while FFmpeg package/FATE are in progress. Targeted DirectShow run [51740016279](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740016279) has passed fixture detection and is running the full matrix. DirectShow targeted [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) succeeded: v9 github-script fixture discovery passed, all six fixtures were downloaded/validated, and the full matrix passed 13/13 (7/7 seek/graph tests plus 6/6 moving-picture A/V sync tests). Each A/V case captured 300 changing full-playback frames and 125–126 changing segment-stop frames; start delta was 0 and maximum segment-stop end delta was 643,084 ticks (64.31 ms), within the 800,000-tick (80 ms) tolerance. Segment-stop PCM matched the full-decode baseline byte-for-byte for all six tags. Do not mark the remaining jobs complete until they finish.
- Master CI evidence: coordinated release [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all package jobs, FATE and assembly. Separate Windows package [51727479233](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479233) failed because the seek reference was only 1.894 seconds; separate DirectShow targeted run [51727479255](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479255) then lacked the fixture artifact. The direct 15-second correction is intended to fix this; CI confirmation is pending.
- Manual ZIP inspection of artifacts from run 51727479305 confirms all three archives are present, their manifests agree on source commit `0b477e03ceb5d6e000172b4ded9e1c564f374a99` and Windows x64, and project/codec/BaseClasses/runtime license files are present. Release blocker: the release workflow uses static FFmpeg linking (no `--enable-shared`, no `libav*.dll` in the ZIP). The test-only artifact includes the full FFmpeg source archive, but the release ZIP does not. FFmpeg's official LGPL checklist recommends dynamic linking and exact corresponding source; LGPL 2.1 §6(a) also permits a complete source/relink path, subject to the required materials. Issue #10 now tracks a shared-DLL prototype. Initial prototype commit `1baf202ebe2e9334fa70e61f692363bf32d145d9` enables `--enable-shared --disable-static` in the Windows test-package workflow and stages generated FFmpeg DLLs with runtime dependency collection; CI [51740432605](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51740432605) is queued. Do not copy the prototype to the release workflow until the Windows package test proves the DLL dependency and OVCM bridge linkage work.
- No release tag, publication, branch deletion, workflow-run deletion, or artifact deletion was performed. Branch lifecycle policy is now mandatory in [AGENTS.md](AGENTS.md), with the live inventory and handoff recorded in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).

### Branch disposition (see [BRANCH-REGISTER.md](BRANCH-REGISTER.md) for lifecycle evidence and deletion criteria)
- Keep: `master` (canonical), `ffmpeg-integration` (active), `ffmpeg-v0.1.0-20261225` (frozen feature snapshot), `archive/master-legacy`, and `directshow-v0.1.0-20261224` (historical snapshots).
- Previously tracked cleanup candidates `fix/ffmpeg-fixture-reference`, `fix/ffmpeg-windows-fixture-reference`, and `integration/ffmpeg-release` are absent from the complete branch listing; their deletion time/actor is unverified. Their original purpose and handoff are preserved as `absent-unverified` in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
- `dependabot/github_actions/actions/github-script-9.0.0`: PR #7 is merged at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`; the branch ref is now absent from the complete branch listing. The actor/mechanism is not attributed. See [BRANCH-REGISTER.md](BRANCH-REGISTER.md).
- `ffmpeg-v0.1.0-20261225` is 19 commits behind active `ffmpeg-integration`; keep it as a frozen pre-follow-up snapshot, not as the active code line.

### Active task queue (refreshed 2026-12-25)
1. Coordinated run 51751475464 and all three package ZIPs passed CI and initial manual content inspection; remaining review is configure-log/build correspondence and compatibility review.
2. Obtain appropriate LGPL 2.1 compliance/legal review before public distribution; CI evidence is not a legal opinion.
3. Complete physical Windows speaker/backend, live network-input, and DirectShow capture acceptance using real hardware; see [WINDOWS-LIVE-PLAYBACK-TEST.md](ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md).
6. Retain standalone DirectShow evidence [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) (7/7 graph and 6/6 A/V tests passed) and Windows package evidence [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143) (package build/smoke passed); confirm coordinated DirectShow packaging in 51750675674.
7. [x] Finish Dependabot PR #7; merged to master at `19cf891aacf5a7e7738c40f4c314fdefbad493cf`. [x] Finish malformed/truncated decoder coverage; Issue #11 is closed.
8. No branch creation/deletion, PR, merge to master, tag, or release publication without explicit approval. Update this snapshot and issue #2 after each meaningful result.

The maintained task system is this file plus GitHub issue #2; there is no root `TODO.md` on this branch. Do not create a duplicate TODO list.

Snapshot: 2026-12-25
Active work branch: `ffmpeg-integration`
Canonical release branch: `master`
Historical snapshots: `archive/master-legacy`, `directshow-v0.1.0-20261224`

This file is the current cross-component handoff. Older chronological notes from earlier snapshots were removed from this top-level status and should not be used as current state. Detailed technical experiment history remains in [FFmpeg integration status](ffmpeg/INTEGRATION-STATUS.md).

## Objective

Preserve the original ACM codec and complete three independent Windows x64 deliverables:

1. Media Foundation Transform / CLI
2. DirectShow filter
3. FFmpeg 9.1 integration

Maintain and validate post-integration FFmpeg work on `ffmpeg-integration`; preserve canonical `master` as already integrated by PR #6. Do not make further master merges or publish a release without explicit user approval. Any future release must use the coordinated three-package pipeline and satisfy all package, FATE, licensing, and hardware acceptance gates.

## Windows FFmpeg live playback correction (2026-12-25)

The original FFmpeg package omitted `ffplay.exe` and `ffprobe.exe`, disabled
network input, and had no speaker playback path. This is now corrected in the
active feature/integration lines:

- Build and package `ffmpeg.exe`, `ffplay.exe`, and `ffprobe.exe`.
- FFplay is linked to SDL2. The pinned SDL2 Windows configuration is checked
  for WASAPI, DirectSound, and dummy audio drivers. Select hardware
  backends with `SDL_AUDIODRIVER=wasapi` or `directsound`; these are SDL
  driver names, not FFmpeg `-f` muxers.
- Enable DirectShow capture, HTTP/HTTPS, TCP/UDP, RTP, RTSP/SDP, Ogg demuxing,
  and native Vorbis decoding for live inputs.
- Enable FFplay's audio/video filter source/sink components and smoke-test
  FFplay with SDL's dummy audio driver, FFprobe OVCM metadata, protocol and
  demuxer registration, and Vorbis decoder registration.
- Include `WINDOWS-LIVE-PLAYBACK-TEST.txt` in the FFmpeg package for physical
  speaker, network stream, DirectShow capture, pause/resume, and endurance
  acceptance.
- Upstream FFmpeg 9.1 has no `dsound`, `wasapi`, or SDL `libavdevice` output
  muxer. Do not claim `ffmpeg.exe -f dsound/wasapi`; FFplay SDL2 is the
  supported standard speaker playback route. A custom CLI outdev would be a
  separate extension.

A source-driven validator now checks every `--enable-<component>` name in the
release workflow against the pinned FFmpeg source declarations. This caught
and corrected invalid filter and PCM component names before the new build.

Current refs:
- Feature branch `ffmpeg-integration`: `b309965f5cc6a5095ba95e3d31e5fac5701973a9`
- Integration PR #6 head: `e484913e96bafb7581a8955f633234856b51126f`
- PR #6 remains draft; master and historical refs are unchanged.

Latest validation for the current integration head:
- Windows three-package pipeline: [51685690275](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690275)
- FFmpeg runtime: [51685690304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690304)
- FFmpeg patch check: [51685690296](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690296)
- FFmpeg FATE: [51685690317](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51685690317)

These runs are pending/in progress, not yet passing. Physical speaker and
capture-device acceptance remains a separate Windows hardware test.

## Current component status

| Component | Latest verified state | Remaining release work |
|---|---|---|
| Original ACM | Source, installation files, and original documentation remain preserved. | No original-driver fixture work is in the current release scope. |
| MFT / CLI | Coordinated release validation [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed all four CTests and produced the clean MFT/CLI package artifact. | Rebuild and inspect the final release ZIP from the integrated `master` commit; verify the manifest and complete notices. |
| DirectShow | Coordinated release validation [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed all 14 CTests, including six-tag seek and moving-picture A/V tests. | Rebuild and inspect the final release ZIP from the integrated `master` commit; include the BaseClasses MIT license. |
| FFmpeg | Linux FFmpeg 9.1 runtime integration passed in [run 51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696). The Windows portable-package job and separate six-tag DirectShow job both succeeded in [run 51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683). The artifact `ovcm-ffmpeg-windows-x64` remains a CI test package, not a release ZIP. | Confirm FATE suite completion, latest Windows/DirectShow matrices, and produce a clean end-user ZIP without fixtures, logs, or source/build trees. |
| Coordinated release | Three package jobs, an upstream FFmpeg FATE gate, clean staging, manifests, source/license notices, and success-only publish fan-in are implemented on `ffmpeg-integration`; the first full pipeline run [51669182266](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669182266) passed MFT/CLI but exposed the missing DirectShow fixture dependency; corrected run [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) completed successfully: all three package jobs, the FFmpeg FATE gate, and the three-artifact assembly check passed; the tag-only publish job was correctly skipped on a branch push. The tested workflow source was `21aa0fe0728471f811606e7eccd772e3a3a5a08e`; subsequent feature-branch commits through the current documentation head do not change the release workflow or product sources. No release tag has been used and the pipeline is not yet promoted to `master`. Published `v0.1.0-alpha.2` remains immutable and contains only MFT/CLI and DirectShow assets. | Inspect package contents and metadata in more depth, then prepare the master-based reconciliation branch. The corrected run completed successfully, but the ZIPs still require a manual content/license review before release approval. |

## Current CI evidence and artifact boundaries

- Release pipeline validation [51669182266](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669182266): master-source guard and MFT/CLI package job passed; DirectShow package CTest failed because the job had not generated/downloaded its six AVI fixtures. FFmpeg portable build and full FATE build were still running at the time of review. This is a packaging-workflow dependency omission, not a codec regression.
- Corrected release pipeline [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) now makes DirectShow depend on the tested FFmpeg package, extracts that ZIP, generates the six-tag moving-picture AVI fixtures, and applies the DirectShow byte-clock preparation before running CTest. The MFT/CLI artifact is 484,531 bytes (SHA-256 `48a3e6ea271797ae79d6f433052cc7a07409f37a1eb439056d186979cf51b34e`); the FFmpeg artifact is 2,131,337 bytes (SHA-256 `64db741b9062e8a03faa13bd43cc3edcdde066ad731a414988f678ac77885dbc`). DirectShow CTest passed 14/14, including six-tag seek and A/V synchronization; the upstream FFmpeg FATE job completed successfully. The assembly check downloaded all three ZIPs and verified their SHA-256 digests and exact count. The publish job was skipped because the run was a branch push. The three artifacts are temporary CI outputs (7-day retention), not published release assets.

- FFmpeg Linux runtime: [51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696) — successful six-tag integration/runtime validation.
- FFmpeg Windows: [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) — the `windows-package` job succeeded; artifact `ovcm-ffmpeg-windows-x64` is a CI test package, not a release ZIP. The separate DirectShow six-tag job also passed.
- MFT/CLI: [51663420490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663420490) — development artifact `vorbis-mf-transform-x64`.
- DirectShow: [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) — development artifact `vorbis-directshow-x64`.
- FATE: the earlier [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740) run failed at FFmpeg link before the suite started. The corrected bridge-linked, immutable-source run [51668328666](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51668328666) has not yet completed; the release-candidate FATE gate will run again in the coordinated release pipeline; do not mark the FATE gate complete until the actual suite succeeds.

CI artifacts expire and are not GitHub Release assets. Do not include generated AVI fixtures, test media, configure logs, comparison scripts, CI diagnostics, or a full FFmpeg source/build tree in end-user packages.

## Release target

One GitHub prerelease, built from one tagged `master` commit, with three separate ZIPs:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

The FFmpeg ZIP must contain the portable executable, OVCM bridge, only required runtime DLLs, user documentation, manifest, and all applicable project/FFmpeg/codec/runtime notices and source/patch attribution. Each package must be staged from an empty directory. The publish job must depend on all three package jobs, the upstream FFmpeg FATE job, and the three-artifact assembly check; it must not run if any gate fails, is cancelled, or is skipped.

The canonical `master` workflow still has one combined Windows job and publishes only MFT/CLI and DirectShow. The successful validation run is based on commit `21aa0fe0728471f811606e7eccd772e3a3a5a08e`; current feature head is four documentation-only commits later, so workflow/product validation remains applicable. The feature branch now implements the three-package pipeline in `.github/workflows/release.yml`; `.github/workflows/release-package-validation.yml` invokes it on relevant feature-branch pushes. The publish job is tag-only, so validation pushes build and verify all three packages without creating a release.

Provisional next version: `v0.1.0-alpha.3`. Do not create the tag until every release gate passes on the integrated `master` commit. Never move or reuse published tags.

## Branch and history policy

- `ffmpeg-integration` is the only active FFmpeg work branch.
- `master` remains canonical and must retain all master-only commits.
- `archive/master-legacy` and `directshow-v0.1.0-20261224` are historical snapshots; do not add commits to them.
- Once FFmpeg integration is complete, prepare a reviewable integration branch from current `master`, reconcile the feature branch into it, and preserve the master-only history. Do not force-update `master` or blindly cherry-pick the entire divergent commit set.
- After successful integration into `master`, rename the completed feature ref to `ffmpeg-v0.1.0-YYYYMMDD` (expected date-based name: `ffmpeg-v0.1.0-20261225`). Verify that the renamed ref points to the exact former feature tip before deleting the old ref. Do not rename before the merge succeeds.

The historical progression describes project work sequence, not guaranteed linear Git ancestry. See [release design](RELEASE-DESIGN.md) for the master-only applicability audit and reconciliation procedure.

## Remaining work, in execution order

1. Completed: corrected coordinated run [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed the bridge build, portable FFmpeg package smoke test, upstream FATE suite, DirectShow 14/14 CTests, all three package jobs, and the three-ZIP assembly check.
2. Review the three generated ZIPs in detail for package contents, manifests, runtime dependencies, and license completeness. The automated smoke and assembly gates passed; manual package review remains open.
3. Inspect all three ZIP contents and verify each manifest records the same source commit and architecture.
4. Completed: refreshed branch heads and merge-base, created master-based branch `integration/ffmpeg-release`, reconciled the feature tree while retaining master ancestry, and opened draft PR [#6](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/6).
5. Run the complete release-candidate matrix on `integration/ffmpeg-release` (current run [51673589650](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589650), with component checks [51673589632](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589632), [51673589660](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589660), [51673589664](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589664), [51673589709](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589709), [51673589677](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589677), and [51673589661](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673589661)); merge PR #6 only after every required check and package review passes, then build all three release packages from that exact master commit.
6. Only after all gates pass, create the unused annotated alpha tag and verify all three release assets.
7. After successful integration, preserve the feature tip under `ffmpeg-v0.1.0-20261225`.

## Operational constraints

- Use hosted CI and repository history as the validation source; do not assume a local checkout.
- Do not prune workflow history or artifacts as part of release work without a separate explicit approval.
- Never report queued, running, cancelled, or partial workflow jobs as successful.
- Keep historical branches immutable.
- Update this file after meaningful implementation or validation changes, recording exact commit SHAs and run IDs.


## Master-based integration branch and draft PR (2026-12-25)

Created `integration/ffmpeg-release` from canonical `master` at `0fa7db8b4130f08a027c62153fe4accf47672f5e`. The reconciliation commit `10867fa05e6cfd3931aed95b729f9d17c91b2a14` has that master SHA as its sole parent and contains the feature-tree integration. This keeps all master-only commits in ancestry while making the PR a single reviewable integration commit rather than presenting the entire divergent feature history as hundreds of PR commits. The complete feature history remains on `ffmpeg-integration` for the later date-versioned snapshot.

Draft PR [#6](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/6) is open against `master` and currently reports mergeable. The master-only removal of `src/vorbisacm/vorbisacm.suo` is preserved; the master version of `ffmpeg/CI-OPERATIONS.md` is also retained rather than overwritten by the feature-side version. No commit has been added to `master`, `archive/master-legacy`, or `directshow-v0.1.0-20261224`.

Push triggers for the release, MFT, DirectShow targeted, FFmpeg Linux runtime, FFmpeg patch-check, FFmpeg Windows package, and FFmpeg FATE workflows were added on the integration branch. Current PR head: `2251689d482ff3a201ba6b051fb030806908357e`. The PR validation matrix is queued: coordinated package pipeline [51675319515](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319515), Linux runtime [51675319462](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319462), patch check [51675319491](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319491), and FATE [51675319440](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51675319440). The coordinated release job includes all three package jobs, FATE, exact ZIP validation, and per-runtime-DLL license attribution. The standalone FATE fetch-step syntax failure has been corrected and the PR FATE workflow now covers bridge changes.

A package-license audit found that the DirectShow filter statically incorporates Microsoft DirectShow BaseClasses code. The release package now includes the upstream MIT license text as `LICENSE-DirectShow-BaseClasses-MIT.txt`, the NOTICE identifies it, and the ZIP validator requires it. The current PR package run validates this updated package boundary. The earlier strict package run [51673120063](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51673120063) predates this final BaseClasses-license addition and is not sufficient evidence for the current PR head. Do not merge PR #6 until the current strict ZIP validator and master-based component matrix succeed.


## Repository continuation audit (2026-12-25, after master integration)

### Branch and PR reconciliation
- PR #6 was merged into canonical `master`; merge commit is `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. This is an observed repository fact; no further master merge or release action is authorized by this work.
- The latest master coordinated release run `51727479305` passed all three package jobs, FFmpeg FATE, and the three-package assembly check; publication was skipped as expected for a non-tag push.
- The separate master FFmpeg Windows package run `51727479233` failed its seek-reference check: the decoded reference was only 1.894 s, insufficient for the 5 s seek. The separate DirectShow targeted run `51727479255` consequently failed because it could not find a successful six-tag fixture artifact from the FFmpeg Windows package workflow. These are distinct workflow outcomes; the coordinated release package gate did pass.
- PRs #8 and #9 are closed unmerged. Their two branches are obsolete after the same full-duration reference correction was applied directly to `ffmpeg-integration`.
- PR #7 (`actions/github-script` 8.0.0 → 9.0.0) remains open against master. Its one-file action-pin change was also applied directly to `ffmpeg-integration`; no master merge was performed.

### Direct fixes committed to the sole active work branch
- `d9ae3cb1c9275eccf8db43d5018a1d84c2eaffe9`: Windows package now decodes the supplied legacy AVI reference up to 15 seconds before 5 s / 9 s seek comparisons. This avoids truncating the comparison baseline at 2 seconds. Runs `51736896227` (Windows package) and `51736896342` (coordinated release) were queued at snapshot time; their outcomes must be checked before marking the fix complete.
- `15b1a046eb21b3bc9cd912337581f34330733f0d`: pinned `actions/github-script` to immutable v9.0.0 commit `3a2844b7e9c422d3c10d287c895573f7108da1b3` in `directshow-targeted.yml`. This is the feature-branch implementation of the existing Dependabot PR #7 change. Its targeted workflow result remains to be verified.

### Branch inventory and disposition
- Keep: `master` (canonical), `ffmpeg-integration` (only active work branch), `ffmpeg-v0.1.0-20261225` (preserved feature snapshot), `archive/master-legacy` and `directshow-v0.1.0-20261224` (historical snapshots).
- User deletion candidates: `fix/ffmpeg-fixture-reference` and `fix/ffmpeg-windows-fixture-reference`. Both correspond to closed, unmerged PRs #9 and #8 respectively; the same correction is now on `ffmpeg-integration`.
- Review before deletion: `integration/ffmpeg-release`. PR #6 has merged and the branch is now only one commit ahead / one behind master by compare metadata, with a small `.github/scripts/ffplay_smoke.py` difference. Preserve or inspect that unique difference before deleting.
- Keep pending: `dependabot/github_actions/actions/github-script-9.0.0` while PR #7 remains open. It is not a disposable fix branch.
- No branch was deleted.

### Active task queue (refreshed 2026-12-25)
1. Finish coordinated validation [51750675674](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51750675674): FFmpeg package staging, clean-PATH smoke, FATE, DirectShow package, and release assembly. Source verification and MFT/CLI package have passed; FFmpeg package and FATE builds are still running.
2. If the source archive staging succeeds, inspect the generated FFmpeg ZIP: corresponding-source archive integrity and contents, exact pinned upstream source plus OVCM patch, configure recipe/log, executable and DLL import closure, manifest inventory, and license text for every bundled runtime DLL. Inspect all three release ZIPs and compare source commit/version/architecture metadata.
3. If the assembly validator or manual inspection exposes gaps, strengthen the validator and packaging workflow, then rerun the coordinated pipeline. Do not close Issue #10 until all package evidence is checked.
4. Complete appropriate LGPL 2.1 compliance/legal review before any public distribution; engineering CI is not a legal opinion.
5. Complete physical Windows speaker/backend, live network-input, and DirectShow capture acceptance using real hardware. Procedure: [WINDOWS-LIVE-PLAYBACK-TEST.md](ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md). Hosted CI dummy audio is not hardware acceptance.
6. Retain the passing six-tag DirectShow graph/A/V evidence from run [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) and Windows package evidence from [51738671143](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51738671143); confirm the coordinated DirectShow package job on 51750675674 separately.
7. Issue #11 malformed/truncated decoder regression coverage is complete and closed.
8. No further branch creation/deletion, PR, merge to master, tag, or release publication without explicit approval. Update this snapshot and issue #2 after each meaningful validation result.

The repository uses `PROJECT-STATUS.md` and issue #2 as its maintained task/handoff system; there is no root `TODO.md` on this branch. Do not create a duplicate task list.


## FFmpeg LGPL package repair update (2026-12-25)

- Coordinated run [51748471198](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51748471198) failed in FFmpeg package staging: GNU tar interpreted the Windows `RUNNER_TEMP` path as an MSYS path incorrectly. The FFmpeg build itself completed; package smoke and artifact upload did not run.
- Commit `b5908b7bd3bedf161036eabd24cd19d6543308e5` changed the source-tree extraction location to a relative MSYS path. Its rerun [51749816009](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51749816009) exposed a second path-conversion issue: tar treated the Windows absolute output archive path as a remote host (`Cannot connect to D`).
- Fixed the output archive argument by converting it with `cygpath -u` in commit `6dd9186b3d7dc2566250ae9a50e46a27a6f44b0f`. This commit should trigger a fresh coordinated run; its result is not yet available.
- Run 51749816009: source verification and MFT/CLI passed; FFmpeg bridge build, pinned source fetch/patch, configure checks, and FFmpeg build passed; FFmpeg package staging failed at source archive creation. FATE remained in progress at last poll. DirectShow was skipped because the FFmpeg package dependency failed.
- Do not treat FATE as passed, do not claim the package ZIP exists, and do not close Issue #10. After the new run, inspect the FFmpeg package staging, clean-PATH smoke, FATE, DirectShow, and release assembly gates, then download and inspect the actual ZIP.


### Additional DirectShow validation (2026-12-25)
- Standalone targeted DirectShow run [51736911843](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51736911843) passed the full generated six-tag graph matrix: 7/7 seek/Stop-Run tests and 6/6 moving-picture A/V synchronization tests. All six Stop/Run comparisons reported 1,024-frame alignment; all A/V tests passed within the 800,000-tick (80 ms) end-delta tolerance.
- This does not replace the current coordinated run's directshow-package job, which builds/tests/packages the release filter after the FFmpeg package artifact is available.
