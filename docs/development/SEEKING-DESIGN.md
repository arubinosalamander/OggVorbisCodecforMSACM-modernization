# Cross-component seeking design

Tags: DES, STS, SCP | Owner: `docs/development/SEEKING-DESIGN.md` | Updated: 2026-12-28

This document describes the shared format constraints and the different seeking contracts of the original ACM driver, DirectShow, and FFmpeg. It is the current design reference; detailed historical diagnostics are preserved in [DevelopmentHistory](history/SEEKING-DESIGN-ARCHIVE-2026-12-26.md).

## Current diagnosis

The reported user-visible behavior is: compressed WAV playback works, WAV seeking does not behave correctly, while AVI playback and seeking work in the user's tested player. Do not generalize that observation to every player or every file.

The six canonical WAVE fixtures preserve the original codec's nominal `WAVEFORMATEX.nAvgBytesPerSec=56,250` value for the 44.1 kHz stereo / 450 kb/s profile. For non-pseudo-CBR tags `0x674f`, `0x6750`, and `0x6751`, the compressed data is only about 166–169 kB while `fact` reports 529,200 PCM samples (12 seconds). The Windows WAVE Parser therefore estimates only about 2.95–3.01 seconds from data size / average byte rate. The plus variants contain padding and their nominal byte clock is close to 12 seconds.

This is a source-container time-to-byte mapping problem before it is a decoder reset problem. A decoder restart cannot make a WAVE Parser seek to the correct byte offset if the parser has estimated the wrong duration.

## Verified boundaries

