Original cross-component seek design and accumulated diagnostics. The current design and tested boundaries are maintained in docs/development/SEEKING-DESIGN.md. Preserve this copy for historical detail; do not use stale statements as current status.

---

# DirectShow seeking and legacy ACM behavior

## Findings from the original vorbis.acm source

The repository's original implementation is available under `src/vorbisacm/`. The relevant decoder is `decode.cpp` / `decode.h`; the ACM driver dispatch is in `codec.cpp`.

### Stream lifetime

- `dmStreamOpen` creates one `COggVorbisDecode` instance and calls `Create`.
- `Create` selects Mode 1/2/3 and pseudo-CBR flags, but does not decode or seek.
- The first `ACMDM_STREAM_CONVERT` enters `PrepareHeader`. Mode 1 reads the three Vorbis headers from the data stream; Mode 2 obtains them from `WAVEFORMATEX` extra data; Mode 3 reconstructs the Mode 2 header using the driver's built-in header/codebook table.
- After header preparation, the instance retains `ogg_sync_state`, `ogg_stream_state`, `vorbis_dsp_state`, and `vorbis_block` across conversion calls.
- `dmStreamClose` destroys the decoder instance. There is no seek-specific decoder reset path in `COggVorbisDecode`.

### Decode loop

The original decoder:
1. Copies input bytes into `ogg_sync_state` in 4 KiB chunks, retaining partial bytes across ACM calls.
2. Calls `ogg_sync_pageout` to find complete pages.
3. Feeds pages to the logical Ogg stream with `ogg_stream_pagein`.
4. Drains packets with `ogg_stream_packetout`; packet holes (`result < 0`) are skipped rather than treated as fatal.
5. Calls `vorbis_synthesis`, `vorbis_synthesis_blockin`, `vorbis_synthesis_pcmout`, and `vorbis_synthesis_read`.
6. Tracks source and destination offsets separately so partial input and partial PCM output can be carried to the next ACM call.

The original encoder explicitly uses Ogg serial number 0 for audio and -1 for pseudo-CBR padding. Ogg itself does not require audio streams to use serial 0. The original ACM initializes its logical stream from the first audio page's serial number. The current decoder likewise binds to the first non-padding serial and ignores pages from other logical streams. The regression suite now includes a Mode 3 stream using a nonzero audio serial.

### What the original implementation does not promise

The original developer note (`developer.txt`) explicitly warns that:
- Vorbis is VBR, so `acmStreamSize` cannot predict exact decoded size.
- Some applications discard unconsumed input or treat a conversion producing zero output as end-of-stream.
- Exact streaming seek is not supported/reliable; for accurate seeking it recommends decoding the entire stream to PCM first.
- The original decoder does not implement a seek restart. The ACM stream instance is stateful from header parsing until close; `ACM_STREAMCONVERTF_START` is not handled in the decoder callback. It also tolerates repeated header pages in the data stream by ignoring packets that `vorbis_synthesis` rejects.

This is important: the legacy ACM driver was not evidence that byte-accurate compressed seeking worked. Its normal operating model is sequential conversion with retained decoder state.

## Relevant format and container rules

- Mode 1 stores the complete Ogg bitstream in the WAVE data chunk; its first data bytes contain the Vorbis headers.
- Mode 2 stores the Vorbis headers in the WAVE format extension and leaves the Ogg audio pages in the data chunk.
- Mode 3 omits the headers from the file and reconstructs them from the driver's built-in table. Mode 3 therefore depends on a matching header/codebook set.
- The plus variants multiplex a separate pseudo-CBR padding logical stream. Padding pages are not audio and must be ignored by the Vorbis decoder.
- Ogg pages are not equivalent to Vorbis packets. A packet may span pages; a page can begin with a continuation fragment. Page sequence numbers detect missing pages. A page granule position is the PCM sample position at the end of the last completed packet on that page; it is -1 when no packet completes there.
- Vorbis synthesis uses overlap-add state. A decoder that begins at an arbitrary page cannot simply pretend that it has decoded from the beginning. The packet sequence offset and granule position must also be coherent.

