# FFmpeg integration (planned)

This directory is reserved for an FFmpeg in-tree decoder integration for the
six legacy Vorbis WAVE format tags (0x674f, 0x6750, 0x6751, 0x676f, 0x6770,
0x6771).

## Integration model

FFmpeg does not provide a general third-party decoder DLL/plugin ABI for
registering arbitrary new codecs with an unmodified build. The practical
integration is an FFmpeg source patch or maintained fork that adds:

1. A codec identifier and decoder registration.
2. WAVE demuxer mapping for the six legacy format tags, including preservation
   of the format-specific extra data.
3. A decoder adapter that converts FFmpeg packets and frames to/from the
   shared legacy Vorbis codec layer.
4. FATE/regression tests and sample-file coverage.

The implementation should reuse the decoder and mode/header parsing logic in
`mf-transform/include`, not duplicate the bitstream interpretation. FFmpeg's
own Ogg Vorbis decoder remains responsible for ordinary Ogg Vorbis streams.

## Status

Scaffolding/documentation only. No FFmpeg patch, decoder registration, or
standalone FFmpeg plugin is included yet. An unmodified mpv/mpv.net build will
not discover this directory or load a DLL from it. A real integration must be
written against a pinned FFmpeg revision: codec registration and WAV demuxer
APIs change over time, so adding an unversioned pseudo-patch here would not be
buildable or maintainable. The first implementation target should be a pinned
FFmpeg release and its FATE test harness.
