# FFmpeg integration (planned)

This directory tracks an in-tree FFmpeg decoder integration for the six legacy
Vorbis WAVE format tags (0x674f, 0x6750, 0x6751, 0x676f, 0x6770, 0x6771).

## Initial target

The first patch target is **FFmpeg 9.1**, upstream tag
[`n9.1`](https://github.com/FFmpeg/FFmpeg/tree/n9.1). Keep the patch scoped to
that revision initially; do not describe it as a generic FFmpeg plugin. FFmpeg
releases do not provide a general third-party decoder DLL/plugin ABI for
registering arbitrary new codecs with an unmodified build.

The upstream WAV demuxer maps WAVE format tags through
`libavformat/riff.c` and `ff_codec_wav_tags`. It currently does not map these
six legacy tags. The ordinary Vorbis codec is already present, but simply
mapping the tags to `AV_CODEC_ID_VORBIS` is not sufficient: the legacy modes
have distinct WAVEFORMATEX extra-data rules, including mode 1 without initial
headers, mode 2 with Ogg header pages in extra data, and mode 3 with headers
derived from the legacy mode/bitrate parameters.

## Required patch components

1. Add a distinct codec ID and descriptor for the legacy ACM-WAVE variant.
2. Add all six tag mappings in `libavformat/riff.c`; preserve the complete
   WAVEFORMATEX extra data in `AVCodecParameters.extradata`.
3. Implement a decoder adapter that validates rate, channel count, bit depth,
   format tag, average byte rate and extra data before initializing the
   decoder. Do not silently route these streams through the ordinary Ogg
   Vorbis decoder.
4. Preserve packet boundaries and support the mode-specific initial-header
   behavior. Mode 2 must parse complete Ogg pages from the format extra data;
   mode 3 must reproduce the legacy header-generation rules rather than
   guessing from the average byte rate.
5. Add FATE/regression samples for all six tags, malformed/truncated extra
   data, mono/stereo and all supported sample rates. Include files produced by
   the original `vorbis.acm`, not only files produced by this repository.

## Shared implementation boundary

The reference implementation is in `../mf-transform/include` and uses the
bundled Xiph RC3 libogg/libvorbis code. It is C++ and Windows-oriented. FFmpeg's
upstream codec build is C-oriented, so the MFT/CLI C++ headers must not simply
be included in an FFmpeg C translation unit. A production patch must either
provide a narrow C ABI bridge with a supported build integration, or port the
small format/decoder adapter into FFmpeg's native codec conventions. Avoid
maintaining two subtly different interpretations of the legacy WAVE headers.

## Status

Planning and source investigation only. No FFmpeg patch, decoder registration,
FATE test, or standalone FFmpeg plugin is included yet. This directory is not
loaded by mpv/mpv.net and does not alter an installed FFmpeg build.

Useful upstream references:
- [FFmpeg 9.1 source tag](https://github.com/FFmpeg/FFmpeg/tree/n9.1)
- [WAV demuxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavdec.c)
- [RIFF/WAVE codec-tag table](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riff.c)
- [Codec ID definitions](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavcodec/codec_id.h)
- [Official FFmpeg releases](https://ffmpeg.org/download.html)