## Defects identified in the experimental DirectShow implementation

1. **An empty decode result must not be treated as end-of-stream.** In Microsoft BaseClasses, `S_FALSE` returned by `Transform` is a private convention: `CTransformFilter::Receive` drops that output sample, raises one quality-change event, and returns `S_OK` upstream. It does not stop upstream delivery. Returning a zero-length sample with `S_OK` would instead send an empty sample downstream. The filter retains the `S_FALSE` drop behavior and preserves the pending discontinuity until actual PCM is emitted.
2. **Resetting Ogg state also resets packet numbering.** The fixed headers for Modes 2/3 have already been parsed into `vorbis_info`; they are not replayed through the newly reset Ogg stream. libvorbis computes the audio-block sequence from Ogg packet number minus three. After an Ogg reset, the decoder must restore `stream.packetno = 3`; otherwise the first audio packet is assigned the wrong Vorbis sequence number and the initial granule-position correction is applied at the wrong packet. This is now corrected.
3. **Compressed input timestamps are not PCM timestamps.** A compressed sample may contain a variable number of packets and may produce no PCM at all. PCM timestamps must be based on decoded sample positions, not on the byte length or timestamps of compressed chunks.
4. **An arbitrary byte seek may land inside a page or a continued packet.** The parser must resynchronize to a later intact page, discard the incomplete packet, and continue. A packet hole is recoverable and must not destroy the entire filter instance.
5. **A decoder reset alone does not guarantee valid Vorbis synthesis after a seek.** The decoder now treats the first complete audio page after a random seek as synthesis preroll: it decodes the page, consumes and discards its PCM, but retains the resulting overlap history for subsequent pages. Normal playback and seeks to time zero do not discard this page. PCM output still waits for a valid page granule-position landmark and uses `vd.granulepos - available_samples` for its first sample index.
6. **Mode 2/3 AVI data may repeat the Vorbis headers.** The supplied AVI's audio `strf` is tag `0x6771` with `cbSize=8`, while the first two Ogg pages in the audio data are the identification and comment/setup header pages. The WAVEFORMATEX extension reconstructs those headers out-of-band as well. The legacy decoder ignored the repeated header packets when synthesis rejected them; the new decoder explicitly recognizes and skips them, restoring the audio packet number to 3 before synthesis.

## Intended DirectShow design

The DirectShow filter must treat these as separate layers:

- **Format configuration:** parse the WAVE tag and build/install the correct fixed Vorbis headers once per media type.
- **Ogg transport:** synchronize arbitrary input byte chunks, select the audio logical stream, discard padding pages, and recover from page gaps/continued packets.
- **Vorbis synthesis:** preserve state during ordinary streaming and Stop/Run; on a seek reset packet/synthesis state while retaining parsed codec setup, then decode and discard one complete page as overlap preroll.
- **PCM output:** emit only complete interleaved PCM frames. Empty decode output must not stop upstream streaming.
- **Timeline:** map decoded PCM sample positions to DirectShow reference time. The stream's granule positions are the authoritative sample-position landmarks; `nAvgBytesPerSec` and compressed sample boundaries are not accurate for VBR.

### DirectShow segment clock

Microsoft documents that a new DirectShow segment resets stream time; samples delivered after the segment start are timestamped relative to that segment. The segment's `tStart` is the source-media position, not a timestamp to add blindly to every output sample. The filter therefore keeps a stream-to-media-time origin, maps the absolute Vorbis PCM sample index to media time, subtracts the current segment start, and applies the segment rate. When a source seek lands on an earlier Ogg page, PCM before the requested segment boundary is discarded using the granule-derived sample index.

Reference: https://learn.microsoft.com/en-us/windows/win32/directshow/new-segments

### Seek recovery strategy