- **User playback:** the user reports WAV playback works, WAV seeking is problematic, and AVI playback/seeking works in the tested player.
- **DirectShow:** Both requested variants are implemented on `development`: baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll`, with separate CLSIDs and a shared source tree. The earlier targeted two-variant Windows run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086) passed 48/48 playback/decode/seek tests and 12/12 six-tag A/V-sync tests. The integrated PR Windows run [51980237863](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237863) completed with conclusion `cancelled` (not pending); the targeted dual-variant run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086) passed. User's MPC-HC comparison found no playback difference; this remains a provisional manual observation, not proof of universal equivalence. The headless graph tests cover six-tag behavior but do not replace application-level checks. The unchanged non-plus WAV duration/time-to-byte issue is upstream in the Windows WAVE Parser; normalized copies are diagnostics only and do not establish behavior on unchanged canonical WAV files.
- **FFmpeg Linux:** Latest pinned FFmpeg 9.1 PR runtime validation [51934144502](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51934144502) passed. It covers all six tags across WAV/Wave64/AVI decode and seek matrices, same-context repeated seeks, 22.05 kHz mono normal/high-bitrate cases, non-seekable pipes, PCM diagnostics, and the required independent native-Vorbis waveform comparison.
- **FFmpeg AVI seeking:** the Windows FFmpeg 9.1 demuxer has shown inconsistent VBR AVI random access. The package gate validates AVI headers and full decode; DirectShow is the current Windows AVI random-seek authority. Do not infer FFmpeg demuxer behavior from DirectShow results.
- **ACM:** original source inspection confirms the synchronous conversion restart flag is `ACM_STREAMCONVERTF_START`; `ACMDM_STREAM_RESET` is not a synchronous seek fix. The isolated, non-installing x86 workflow passed in [run 51928466787](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928466787): all six tags passed process-local ACM Manager tests at 4 KiB output buffers and DriverProc tests across 4/8/16 KiB output buffers × 1/4/16 KiB compressed input chunks. Baseline and START-variant initial PCM matched, START replay matched, and all outputs were 529,200 frames. This verifies segmented sequential conversion and bounded-output draining, not arbitrary nonzero seeking or WMP's player-specific call sequence.

## Format invariants

- Mode 1 (`0x674f`) stores the original Vorbis setup in-band; a fresh Mode 1 decoder must receive the BOS/header sequence. Separately, the FFmpeg runtime matrix currently uses output-side trimming rather than pre-initialization input-side seeking for both `0x674f` (Mode 1) and `0x676f` (Mode 2+), because the current decoder path cannot initialize reliably after those input seeks. This test boundary does not make the two tags format-equivalent and does not establish arbitrary-time seek support.
- Mode 2 (`0x6750` / `0x6770`) carries header data in WAVEFORMATEX extra data.
- Mode 3 (`0x6751` / `0x6771`) reconstructs the header from the legacy codebook/header configuration.
- Plus modes include a pseudo-CBR padding logical stream. Padding pages are not audio and must not enter Vorbis synthesis.
- Ogg pages and Vorbis packets are not interchangeable. Packets can span pages; page granule positions are sample-position landmarks. A decoder with retained Mode 1 setup may restart at an earlier complete audio page and rebuild overlap history; a newly created Mode 1 decoder cannot initialize from an arbitrary page.
- The original codec's `nAvgBytesPerSec` value is a nominal format parameter. It must not be silently rewritten as the actual VBR payload rate in canonical compatibility fixtures.
- For Mode 3, `nAvgBytesPerSec` also selects the reconstructed Vorbis encoder/setup quality index used to synthesize out-of-band headers. Therefore a duration-normalized Mode-3 WAV copy changes both WAVE Parser byte-clock behavior and decoder header reconstruction; it is not a pure parser-only experiment. Compare its decoded PCM against the canonical source and test unchanged canonical files separately before drawing conclusions.
- AVI stream timing metadata is distinct from the source WAVEFORMATEX codec parameters. See [test-data corpus invariants](../../test-data/README.md).

### Legacy-compatible WAVE profile metadata policy

Legacy-compatible WAVE writers preserve the selected profile's nominal `nAvgBytesPerSec`. This field is not a measured payload-duration clock: the original ACM uses it to select one of 88 VBR profiles, and its Mode 3/3+ decoder uses it to reconstruct the Mode 2/2+ setup. The old ACM does not read the private `OVM3` extension, so that extension cannot substitute for the ordinary WAVEFORMATEX selector.

The RIFF `fact` chunk is separate from the profile selector. Non-PLUS canonical fixtures carry 529,200; the legacy PLUS fixtures carry the historical value 9,792, which is not their actual 12-second duration. Do not normalize those values or infer playback duration from PLUS `fact`. Ogg EOS granules and the source PCM fixture provide the stream-duration evidence.

The earlier proposal to back-patch seekable WAVE files with a duration-corrected `nAvgBytesPerSec` and rely on OVM3 for Mode 3 setup is withdrawn as a legacy-compatible default. MFT output media types, CLI WAVE writers and FFmpeg encoders must retain the selected profile rate through drain/trailer. The MFT host writes `fact` independently; FFmpeg's WAVE muxer must serialize the profile rate supplied by the encoder rather than deriving a replacement from payload size.

This preserves old ACM profile selection but leaves the known Windows WAVE Parser time-to-byte limitation for non-PLUS VBR WAVE files. Duration-normalized temporary copies remain useful only to isolate parser/seek mechanics; they are not compatibility fixtures and can corrupt Mode 3 decoding. Never use them for old-ACM, profile, or PCM-fidelity qualification.

## Legacy ACM codec/header constraints

The preserved RC3 encoder uses an 88-profile table (four sample rates × mono/stereo × eleven quality values) and `vorbis_encode_init_vbr()`. `nAvgBytesPerSec` selects a profile; it is not an ABR target. Mode 1 carries Vorbis headers in-band, Mode 2 carries them in `WAVEFORMATEX` extra data, and Mode 3 reconstructs them from the selected legacy profile. The plus variants add a separate pseudo-CBR padding logical stream.

This distinction directly affects seek recovery: a Mode 3 seek cannot safely change `nAvgBytesPerSec` as if it were only a WAVE Parser duration fix, because the field also selects the reconstructed setup. A decoder reset does not supply missing headers, find a valid Ogg packet boundary, or rebuild Vorbis overlap history. Seeking therefore needs correct container byte mapping, mode-correct setup availability, page/packet synchronization, granule-based sample alignment, and sufficient synthesis preroll. Padding pages must not enter audio synthesis.

The full source-level behavior, the `dump.inl` layout, and the still-pending 88-profile regeneration comparison are recorded in [Legacy ACM codec and WAVE format behavior](LEGACY-ACM-CODEC-FORMAT.md).

## Component contracts

### Original ACM reference

The original driver keeps Ogg/Vorbis state across synchronous conversion calls. Its decoder does not handle `ACM_STREAMCONVERTF_START` and does not provide a robust arbitrary-time compressed seek. The original developer notes recommend decoding to PCM for accurate seeking. The original binary and source remain reference-only; no ACM product installation or release is in scope.

The baseline-versus-START experiment and its exact procedure are documented in [ACM seek experiment](ACM-SEEK-EXPERIMENT.md).

### DirectShow

The DirectShow component now builds two independently registered filters from the same implementation:

- **Baseline** `vorbis_dshow.dll`, CLSID `8c6c71a1-9c7b-4f2a-915d-366a2f704311`: preserves the existing behavior. A true Stop/Run resume retains live synthesis overlap and packet state; a non-resume `NewSegment` resets the existing decoder's Ogg transport and Vorbis synthesis state.
- **ASC_S** `vorbis_dshow_asc_s.dll`, CLSID `6d4a2f91-3b87-4e12-a56c-718e229d40b3`: preserves true Stop/Run resume, but on a non-resume `NewSegment` reconstructs the decoder state according to the legacy header mode. Modes 2/3 destroy the decoder instance and lazily rebuild setup from WAVEFORMATEX on the next input. Mode 1 retains its parsed in-band Vorbis setup and reinitializes Ogg transport/Vorbis synthesis in place after setup has been parsed; a seek before the first BOS/header sequence cannot initialize a new Mode 1 decoder. Both paths consume preroll and trim PCM to the requested segment using granule-derived sample positions.

ASC_S is a DirectShow-side analogue of the restart intent behind `ACM_STREAMCONVERTF_START`. The ACM flag is not passed to DirectShow, and the implementation does not claim exact ACM call-semantic equivalence. A decoder restart alone cannot recover arbitrary Vorbis positions: the upstream splitter must deliver a usable earlier Ogg page, and synthesis preroll is still required.

The targeted Windows workflow registers both CLSIDs simultaneously and runs the valid AVI seek/A/V-sync corpus, six-tag normalized-WAV seek, unchanged-canonical-WAV decode/fidelity, and malformed-header negative matrices against both executables. The 674f AVI fixture is excluded from AVI graph playback because it begins at Ogg page sequence 2 without the in-band Mode 1 BOS/header pages required by the legacy decoder; its six-tag WAVE coverage remains enabled. COM activation smoke tests cover both CLSIDs. The targeted two-variant run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086) passed 48/48 playback/decode/seek tests and 12/12 A/V-sync tests. The later integrated PR run [51980237863](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237863) completed `cancelled`; it is not a passing full-matrix result. The targeted dual-variant run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086) passed. User-reported MPC-HC comparison found no playback difference between variants, but this is provisional and does not establish universal equivalence. The unchanged non-plus WAVE Parser duration issue remains upstream of the decoder and is not fixed by either mode.

Implementation ownership remains in `directshow/`; the cross-component design stays here.

### FFmpeg

FFmpeg uses its own demuxer, codec adapter, timestamp model, and seek APIs. WAV/Wave64 seek tests and AVI full-decode/header checks are separate from DirectShow graph tests. A failure in FFmpeg's AVI demuxer is not evidence of a DirectShow decoder failure, and vice versa.

The upstream FFmpeg source is pinned to 9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`; see [upstream source/cache policy](../../ffmpeg/upstream/README.md).

