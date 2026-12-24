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
- The DirectShow graph regression covers a nonzero seek while the graph is running: it checks that the graph's current media position moves to the requested point, the first post-seek PCM carries a discontinuity marker, and the captured PCM matches the corresponding region of uninterrupted playback. It also stops the graph during playback, runs again without seeking, verifies the source position is retained, and checks that the PCM realigns with uninterrupted playback within one 1024-sample Vorbis block. The supplied OVCM.AVI fixture has passed this graph test. The CI now registers the same test for all six FFmpeg-generated OVCM AVI tags (`0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, `0x6771`); the first integrated six-tag run confirms active seeking and Stop/Run pass for all six generated tags. Segment-stop clamping is checked on the supplied legacy fixture. The generated six-tag AVI matrix now runs the segment-stop path diagnostically but does not assert its PCM length. The graph reports a stop position of 49,922,903 ticks (~4.992 s) and reaches that position, while the decoder filter emits only 0 or 6,400 PCM bytes. The NewSegment stop is 5 seconds and the transform maps stream_origin=0/stop_sample=220500 correctly for tags that produce PCM. The compressed-input timestamps exposed the root cause: FFmpeg's generic RIFF/WAVE writer changed OVCM's variable-size `nBlockAlign=0` to 4. The Windows AVI Splitter then derived timestamps from compressed byte count divided by four, so a few Ogg pages spanned the five-second segment. The FFmpeg patcher now preserves `nBlockAlign=0`; Linux runtime/header checks pass, and Windows DirectShow segment-stop CI is validating the fix. Truncated final chunks remain separate coverage.

## Stop/Run and decoder lifetime

`CTransformFilter::Stop` deactivates the pins and invokes `StopStreaming`; it does not itself seek the upstream source back to zero. The filter therefore retains its decoder and PCM clock in `StopStreaming` / `StartStreaming`. A stop followed by Run at the current source position must continue with the same Ogg packet sequence and Vorbis overlap state.

`NewSegment` distinguishes a Stop/Run resume from a real seek by comparing the new segment start with the last emitted PCM end time (50 ms tolerance). For a resume, `Decoder::resume_from_segment()` clears only Ogg byte/page transport state while retaining the live Vorbis DSP/block overlap, packet sequence number, and granule mapping. For a real seek, `reset_for_seek(start > 0)` resets transport and synthesis state while retaining parsed codec headers, then uses decoded preroll to rebuild overlap. The first input sample's discontinuity flag does not independently reset the decoder: AVI Splitter also marks Stop/Run resume samples discontinuous. A new media type still creates a fresh decoder; a new segment after EOS may reuse the parsed setup state.