1. On `NewSegment` / input discontinuity, stop carrying partial bytes and packet fragments from the old segment. `BeginFlush` alone is only a transport barrier; it must not discard the parsed codec setup.
2. Retain the already parsed Vorbis identification/comment/setup data when the media type is unchanged. This is essential for Mode 1, whose headers are in-band and may not be present after a seek.
3. Reset Ogg page/packet tracking and Vorbis synthesis state. Restore the three-header packet-number offset when the headers were supplied out-of-band. The reset is also allowed after EOS so a loop to a new segment can reuse parsed headers.
4. Scan to the next valid audio page. Ignore padding logical streams and discard any packet hole caused by a page continuation or sequence gap.
5. For a nonzero seek, decode the first complete page with a valid granule position as synthesis preroll. Consume its PCM without delivering it, but keep the Vorbis overlap history. Do not apply this discard at initial playback or when seeking to time zero.
6. Use subsequent completed-page granule positions to establish the absolute decoded PCM sample position. A page with granule position -1 is not a timing landmark.
7. Convert PCM sample positions to 100 ns DirectShow timestamps using the sample rate. Preserve the stream-to-graph time offset established by the initial segment; do not estimate time from compressed byte offsets.
8. Emit a discontinuity on the first non-empty PCM output after the seek. Do not clear that marker merely because one or more input samples produced no PCM.
9. Preserve the decoder across `StopStreaming` / `StartStreaming`: DirectShow Stop is not a seek and does not itself rewind the source. Reset only when a new segment or input discontinuity establishes a new source position.

### Remaining work before calling seeking fixed

- Verify that one complete page of preroll is sufficient for the Ogg page layouts emitted by AVI Splitter and by other muxers. If the first post-seek page contains no complete packet or too little synthesis history, preroll must continue across additional pages.
- Expand tests to cover a continued packet at the seek boundary, a missing page, pseudo-CBR padding interleaving, and timestamp monotonicity/absolute sample alignment. The round-trip test now checks contiguous absolute PCM positions during normal playback and recovery after starting partway through a physical Ogg page.
- The DirectShow graph regression covers a nonzero seek while the graph is running: it checks the graph's current media position, the first post-seek PCM discontinuity marker, and PCM correspondence with uninterrupted playback. It also verifies Stop→Run source-position retention and PCM realignment within one 1024-sample Vorbis block. The supplied legacy fixture and all six FFmpeg-generated tags (`0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, `0x6771`) pass the graph matrix. The six-tag AVI segment-stop path is diagnostic rather than a hard pass/fail assertion: AVI Splitter derives compressed VBR audio timestamps from byte count and `nAvgBytesPerSec`, so a requested five-second segment can deliver less than five seconds of decoded PCM even though full playback and nonzero seeking work. The graph regression continues to assert actual PCM delivery, loop-to-zero identity, active-seek PCM correspondence, discontinuity signaling, and Stop/Run alignment. Exact VBR segment-stop duration is not treated as a reliable AVI compatibility requirement. The earlier segment-stop failure was traced to FFmpeg's generic RIFF/WAVE writer changing OVCM's variable-size `nBlockAlign=0` to 4, causing AVI Splitter timestamps to be derived from compressed byte count. The FFmpeg patcher now preserves `nBlockAlign=0`, and the six-tag segment-stop regression verifies the correction. Truncated final chunks remain covered separately by the shared decoder and bridge tests.

## WAVE Parser seek diagnostics — 2026-12-26

The first DirectShow WAVE Parser matrix did not pass. The decoder builds and connects to all six WAVE outputs, but all six graph tests failed at runtime. The six AVI graph tests in the same run passed.

The WAV failures revealed a source-container timing mismatch:

| Tag | WAVE data bytes | WAVEFORMATEX avg bytes/sec | Byte-clock duration | `fact` duration |
|---|---:|---:|---:|---:|
| 0x674f | 169,250 | 56,250 | 3.009 s | 12.000 s |
| 0x6750 | 165,781 | 56,250 | 2.947 s | 12.000 s |
| 0x6751 | 165,781 | 56,250 | 2.947 s | 12.000 s |
| 0x676f | 678,514 | 56,250 | 12.062 s | not reliable in this fixture |
| 0x6770 | 675,017 | 56,250 | 12.000 s | not reliable in this fixture |
| 0x6771 | 675,017 | 56,250 | 12.000 s | not reliable in this fixture |