## Player comparison kit

The manual [WAV seek diagnostic copies workflow](../../.github/workflows/test-data-wav-seek-diagnostics.yml) also runs on changes to its generator. Download the `wav-seek-parser-only-copies` artifact from a successful run. It contains six temporary WAVs plus a README warning, not replacement corpus files or release assets. Only the four-byte `nAvgBytesPerSec` field is changed, using the known 12-second corpus duration and data size; plus-mode fact values are legacy values (9792), not the 529200-sample count of non-plus fixtures. This field also affects decoder setup reconstruction for some modes: normalized 674f and 6751 copies produce corrupted PCM in DirectShow. Do not use these copies for audio-fidelity or general player-compatibility judgments.

For player audio-fidelity checks, use the unchanged canonical WAV files only. The normalized copies are parser-timing diagnostics and can alter decoded audio. In particular, disregard the reported 674f/6751 corruption on those copies as evidence about the canonical files until retested with the originals. For seek timing, record the displayed duration, seek acceptance, and whether audio resumes; identify the decoder path if possible. Keep the originals unchanged. A successful full decode does not establish arbitrary-time ACM decoder restart behavior. The DirectShow graph matrix has been strengthened to compare both normalized-copy and unchanged-canonical WAVE Parser PCM against `test-data/wav/input.wav`; the unchanged-file tests decode without assuming the parser's reported duration is correct. This specifically checks whether normalization changes Mode 3 header reconstruction quality as well as seek mapping. The first DirectShow fidelity run confirmed that the normalized copies are not safe audio-quality references: 674f and 6751 decoded to PCM with RMSE 6295 and correlation -0.0034, while 6750/6770/6771 matched the source; 676f was one frame short. The normalized-copy seek tests are therefore parser/seek-mechanics diagnostics only, not decoder-fidelity tests. The matrix now runs separate decode-only checks on the unchanged canonical WAVs and compares those against the source PCM. The unchanged-canonical-file checks passed in [DirectShow run 51922173111](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51922173111): the first decoded PCM matched the source for all six tags. However, the WAVE Parser delivered only 132,693 frames (~3.01 s) for 674f, and 129,973 frames (~2.95 s) for 6750 and 6751, instead of 529,200 frames (12 s). The plus tags delivered all 529,200 frames. Thus the canonical non-plus WAV audio is valid over the decoded prefix, but the stock WAVE Parser truncates playback because its duration estimate is wrong. The normalized-copy corruption and original-file truncation are two distinct effects.

