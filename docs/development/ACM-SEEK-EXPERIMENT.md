# Original ACM baseline and synchronous restart experiment

Tags: EXP, DES, SCP | Owner: `docs/development/ACM-SEEK-EXPERIMENT.md` | Updated: 2026-12-30

This is a reference-only experiment. It does not authorize installing, registering, packaging, or releasing an ACM driver.

## Purpose and scope

This is a non-release investigation of the preserved original ACM driver. It must not change the historical `legacy/vorbis.acm` binary, become a supported product, or add ACM tests to the release qualification matrix.

Three isolated build paths are maintained under `experiments/src/vorbisacm/`:

- **Baseline**: preserved synchronous ACM behavior; `ACM_STREAMCONVERTF_START` remains ignored and the original EOF packet-queue behavior is retained.
- **Stream-start experiment**: opt-in build defines `OVCM_ACM_START_RESET` and reinitializes Ogg/Vorbis state when a conversion call carries `ACM_STREAMCONVERTF_START`.
- **EOF-drain experiment**: opt-in build defines `OVCM_ACM_EOF_DRAIN` and drains packets already queued in `ogg_stream_state` before requesting another page or accepting EOS. It is built into `ReleaseEofDrain/vorbis.acm`; the default baseline output is unchanged.

Use `experiments/src/vorbisacm/experiments/build_seek_variants.ps1` for baseline/START comparison and `build_encoder_oracle.ps1` for baseline/EOF-drain comparison. The process-local encoder oracle is exercised by `.github/workflows/experiments-acm-encoder-oracle.yml`; the START/seek experiment remains manual-only through `.github/workflows/acm-seek-experiment.yml`. The project property `OVCM_ACM_EXPERIMENT=true` disables the historical post-build installation step. All probes use `ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL`; no driver is installed, registered system-wide, or packaged.

## Automated direct-DriverProc result

The isolated x86 workflow passed on [run 51920010332](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51920010332). For all six tags, the baseline and START variant produced identical initial PCM; START replay reproduced the initial PCM exactly, while the baseline produced no replay bytes after EOS. The baseline ACM PCM outputs all reported 12.000 seconds / 529,200 frames and the same source-comparison metrics: left MAE 20.38 / RMSE 25.57 / correlation 0.99999299; right MAE 18.71 / RMSE 23.46 / correlation 0.99999157.

This was a one-call full-input DriverProc test at the time of the run. It demonstrates that the direct ACM decoder can decode the six fixtures in this probe configuration; it does not establish that WMP's ACM manager call pattern or the player's source parser behaves identically. Follow-up [run 51920350020](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51920350020) passed the same six tags with 4,096-byte compressed chunks, START on the first call, and END on the last. Each tag required 41–166 conversion calls; the baseline/START/replay checks passed and all six source-fidelity metrics remained identical. The broader chunk-size sweep passed on [run 51920596967](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51920596967): 1,024 / 4,096 / 16,384-byte input chunks all produced identical PCM SHA-256 hashes for every tag (`352812EB2979B165AD83221A5DE62F12B6A0B77F5D60A8EB8505712957E1F902`). Each output was 529,200 frames and matched the canonical source metrics. This covers input chunk-boundary sensitivity for these three sizes, not small destination buffers or the exact ACM Manager callback pattern.

## ACM Manager API probe and bounded-output result

The x86 `acm_manager_probe.exe` exercises the real Windows ACM Manager path with a process-local function driver: `acmDriverAdd`, `acmDriverOpen`, synchronous `acmStreamOpen`, a prepared `ACMSTREAMHEADER`, repeated `acmStreamConvert`, and orderly cleanup. The prepared source/destination pointers remain stable; partially consumed source bytes are compacted in place. This does not create a system registration or install the driver.

### Original ACM encoder output

Workflow [52735164102](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735164102) built the preserved ACM source and encoded the canonical 44.1 kHz stereo / quality-10 PCM fixture with all six tags. All six outputs contained valid Ogg audio pages, EOS, and final granule position 529,200.

