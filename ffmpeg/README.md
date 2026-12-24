# FFmpeg integration

This directory contains an **in-tree FFmpeg integration** for OVCM-M's six
legacy ACM-WAVE codec modes. The target is both decoding and encoding, with
incremental streaming and non-seekable live-I/O behavior. It is not a generic
external FFmpeg plugin.

| Mode | WAVE tag |
| --- | ---: |
| 1 | 0x674f |
| 2 | 0x6750 |
| 3 | 0x6751 |
| 1+ | 0x676f |
| 2+ | 0x6770 |
| 3+ | 0x6771 |

## Compatibility boundary

The target is upstream FFmpeg **9.1** ([`n9.1`](https://github.com/FFmpeg/FFmpeg/tree/n9.1)).
OVCM-M retains the legacy RC3-era codec behavior inherited from
OggVorbisCodecforMSACM. It is not current Ogg Vorbis and must never be mapped
to `AV_CODEC_ID_VORBIS` or sent through FFmpeg's native Vorbis decoder.

The integration uses a distinct `AV_CODEC_ID_OVCM` and maps all six legacy
WAVE tags to it. Mode 1 carries headers in-band in the file; the decoder also
reconstructs the deterministic mode-specific headers from supported WAVE
parameters so an initial random seek can start at a later audio page, skipping
duplicate in-band headers during normal playback. Mode 2 carries Ogg header
pages in WAVEFORMATEX extra data, and Mode 3 uses the legacy header-generation
rules. WAV/Wave64 timestamps use Ogg granule positions; AVI preserves packet
PTS/DTS so FFmpeg can apply demuxer seek offsets. AVI's VBR byte-rate index
can return bounded preroll, which the regression checks allow within 0.20s.
These formats are not interchangeable with current Vorbis extradata.

## Implementation

- `bridge/`: platform-neutral C ABI bridge over the existing OVCM-M
  `Encoder` and `Decoder`. The bridge reuses the RC3 codec implementation
  without importing Windows Media Foundation headers. It exposes incremental
  push, encoder EOF drain, plus-mode padding, decoder reset/preroll and
  mode-specific WAVEFORMATEX extra data.
- `patches/n9.1/ovcmdec.c`: FFmpeg decoder adapter. It accepts arbitrary
  compressed packet fragments, returns interleaved S16 PCM and derives frame
  timestamps from the decoder's absolute PCM sample positions.
- `patches/n9.1/ovcmenc.c`: FFmpeg encoder adapter. It converts S16 frames to
  legacy compressed Ogg pages, drains delayed output at EOF and derives packet
  timing from audio-stream granule positions (ignoring serial -1 padding pages).
- `patches/n9.1/apply.py`: strict, idempotent patcher for FFmpeg 9.1 codec ID,
  descriptor, registration, Makefile and RIFF/WAVE tag table. It also adapts
  the WAV/Wave64 demuxer to emit complete Ogg pages with granule-based packet
  timestamps and to build a one-time page-position index for accurate VBR-safe
  seeks, without changing the legacy compressed stream.
- `IMPLEMENTATION.md`: detailed streaming, live-I/O, lifecycle and validation
  contract.

The bridge can be built independently with
[`bridge/CMakeLists.txt`](bridge/CMakeLists.txt), or as part of the Windows
MFT CMake project. The MFT workflow builds and tests the Windows integration;
the FFmpeg package workflow produces a portable `ffmpeg.exe`, bridge DLL and
required runtime DLLs. The test package also enables FFmpeg's raw `s16le`
muxer and demuxer for non-seekable PCM pipe validation.

## Validation status

- [x] C ABI bridge built and tested on Windows x64.
- [x] Portable bridge built and its six-mode irregular-fragment round-trip
      test passed on Linux.
- [x] Initial random-seek and repeated decoder-reset bridge tests passed
      for all six modes on Linux and Windows x64.
- [x] Linux bridge test verifies that reconstructed/extradata headers do not
      bind decoding to the Ogg serial number used by the header template.
- [x] FFmpeg 9.1 patcher applies cleanly and is idempotent.
- [x] FFmpeg 9.1 decoder and encoder adapter translation units compile.
- [x] Full FFmpeg 9.1 executable linked with the bridge.
- [x] Existing OVCM-M AVI fixture decoded through FFmpeg.
- [x] WAV encode/decode round trips for all six legacy tags, including tag
      preservation.
- [x] AVI encode/decode round trip.
- [x] Non-seekable WAV input/output through pipes, including EOF drain.
- [ ] WAV/Wave64/AVI seek/preroll at multiple timestamps across all six tags,
      comparing seeked PCM against the corresponding full-decode segment;
      also verify the supplied legacy AVI fixture, 22050 Hz mono, and OVCM
      WAVE pipe streaming for all six tags and raw `s16le` pipe fidelity at
      22050 Hz mono (expanded Linux matrix running; Windows rerun pending).
- [x] AVI seek/preroll and decoder reset runtime validation on Linux.
- [ ] Explicit discontinuity/reconnect behavior and FFmpeg FATE/regression
      tests with broader compatibility fixtures.

The Linux FFmpeg 9.1 runtime workflow has passed the round-trip, AVI
seek/reset, and non-seekable pipe checks. The Windows package workflow reached the legacy AVI seek comparison, then
exposed a missing test-script copy; the package now includes that script and
uploads the portable package even if validation fails. A new run of the
updated Windows workflow has not been started by the GitHub connector; a
user-originated push to `ffmpeg-integration` (or manual dispatch if available
in Actions) is needed to execute the expanded Windows matrix. The Linux matrix now covers multi-position
WAV/Wave64/AVI seeks, all six tags, 22050 Hz mono legacy rates, and raw PCM
pipes. A previous fixture AVI seek at five seconds returned no decoded audio;
the adapter now preserves AVI packet PTS/DTS, but that fix still needs a
successful CI run. Keep this integration in draft until the matrix and the
remaining lifecycle tests pass.

## Useful upstream references

- [FFmpeg 9.1 source tag](https://github.com/FFmpeg/FFmpeg/tree/n9.1)
- [WAV demuxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavdec.c)
- [WAV muxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavenc.c)
- [RIFF/WAVE codec-tag table](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riff.c)
- [WAVEFORMATEX reader](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riffdec.c)
- [WAVEFORMATEX writer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riffenc.c)
- [Codec ID definitions](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavcodec/codec_id.h)