The 56,250-byte/s field is the original ACM format table's nominal 450 kb/s setting for 44.1 kHz stereo. For non-pseudo-CBR VBR files, it is roughly four times the actual average payload rate. The Windows WAVE Parser reports the resulting 2.95–3.01 second duration, despite the first three files' `fact` chunk indicating 529,200 samples / 12 seconds. This explains why time-based WAVE seeking can map to an incorrect compressed byte offset or be clamped to an incorrect duration. The pseudo-CBR plus variants contain padding pages and their payload byte clock is close to the nominal rate.

This is an upstream parser/container issue, not evidence that the DirectShow decoder's `NewSegment` reset is wrong. A decoder reset cannot repair a source filter that seeks to the wrong byte offset.

Follow-up validation: run [51901488226](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51901488226) passed all 6 AVI graph-seek tests, all 6 WAVE Parser graph-seek tests on the temporary normalized copies, and all 6 AVI A/V sync tests. The normalized WAVE Parser durations were 11.9999–12.0001 seconds. Both stopped and active seeks matched the uninterrupted PCM baseline within 4,096 frames (about 92.9 ms); the largest observed displacement was 3,308 frames (about 75.0 ms).

This proves the decoder's WAVE Parser graph seek path works when the source byte-rate metadata is duration-consistent. It does not prove that the original non-plus canonical WAVE headers seek correctly. Those original files remain intentionally unchanged and still produce the 2.95–3.01 second WAVE Parser duration. A user file with the same nominal-rate mismatch needs a container/header correction or a source parser that uses reliable duration metadata.

Next: keep the canonical corpus unchanged; create temporary WAVE copies with `nAvgBytesPerSec` recalculated from data size and a trustworthy duration source, then run the same WAVE Parser graph matrix against both original and normalized copies. The first three files' `fact` sample count is usable for this comparison; the plus variants' `fact` count is not reliable in this corpus. Also separate WAVE-specific seek assertions from AVI Splitter Stop/Run and segment-stop assertions. No WAV graph seek pass is claimed yet.
## Stop/Run and decoder lifetime

`CTransformFilter::Stop` deactivates the pins and invokes `StopStreaming`; it does not itself seek the upstream source back to zero. The filter therefore retains its decoder and PCM clock in `StopStreaming` / `StartStreaming`. A stop followed by Run at the current source position must continue with the same Ogg packet sequence and Vorbis overlap state.

`NewSegment` distinguishes a Stop/Run resume from a real seek by comparing the new segment start with the last emitted PCM end time (50 ms tolerance). For a resume, `Decoder::resume_from_segment()` clears only Ogg byte/page transport state while retaining the live Vorbis DSP/block overlap, packet sequence number, and granule mapping. For a real seek, `reset_for_seek(start > 0)` resets transport and synthesis state while retaining parsed codec headers, then uses decoded preroll to rebuild overlap. The first input sample's discontinuity flag does not independently reset the decoder: AVI Splitter also marks Stop/Run resume samples discontinuous. A new media type still creates a fresh decoder; a new segment after EOS may reuse the parsed setup state.

The resume heuristic is intentionally bounded and is validated by the six-tag Stop/Run graph matrix. Do not relax the 1,024-frame PCM alignment assertion to conceal a regression. The large-extra-data tag `0x6770` previously exceeded that limit by 2,048 frames because the former resume path called `reset_for_seek(false)`, which recreated the DSP state and discarded overlap. Issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) tracks the replacement overlap-preserving path; keep it open until the latest-code DirectShow and integrated Windows jobs pass.

## AVI-specific timing and completion