| Tag | Mode | Extra-data header pages | In-band BOS / Vorbis ID |
|---|---|---:|---|
| `0x674f` | Mode 1 | 0 | yes / yes |
| `0x6750` | Mode 2 | 2 | yes / yes |
| `0x6751` | Mode 3 | 0 | yes / yes |
| `0x676f` | Mode 1+ | 0 | yes / yes |
| `0x6770` | Mode 2+ | 2 | yes / yes |
| `0x6771` | Mode 3+ | 0 | yes / yes |

This corrects the earlier assumption that Mode 2 payloads necessarily omit in-band headers: the measured original ACM output has two setup/header pages in WAVE extra data **and** an in-band BOS/Identification sequence in the compressed payload. The actual page/packet layout is preserved in the workflow artifacts. The decoder's mode-specific header preparation and duplicate handling must be evaluated against this observed output, not inferred from the format table alone.

### Reproduced baseline decoder defect

The same workflow compared the unmodified baseline decoder with the opt-in EOF-drain variant through ACM Manager.

- At 4,096-byte source and destination buffers, baseline Mode 1 tag `0x674f` returned 526,912 frames rather than the Ogg final-granule count of 529,200 (2,288 frames short).
- With 137-byte source chunks and a 4,096-byte destination, baseline non-plus tags `0x674f`, `0x6750`, and `0x6751` each returned 526,912 frames. The three plus tags returned 529,200 frames.
- The first attempted PCM-only EOF drain did not correct the defect. Inspection showed that the remaining packets were still queued in `ogg_stream_state`; the callback requested another Ogg page and accepted EOS before draining those queued packets.

### Verified EOF-drain variant

The opt-in `OVCM_ACM_EOF_DRAIN` loop now calls `ogg_stream_packetout()` before requesting another page and before accepting EOS. If a queued packet is available, it performs synthesis and drains the available PCM before advancing. The default baseline branch remains unchanged so the experiment can continue to reproduce original behavior.

The expanded Windows ACM Manager matrix passed in [run 52735164102](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735164102):

- All six original ACM tags were encoded successfully.
- Baseline output was recorded for all six tags at 4,096/4,096 and 137/4,096 source/destination sizes.
- The EOF-drain variant decoded all six tags across eight source/destination combinations: 137/4,096; 1,024/4,096; 4,096/4,096; 16,384/4,096; 4,096/8,192; 4,096/16,384; 4,096/65,536; and 8,192/8,192 bytes.
- Every EOF-drain case returned exactly 529,200 frames / 12.000 seconds. PCM fidelity metrics matched the baseline's full-length decode: left MAE 20.38 / RMSE 25.57 / correlation 0.99999299; right MAE 18.71 / RMSE 23.46 / correlation 0.99999157.

This verifies the specific packet-queue/EOF defect for the tested 44.1 kHz stereo / quality-10 fixture and the eight buffer combinations. It does not establish all 88 profiles, every sample rate/channel combination, malformed-stream behavior, or arbitrary-time seeking. Do not modify the preserved historical binary, install/register the driver, or move this ACM experiment into product release qualification.

### Historical binary cross-check

The process-local probe exercised the checked-in historical `legacy/vorbis.acm` binary directly in [run 52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990). For all six tags, the historical binary matched the source-built baseline's observed in-band BOS/header layout, Mode 2/2+ extra-page count, and EOS granule 529,200. Its small-chunk decoder results also matched: at 137/4,096, non-plus Mode 1/2/3 returned 526,912 frames and plus modes returned 529,200; at 4,096/4,096, Mode 1 non-plus returned 526,912 while the other five returned full duration. This validates the source-built baseline against the historical binary for these cases, not complete binary/source equivalence.

### Encoder mode-tag dispatch control