## Manual player observations (diagnostic WAV copies)

User-reported results for the six normalized diagnostic WAVs (MPC-HC DirectShow / WMP Vorbis.acm):

| Tag | MPC-HC | WMP | Observation |
| --- | --- | --- | --- |
| 674f | NG | OK | Audio corruption in MPC-HC |
| 676f | Partial | OK | Intermittent silence after seek, then recovery |
| 6750 | Partial | OK | Intermittent silence after seek, then recovery |
| 6751 | NG | NG | Audio corruption in both players |
| 6770 | OK | OK | Most stable |
| 6771 | Mostly OK | OK | Occasional brief silence in MPC-HC, quick recovery |

AVI: all files appeared to seek successfully, but the number of attempts was small; this is provisional. WMP recovered promptly in the reported tests, but player behavior and decoder path are confounded. Investigate 6751 as a possible fixture/data issue, and 674f as a playback-path discrepancy. Use 6770 as the first comparison baseline, followed by 6771. These observations are not proof of root cause or of general ACM superiority.

## Sequential decode fidelity diagnostics

The Linux FFmpeg runtime job now reports spectral-content measurements for each full sequential WAV decode. Run [51917732705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51917732705) passed all six tags: the expected tone fractions were 1.000 in both channels and cross-channel fractions were 0.000. This rules out gross tone/channel corruption in that FFmpeg decode path, but the synthetic tone check is not a perceptual or player-compatibility test. The source-comparison metrics were also identical across all six tags, and all six decoded WAV artifacts had the same SHA-256 (`072fe49e614dee63f36f61c1fee86fc416a9bdb5e920c76ae8c7b4777c087cd1`). Thus FFmpeg's six sequential decode outputs are byte-identical for this corpus.