Microsoft's DirectShow documentation states that the AVI Splitter manufactures audio timestamps from `nAvgBytesPerSec` because AVI does not store a timestamp for each compressed audio packet. This assumes equal packet duration and is inaccurate for VBR audio. Vorbis is VBR, so compressed-input timestamps are suitable only as a segment-origin hint; PCM duration and position must come from decoded Vorbis granule/sample positions.

The historical `OVCM.AVI` sample contained 618 AVI audio chunks, 612 pages on audio serial 0, and 17,937 pseudo-CBR padding pages on serial -1. The current canonical test corpus replaces that single legacy sample with six video-bearing AVIs under `test-data/avi/`, one for each supported OVCM tag. FFmpeg's OVCM AVI muxing path sets `block_align=0` for variable-size Ogg-page packets, while the Windows AVI Splitter exposes the generated stereo format with `nBlockAlign=4` (the PCM frame size). The DirectShow input validator now accepts 0, 1, or the channel-count times 16-bit PCM frame size; the decoder does not use this field to parse compressed packets. The six-tag DirectShow regression exposed the mismatch as `VFW_E_NO_ACCEPTABLE_TYPES` on the first generated AVI. The first AVI audio chunk contains the two in-band Vorbis header pages; subsequent audio pages are interleaved with padding pages. This confirms that the decoder must tolerate padding-only chunks and duplicate headers.

The DirectShow filter now stores the `NewSegment` stop time and clamps PCM output to that boundary using absolute decoded sample positions. It also propagates downstream EndOfStream even if final decoder validation detects a truncated/incomplete tail. The shared decoder's AVI fixture test passes startup, loop-to-zero, and nonzero seek. The DirectShow graph regression verifies AVI startup, seek-to-zero looping, a nonzero seek after stopping, a nonzero seek while running, and Stop/Run without seeking. Five-second VBR segment-stop output is recorded diagnostically, not used as a strict duration assertion, because AVI Splitter timestamps compressed chunks from byte count and average byte rate. Player-specific seeking and Pause/Run still require separate verification. EOS is a graph-control event; withholding it on a decode-validation failure can leave the graph waiting indefinitely.

Reference: https://learn.microsoft.com/en-us/windows/win32/medfound/usingthecodecdmoswithdirectshow

## Automated regression coverage

The shared round-trip test feeds encoded streams in 137-byte fragments and verifies contiguous absolute PCM positions from Ogg granule positions. Its seek-recovery fixture omits the first audio page, starts inside a later physical page, prepends non-Ogg bytes, and verifies recovery at a positive absolute sample position. It also tests duplicate in-band header pages and decoder reuse after EOS. The earlier single-fixture regression parsed the historical `OVCM.AVI` and decoded its 618 audio chunks; that test is retained here as historical design evidence, not as the current corpus layout. The current MF and DirectShow tests consume the six canonical files under `test-data/avi/`, one per supported tag. The real DirectShow graph test uses an AVI source/splitter, the registered decoder, and a PCM capture renderer. It verifies initial playback to EOS, loop-to-zero identity, stopped and active nonzero seeks, discontinuity signaling, Stop/Run alignment within one 1024-sample Vorbis block, and monotonic PCM timestamps within each segment. The complete legacy-plus-six-tag graph matrix captures rendered PCM and validates the exercised playback/seek paths; segment-stop byte counts remain diagnostic for VBR AVI. Audio/video timestamp alignment with changing video content is separately covered by [run 51636671547](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51636671547). These tests cover the exercised AVI paths, not every player, muxer, or real-world media file.

## References

- Original implementation: `src/vorbisacm/decode.cpp`, `src/vorbisacm/decode.h`, `src/vorbisacm/codec.cpp`, `src/vorbisacm/encode.cpp`.
- Original design/limitations: `readme.txt`, `developer.txt`.
- Ogg framing and granule-position rules: https://xiph.org/vorbis/doc/framing.html
- Vorbis I specification, Ogg encapsulation and seeking: https://xiph.org/vorbis/doc/Vorbis_I_spec.html
- Microsoft `CTransformFilter::Receive`: https://learn.microsoft.com/en-us/windows/win32/directshow/ctransformfilter-receive