The resume heuristic is intentionally bounded and is validated by the six-tag Stop/Run graph matrix. Do not relax the 1,024-frame PCM alignment assertion to conceal a regression. The large-extra-data tag `0x6770` previously exceeded that limit by 2,048 frames because the former resume path called `reset_for_seek(false)`, which recreated the DSP state and discarded overlap. Issue [#4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4) tracks the replacement overlap-preserving path; keep it open until the latest-code DirectShow and integrated Windows jobs pass.

## AVI-specific timing and completion

Microsoft's DirectShow documentation states that the AVI Splitter manufactures audio timestamps from `nAvgBytesPerSec` because AVI does not store a timestamp for each compressed audio packet. This assumes equal packet duration and is inaccurate for VBR audio. Vorbis is VBR, so compressed-input timestamps are suitable only as a segment-origin hint; PCM duration and position must come from decoded Vorbis granule/sample positions.

The supplied `OVCM.AVI` contains 618 AVI audio chunks, 612 pages on audio serial 0, and 17,937 pseudo-CBR padding pages on serial -1. FFmpeg's OVCM AVI muxing path sets `block_align=0` for variable-size Ogg-page packets, while the Windows AVI Splitter exposes the generated stereo format with `nBlockAlign=4` (the PCM frame size). The DirectShow input validator now accepts 0, 1, or the channel-count times 16-bit PCM frame size; the decoder does not use this field to parse compressed packets. The six-tag DirectShow regression exposed the mismatch as `VFW_E_NO_ACCEPTABLE_TYPES` on the first generated AVI. The first AVI audio chunk contains the two in-band Vorbis header pages; subsequent audio pages are interleaved with padding pages. This confirms that the decoder must tolerate padding-only chunks and duplicate headers.

The DirectShow filter now stores the `NewSegment` stop time and clamps PCM output to that boundary using absolute decoded sample positions. It also propagates downstream EndOfStream even if final decoder validation detects a truncated/incomplete tail. The shared decoder's AVI fixture test passes startup, loop-to-zero, and nonzero seek. The DirectShow graph regression verifies AVI startup, seek-to-zero looping, a nonzero seek after stopping, a five-second seek while running, and Stop/Run without seeking. Player-specific seeking and Pause/Run still require separate verification. EOS is a graph-control event; withholding it on a decode-validation failure can leave the graph waiting indefinitely.

Reference: https://learn.microsoft.com/en-us/windows/win32/medfound/usingthecodecdmoswithdirectshow

## Automated regression coverage

The shared round-trip test feeds the encoded stream in 137-byte fragments and verifies that each returned PCM block begins exactly where the previous block ended according to the absolute granule-derived sample position. Its seek-recovery fixture omits the first audio page, cuts into the next remaining physical page, prepends non-Ogg bytes, and verifies that later PCM is recovered at a positive absolute sample position. The Mode 3 regression also feeds duplicate in-band header pages before the audio pages and verifies that decoded PCM remains identical, then resets the decoder after EOS to model a loop. A separate fixture test parses the actual `test-data/OVCM.AVI`, decodes all 618 AVI audio chunks (including duplicate headers and padding-only chunks), checks continuous granule-derived PCM positions, verifies loop-to-zero produces identical PCM, and verifies recovery from a nonzero audio-chunk seek. This validates the shared decoder against the real AVI bytes. In addition, `directshow/tests/graph_seek.cpp` builds an AVI source/splitter, the registered decoder and a PCM capture renderer in a real DirectShow graph. It verifies EOS for initial playback, a seek to zero, a one-second seek after stopping, and a five-second seek while the graph is running. The loop PCM must equal initial playback; post-preroll PCM windows from stopped and active seeks must match the corresponding baseline region. The active-seek test checks the graph's current media position within 4.8–5.2 seconds of a requested five-second seek, requires the first post-seek PCM to carry a discontinuity marker, and restricts the PCM comparison to the same 4.8–5.2-second baseline window. This tight window prevents the periodic test tone from falsely matching a one-second seek error; sample timestamps are not treated as absolute seek positions because DirectShow may rebase them for a new segment. Stop/Run checks that the source position does not move backwards and that PCM realigns within one 1024-sample block; it is not claimed to be sample-exact at the Stop boundary. PCM timestamps must be present and nondecreasing within each segment. The supplied OVCM.AVI fixture passes in Windows CI, including the segment-stop check. The first integrated six-tag run confirms that active seeking and Stop/Run pass on all six generated AVI tags. The generated-tag segment-stop path now runs diagnostically without a PCM-length assertion: the graph reaches its requested ~4.992-second stop, but the transform emits only 0 or 6,400 PCM bytes. NewSegment and stream-origin/stop-sample diagnostics show the time mapping is correct for tags that produce PCM; compressed-input counters are being added to distinguish AVI Splitter delivery from decoder state. This is not an exhaustive test of all players.

## References

- Original implementation: `src/vorbisacm/decode.cpp`, `src/vorbisacm/decode.h`, `src/vorbisacm/codec.cpp`, `src/vorbisacm/encode.cpp`.
- Original design/limitations: `readme.txt`, `developer.txt`.
- Ogg framing and granule-position rules: https://xiph.org/vorbis/doc/framing.html
- Vorbis I specification, Ogg encapsulation and seeking: https://xiph.org/vorbis/doc/Vorbis_I_spec.html
- Microsoft `CTransformFilter::Receive`: https://learn.microsoft.com/en-us/windows/win32/directshow/ctransformfilter-receive