A second, non-gating diagnostic compares each decoded PCM channel with the canonical PCM source, reporting MAE, RMSE, correlation, RMS levels, and frame-count difference. The Linux workflow preserves the six decoded WAVs and report as `ffmpeg-decoded-pcm-diagnostics`. The isolated ACM workflow also reports the original driver's decoded PCM against the same source. These measurements are intended to distinguish a decoder-output defect from a WAVE Parser/player issue; do not infer root cause from one decoder alone.

## Remaining constraints and follow-up

1. **DirectShow two-variant validation:** implementation and the targeted two-variant test matrix are complete. The targeted run passed; the broader coordinated PR run was cancelled. The completed PR #19 promotion is not reopened absent new evidence.
2. **Player-level follow-up:** the user's MPC-HC comparison found no playback difference between baseline and ASC_S. If a specific seek scenario remains in question, reproduce it with unchanged canonical WAV/AVI inputs and record the selected CLSID, duration, seek position, resumed audio, and any silence/corruption. Do not treat normalized diagnostic WAV copies as fidelity references.
3. **Container limitation:** keep the non-plus WAV duration/time-to-byte defect attributed to the upstream Windows WAVE Parser unless new evidence changes that diagnosis. Do not rewrite canonical fixture headers to conceal it.
4. **Integration:** PR #34 has been merged to `master`, and v0.1.2 has been published as a prerelease. This integration step is complete; do not present PR #34 as awaiting a merge decision.
5. **Separate workstreams:** FFmpeg AVI demuxer timestamp repair and optional ACM modernization remain separate workstreams. The next repository-level non-release task is the standalone ACM design described in `PROJECT-STATUS.md`; this seeking document does not authorize implementation.

## References

- [ACM seek experiment](ACM-SEEK-EXPERIMENT.md)
- [Shared test-data invariants](../../test-data/README.md)
- [DirectShow component instructions](../../directshow/README.md)
- [FFmpeg integration](../../ffmpeg/README.md)
- [Ogg/Vorbis framing specification](https://xiph.org/vorbis/doc/framing.html)
- [Microsoft ACM stream reset](https://learn.microsoft.com/en-us/windows/win32/api/msacm/nf-msacm-acmstreamreset)
- [Microsoft ACM stream convert](https://learn.microsoft.com/en-us/windows/win32/api/msacm/nf-msacm-acmstreamconvert)

## Random-access seek PCM oracle tightening (2026-12-31)

The FFmpeg seek comparison helper `ffmpeg/tests/compare_seek.py` compares a post-seek PCM window with the corresponding continuous-decode window, allowing a bounded sample alignment to account for codec preroll at the seek boundary. A result whose best alignment lands exactly on a non-zero configured search-window edge is rejected: it is evidence that the required offset may exceed the tested bound, not a valid in-tolerance match. A zero-second tolerance (or a positive tolerance smaller than half a sample) permits exact sample alignment. Candidate shifts are now scored against every PCM sample; decimated scoring could alias periodic audio and select a false alignment. Seek time, alignment tolerance, and mean-error arguments must be finite and non-negative.

Unit tests in `ffmpeg/tests/test_compare_seek.py` cover exact alignment, a valid interior sample shift, rejection at the search boundary, and exact alignment with a sub-sample tolerance. The FFmpeg Linux runtime workflow runs these tests before its integration matrix. This tightens the test oracle only; it does not change decoder seek behavior or establish arbitrary-time seek correctness. The FFmpeg workflow must still exercise multiple interior targets and the six-tag matrix, and DirectShow graph seek remains a separate container/splitter path. The continuous decode remains the PCM reference; compare sample content after the 100 ms preroll guard and report the best alignment and mean absolute error.
