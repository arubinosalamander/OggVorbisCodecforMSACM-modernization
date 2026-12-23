# FFmpeg integration (planned)

This directory tracks an **in-tree FFmpeg integration** for OVCM-M's six
legacy ACM-WAVE codec modes. The target is both decoding and encoding, with
incremental streaming and live-I/O behavior. It is not a generic external
FFmpeg plugin.

Supported legacy WAVE tags:

| Mode | WAVE tag |
| --- | ---: |
| 1 | 0x674f |
| 2 | 0x6750 |
| 3 | 0x6751 |
| 1+ | 0x676f |
| 2+ | 0x6770 |
| 3+ | 0x6771 |

## Initial target

The first patch target is **FFmpeg 9.1**, upstream tag
[`n9.1`](https://github.com/FFmpeg/FFmpeg/tree/n9.1). Keep the patch scoped to
that revision initially. FFmpeg releases do not provide a general
third-party decoder/encoder DLL plugin ABI for registering arbitrary codecs
with an unmodified build.

The ordinary Vorbis codec already present in FFmpeg is **not** the target.
OVCM-M retains the legacy RC3-era codec behavior inherited from
OggVorbisCodecforMSACM. It must have a distinct FFmpeg codec ID and must not
be mapped to `AV_CODEC_ID_VORBIS`.

## Integration requirements

1. Add a distinct codec ID and decoder/encoder descriptors for the legacy
   ACM-WAVE variant.
2. Add all six WAVE tag mappings in `libavformat/riff.c`; preserve the
   complete WAVEFORMATEX extra data in `AVCodecParameters.extradata`.
3. Implement a decoder adapter that validates sample rate, channel count,
   bit depth, format tag, average byte rate and extra data before initializing
   the existing legacy behavior.
4. Implement an encoder adapter for all six modes, including exact legacy
   WAVE metadata, mode-specific extra data and plus-mode pseudo-CBR padding.
5. Preserve incremental processing. A packet may contain a partial Ogg page
   or multiple pages; one input packet/frame is not assumed to produce exactly
   one output packet/frame.
6. Support EOF drain, flush, discontinuity, seek reset/preroll and
   non-seekable live streams without buffering the complete stream.
7. Complete WAV/AVI muxing and demuxing so codec identity, tag and extra data
   survive round trips.
8. Add regression tests against the existing OVCM-M implementation and
   original `vorbis.acm` files where available.

Mode-specific initialization is essential: Mode 1 obtains headers in-band;
Mode 2 carries Ogg header pages in WAVEFORMATEX extra data; Mode 3 uses the
legacy header-generation rules. These are not interchangeable with current
Vorbis extradata.

## Implementation boundary

The reference implementation is under `../mf-transform/include` and uses the
bundled Xiph RC3 libogg/libvorbis code. Its encoder and decoder are stateful
C++ wrappers around those C libraries. FFmpeg's codec implementation is C, so
the MFT/CLI C++ headers must not simply be included in an FFmpeg C translation
unit.

The implementation must choose and validate one reproducible boundary:

- a narrow C ABI bridge with a supported build/link strategy for its C++
  runtime; or
- an FFmpeg-native C adapter using the bundled RC3 C APIs, regression-tested
  against the current reference implementation to prevent semantic drift.

Do not silently route streams through FFmpeg's ordinary Vorbis decoder.

## Status

The initial implementation step now includes a C ABI bridge over the existing
OVCM-M `Encoder` and `Decoder`, plus a Windows CMake round-trip test that
feeds irregular compressed fragments across all six modes. The bridge exposes
incremental push, encoder drain, plus-mode padding, decoder reset/preroll and
mode-specific WAVEFORMATEX extra data. Its Windows CI run is pending.

The actual FFmpeg codec ID/registration, WAV/AVI demuxer and muxer changes,
FFmpeg-side output queues, FATE tests and live-input integration are not yet
implemented. The implementation contract and lifecycle requirements are in
[`IMPLEMENTATION.md`](IMPLEMENTATION.md). This bridge alone does not modify an
installed FFmpeg build and is not loaded by mpv/mpv.net.

## Useful upstream references

- [FFmpeg 9.1 source tag](https://github.com/FFmpeg/FFmpeg/tree/n9.1)
- [WAV demuxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavdec.c)
- [WAV muxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavenc.c)
- [RIFF/WAVE codec-tag table](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riff.c)
- [Codec ID definitions](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavcodec/codec_id.h)
- [Official FFmpeg releases](https://ffmpeg.org/download.html)