The source inspection explains why the historical encoder emits the same in-band header sequence for all six tags. In the normal encode direction, `dmStreamOpen` passes PCM as `pwfxSrc` and the selected Vorbis WAVE format as `pwfxDst`. The baseline `COggVorbisEncode::Create()` tests `pwfxSrc->wFormatTag` when setting `ENCODE_FLAGS_MODE1/2/3`. Since the source format is PCM, the Mode 2/3 flags are not set; the `ConvertCallback` branch that discards in-band headers is therefore not reached. The Mode 2/2+ header pages are still present in WAVEFORMATEX extra data, so the original binary emits both copies.

The opt-in `OVCM_ACM_ENCODER_MODE_TAG_FROM_DST` control variant reads the mode tag from `pwfxDst`. This exercises the dormant intended branch: Mode 1/1+ retain in-band headers; Mode 2/2+ use the two extra-data header pages without in-band BOS/Identification; Mode 3/3+ use the profile-reconstructed setup without in-band BOS/Identification. Windows run [52736547762](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52736547762) verified all six layouts and decoded all six resulting streams across the same eight buffer pairs (48 exact-frame checks; 529,200 frames each).

**Disposition: diagnostic only / not adopted.** The corrected-tag variant is internally consistent and decodes successfully, but it does not match the checked-in historical `legacy/vorbis.acm` binary, which was directly tested and emits in-band headers for all six tags. The root product must preserve the historical observable layout, not activate this counterfactual branch. The variant remains useful to distinguish the intended Mode 2/3 optimization from the actual legacy behavior.


## Important API constraint

The original driver explicitly rejects `ACM_STREAMOPENF_ASYNC` in `dmStreamOpen`. It is therefore a synchronous-only codec.

Microsoft documents that `acmStreamReset` is needed only for asynchronous ACM streams. Calling it for a synchronous stream succeeds but performs no action. In asynchronous mode, reset stops outstanding conversions and returns pending buffers; it is not a time-seek operation and does not promise to rewind a compressed bitstream.

Consequently, merely adding an `ACMDM_STREAM_RESET` handler to this synchronous driver is not a credible fix for the reported WAV seek problem. The handler would not be called by the normal synchronous `acmStreamReset` path.

For synchronous streams, the relevant mechanism is `ACM_STREAMCONVERTF_START`, passed in `ACMDRVSTREAMHEADER.fdwConvert`. Microsoft defines it as the start of a conversion sequence, where the driver reinitializes its stream instance data. The original `COggVorbisDecode::ConvertCallback` checks `ACM_STREAMCONVERTF_END` but ignores `ACM_STREAMCONVERTF_START`. This is the behavior tested by the new opt-in variant. It can restart decoding from the beginning of the compressed stream; it does not by itself provide arbitrary-time seeking, missing Mode 1 headers, or Vorbis overlap preroll.

References:

- [Microsoft: acmStreamReset](https://learn.microsoft.com/en-us/windows/win32/api/msacm/nf-msacm-acmstreamreset)
- [Microsoft: acmStreamConvert and ACM_STREAMCONVERTF_START](https://learn.microsoft.com/en-us/windows/win32/api/msacm/nf-msacm-acmstreamconvert)
- [Microsoft: Driver messages](https://learn.microsoft.com/en-us/windows/win32/multimedia/driver-messages)
- [Microsoft: ACM API overview](https://learn.microsoft.com/en-us/windows/win32/api/msacm/)

## WAVE duration metadata finding

The canonical WAVE fixtures expose a separate and more direct seek problem than decoder reset:

- All six files declare `nAvgBytesPerSec=56,250` (the legacy 44.1 kHz stereo table's nominal 450 kb/s value).
- For non-pseudo-CBR tags `0x674f`, `0x6750`, and `0x6751`, the compressed data chunks are only 169,250 / 165,781 / 165,781 bytes. The `fact` chunk reports 529,200 samples at 44.1 kHz (12 seconds), but data-size divided by `nAvgBytesPerSec` yields only 3.009 / 2.947 / 2.947 seconds.
- For pseudo-CBR tags `0x676f`, `0x6770`, and `0x6771`, the data chunks are about 675–679 kB; divided by the same 56,250-byte/s field they yield about 12 seconds. Their padding stream makes the nominal byte clock much closer to the actual stream byte rate.
- The Windows DirectShow WAVE Parser test logs report exactly those short 2.95–3.01 second durations for the first three files, while the plus variants report about 12 seconds. This is consistent with the parser deriving duration and seek byte offsets from `nAvgBytesPerSec` rather than the non-plus files' `fact` sample count.

The nominal rate comes from the original ACM's format table. It is not the actual average byte rate of these non-plus VBR payloads. Therefore the source parser can seek to a byte offset several times too far into the file or clamp a seek beyond its estimated duration. An Ogg/Vorbis decoder reset cannot correct a wrong upstream byte-to-time mapping.

Follow-up testing confirmed the parser-duration issue on the unchanged canonical files: DirectShow's stock WAVE Parser reports about 3 seconds for non-plus tags 674f/6750/6751, while plus tags reach 12 seconds. Temporary copies with adjusted `nAvgBytesPerSec` were tested only as parser/seek-mechanics diagnostics. They are not safe audio-fidelity fixtures: changing this field also changes decoder setup reconstruction, and the normalized-copy PCM comparison was severely wrong for 674f/6751, near-reference for some other tags, and one frame short for 676f. Keep the canonical files unchanged and use `wav-seek-parser-only-copies` only to investigate parser duration/seek offsets; never use those copies to judge decoder fidelity. The remaining player-level task is to capture actual parser byte offsets and ACM conversion flags for seeks against the canonical original WAV/AVI files.

## Confirmed baseline behavior

- `dmStreamOpen` rejects asynchronous streams and accepts only conversions with identical sample rate, channel count, and bit depth on source and destination.
- `dmStreamConvert` dispatches to a long-lived `COggVorbisDecode` instance. The decoder retains Ogg sync/page/packet state and Vorbis DSP/block overlap across conversion calls.
- `ACMDM_STREAM_RESET` falls through the base driver's default handler and returns `MMSYSERR_NOTSUPPORTED`.
- The decode callback handles `ACM_STREAMCONVERTF_END` to mark end-of-input, but the original baseline does not implement `ACM_STREAMCONVERTF_START`. The experimental variant now calls `Create()` on START to clear Ogg/Vorbis state and re-enter header preparation.
- The original baseline also has a bounded-output EOF defect: small ACM Manager source/destination buffers can leave packets queued in `ogg_stream_state` when the callback accepts EOS. The opt-in EOF-drain variant fixes this by draining the packet queue before pageout/EOS; the default baseline deliberately retains the observed behavior for comparison.
- All six modes carry in-band Vorbis headers. Mode 2 also stores duplicate header pages in WAVEFORMATEX extra data; Mode 3 reconstructs out-of-band setup from the profile table. A nonzero seek cannot assume that Mode 1 headers will be present at the new file position.
- Vorbis overlap state means an arbitrary Ogg page boundary is not automatically a valid decode restart point. A real random-access implementation needs an appropriate earlier page/preroll strategy and must trim PCM to the requested sample position.

## Other confirmed differences from the original ACM driver

| Area | Original `vorbis.acm` source | Modern components |
|---|---|---|
| Stream model | ACM stream instance; explicitly rejects `ACM_STREAMOPENF_ASYNC`. | MFT and DirectShow have their own flush/segment lifecycle; FFmpeg uses packet timestamps and demuxer seek. |
| Restart signal | `COggVorbisDecode::ConvertCallback` handles END but ignores `ACM_STREAMCONVERTF_START`. | MFT handles `MFT_MESSAGE_COMMAND_FLUSH` and end-stream reset. DirectShow distinguishes seek `NewSegment` from Stop/Run resume and calls `reset_for_seek` with preroll rules. |
| Reset message | Base ACM driver returns `MMSYSERR_NOTSUPPORTED` for `ACMDM_STREAM_RESET`; that message is not the synchronous seek mechanism. | Reset is implemented at each modern transport boundary, not through ACM driver messages. |
| Seek/time mapping | ACM has no media timeline in the codec callback. The player/container parser chooses the source byte offset; the codec receives a new conversion sequence. | DirectShow uses `IMediaSeeking` / `NewSegment`; MFT uses sample times and discontinuity messages; FFmpeg uses packet PTS/DTS and demuxer seek. |
| VBR WAVE header | Legacy format metadata advertises the nominal 56,250 bytes/sec profile. On the non-plus fixtures this makes the WAVE Parser estimate about three seconds despite a 12-second `fact` duration. | The modern decoders do not rewrite input WAVE headers. DirectShow tests isolate this parser issue using temporary duration-normalized copies; the canonical files stay unchanged. |
| Random access state | No explicit restart/preroll path in the original ACM decoder callback. | Modern DirectShow/MFT decoder paths have explicit Ogg/Vorbis transport and synthesis reset logic, including optional preroll. |

The six legacy tags and Modes 1/2/3 remain the compatibility target. The DirectShow matrix currently passes all six AVI graph-seek tests and all six normalized-WAVE graph-seek tests. That does not establish that every original ACM player sends START correctly, nor that a nonzero seek can restart Mode 1 without re-supplying in-band headers and Vorbis preroll.

Not yet established by this source-level comparison: bit-exact differences between the historical binary and the modern decoder for every malformed/truncated packet case, the exact ACM flag sequence used by the user's player, and whether that player seeks by `nAvgBytesPerSec`, `fact`, or a private index. Those require the instrumented ACM probe and an actual-player trace; do not infer them from DirectShow or FFmpeg tests.

## Comparison protocol

Do not compare only whether a reset call returns success. Record the exact stream-open flags, ACM calls, driver messages, source file offsets, and decoded PCM.

1. **Sequential baseline**: decode each of the six canonical compressed WAVE files without seeking; record consumed source bytes, produced PCM bytes, and a SHA-256 of the PCM.
2. **Synchronous reset control**: open with the existing synchronous flags, call `acmStreamReset`, then continue conversion. Confirm the documented no-op behavior and compare the PCM with the sequential baseline.
3. **Synchronous stream restart comparison**: decode to EOS, rewind the source file to byte zero, then begin a new conversion sequence. Send `ACM_STREAMCONVERTF_START` on the first conversion only in the experimental variant. Compare the replayed PCM hash with the original sequential decode.
4. **Actual random seek**: reproduce the affected application's exact file seek and ACM call sequence. Test positions at 1, 5, and 9 seconds where the fixture duration permits. Compare the output against the matching interval in sequential PCM. Run both original and duration-normalized WAVE headers to separate parser byte-offset errors from decoder state.
5. Repeat across tags `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`, including plus/pseudo-CBR variants. Record Mode 1/2/3 separately. Do not treat `ACMDM_STREAM_RESET` as a synchronous seek test; asynchronous ACM support would require its own opt-in design and buffer-lifecycle tests.

## Other differences from the original ACM

- The modernization products are separate interfaces: MFT/CLI, DirectShow, and FFmpeg integration. They do not register as or replace the legacy ACM driver.
- The legacy driver is a synchronous ACM codec and performs no sample-rate/channel/bit-depth conversion. The modern CLI/MFT has its own format contract; see `mf-transform/README.md`.
- DirectShow implements an explicit `IMediaSeeking`/`NewSegment` recovery path with Ogg resynchronization, Vorbis synthesis preroll, granule-position PCM mapping, and discontinuity signaling. This behavior does not exist in the original ACM decoder.
- FFmpeg's adapter uses FFmpeg's demuxer/decoder seek model and persistent-context regression tests; it is not an ACM stream wrapper.
- The legacy implementation includes the original ACM format enumeration, encoder, driver UI/installer integration, and Mode 1/2/3 format handling. The modern deliverables do not reproduce the ACM registration/UI surface.
- Both code lines use the repository's RC3-era Ogg/Vorbis codec sources; do not assume a newer libVorbis bitstream implementation without checking the exact vendored source revision.

## Confirmed differences from the original driver

| Area | Original `vorbis.acm` | Modern components |
|---|---|---|
| Host interface | Windows ACM driver contract: driver messages, stream instances, format enumeration, and ACM registration/installation. | Separate MFT/CLI, DirectShow filter, and FFmpeg codec integration. None registers as an ACM replacement. |
| Stream lifetime | One synchronous `COggVorbisDecode` instance retains Ogg/Vorbis state across conversion calls until stream close. | Each component owns decoder state under its own host API. DirectShow adds explicit segment/seek lifecycle handling; FFmpeg follows FFmpeg demuxer/codec lifecycle. |
| Synchronous restart | Original `ConvertCallback` handles END but ignores `ACM_STREAMCONVERTF_START`. | The optional ACM experiment reinitializes the legacy decoder on START. Modern DirectShow/FFmpeg seek behavior is implemented independently, not by ACM messages. |
| Asynchronous operation | `ACM_STREAMOPENF_ASYNC` is explicitly rejected by the original driver. | No asynchronous ACM interface is exposed. Component streaming/flush semantics are those of each host API. |
| Arbitrary seek | Original developer notes warn that exact compressed streaming seek is unreliable and recommend decoding to PCM first. | DirectShow implements `IMediaSeeking` / `NewSegment`, Ogg resynchronization, Vorbis overlap preroll and granule-based PCM mapping. FFmpeg uses its demuxer seek model. These are not capabilities of the original ACM driver. |
| Header acquisition | All six tags retain in-band BOS/header pages. Mode 2 also duplicates two header pages in WAVEFORMATEX extra data; Mode 3 reconstructs the same setup from the legacy profile for out-of-band initialization/seek. | The shared decoder preserves the six mode rules. The modern format helper can preinstall Mode-1 headers as well, allowing a demuxer seek to begin on an audio page before in-band BOS/header pages arrive; duplicate in-band headers are recognized. |
| Error recovery | The original loop skips Vorbis packet holes and maintains sequential state; it does not implement the modern seek/resynchronization machinery. | The shared decoder scans for later valid Ogg capture patterns, handles arbitrary audio serial numbers, ignores non-audio logical streams, and has explicit stale-page/seek recovery paths. |
| Buffer-size estimation | `dmStreamSize` estimates source/destination lengths from average bytes-per-second and applies a 2x / 0.5x heuristic for bitrate variation. This is a buffer-sizing estimate, not an accurate VBR duration or seek map. | Each host adapter owns its buffering and drain rules; decoded PCM positions are taken from Vorbis granule/sample state where timestamps are required. |\n| Format conversion | The original ACM stream-open path requires compatible source/destination PCM rate, channels and bit depth; it is not a general resampler. | The MFT/CLI and FFmpeg adapters expose their own format negotiation and supported PCM input contracts. They do not inherit the ACM registration or UI surface. |
| User-facing integration | ACM format lists, codec configuration UI, driver installation and system-wide registration are part of the original product. | Modern deliverables are installed/used independently. The original ACM binary/source remain reference material only. |

### Implications for the WAV seek investigation

The original driver does not contain a hidden arbitrary-seek algorithm that the modern decoder has to reproduce. Its expected model is sequential conversion. Its `acmStreamSize` implementation is a heuristic for buffer sizing and must not be interpreted as a reliable time-to-byte index or exact decoded-size oracle. The opt-in START variant tests only whether a new conversion sequence can restart decoding after the caller has rewound to byte zero. It does not solve:

- the WAVE Parser's incorrect duration/time-to-byte estimate for the unchanged non-plus VBR headers;
- arbitrary nonzero byte/time seeking into a compressed Ogg/Vorbis stream;
- Mode-1 header absence when a seek begins after the in-band headers;
- Vorbis overlap/preroll and sample trimming at the requested target.

Therefore compare three distinct things: source parser positioning, decoder-state restart, and arbitrary-time seek/preroll. A successful START replay proves only the second.

## Current status

- The original ACM source baseline and opt-in `ACM_STREAMCONVERTF_START` variant are separate build targets. A 32-bit `DriverProc` probe exercises synchronous open/convert/close messages without registering the DLL with the system ACM manager.
- The six-tag sequential and chunk-boundary checks passed in runs 51920010332, 51920350020, and 51920596967. The 1,024 / 4,096 / 16,384-byte source-chunk sweep produced identical PCM hashes across chunk sizes.
- The bounded-output regression is verified by run [51928466787](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928466787): the direct-DriverProc matrix passed all 54 tag/source-chunk/destination-size combinations, and the process-local ACM Manager harness passed all 18 tag/source-chunk combinations. All outputs were 529,200 frames and START replay matched initial PCM.
- The latest PR-head rerun [51945544885](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51945544885) passed the same 54 DriverProc and 18 ACM Manager cases. Its preserved artifact confirms identical baseline/START initial PCM hashes across all six tags and tested chunk/destination sizes; the START replay is identical to the first decode, while baseline replay after EOS produces zero bytes. Both harnesses reopen their input at byte zero for the second pass. This is a decoder restart-after-rewind control, not a nonzero-time seek test and not evidence of WMP's actual call sequence.
- The ACM Manager harness preserves stable prepared source/destination pointers and reuses one prepared ACMSTREAMHEADER, while the direct-DriverProc harness continues to isolate driver-level behavior. Neither installs or registers the driver.
- Latest current-head PR run [51967405352](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967405352) passed again. Its `acm-seek-experiment-variants` artifact was downloaded and independently inspected: `probe-results.txt` contains all 54 DriverProc cases and `manager-probe-results.txt` all 18 ACM Manager cases; every case reports 12.000 seconds / 529,200 frames. All 72 preserved WAV outputs have the same SHA-256 (`cabcdad2eea3faacb4f4ccff8ab0ebfeba1f019f7abcf6a38358f1ee501d7f91`), across all six tags, three source chunk sizes, and the tested destination sizes. This confirms deterministic sequential output across the tested buffer partitions; it still does not test a nonzero source offset, seek preroll, or the WMP call sequence. Artifact: `acm-seek-experiment-variants.zip` (GitHub artifact 17919249389).
- `ACMDM_STREAM_RESET` is not a synchronous restart mechanism. The legacy HMC dispatcher does not implement a decoder-state reset handler.
- The user's nonzero WAV seek failure is not yet reproduced through a controlled ACM Manager/player trace. The WAVE Parser's short duration estimate for canonical non-plus files is an independent upstream cause that must be kept separate from decoder restart behavior.
- Next validation: reproduce nonzero seeks in the affected players using the unchanged canonical WAV/AVI fixtures and capture source-parser byte offsets plus the ACM START/END and buffer sequence. Keep parser-duration diagnosis separate from decoder restart and Vorbis preroll. Do not install or register the driver as part of CI experiments.
- Keep this work outside release qualification and do not change the preserved original binary.

## Truncated-stream EOF regression

The EOF-drain decoder was tested against valid RIFF/WAVE files whose Ogg payload is cut immediately before the first audio page whose granule position reaches 80% of the complete stream's final granule. The expanded Windows oracle [52766704675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52766704675) passed for all 88 profiles × six WAVE tags at 137/4,096-byte source/destination buffers, plus profile 32 × six tags at 4,096/4,096. This is 534 truncated-stream decodes. Every case returned non-empty partial PCM, completed without decoder failure, and produced no PCM on a subsequent no-restart conversion. The PCM comparison is diagnostic against the deterministic one-second fixture for each profile; truncated outputs are expected to have fewer frames. This closes the all-profile coverage gap for this specific 80%-granule truncation procedure, not for every possible cut boundary. Corrupt-page/Ogg CRC recovery and arbitrary-time seeking remain untested.
