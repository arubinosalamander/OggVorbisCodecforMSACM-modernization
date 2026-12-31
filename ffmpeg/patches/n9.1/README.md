# FFmpeg 9.1 integration patch

The adapter sources in this directory are intended for an FFmpeg **n9.1**
source checkout. They register a distinct `AV_CODEC_ID_OVCM`, not
`AV_CODEC_ID_VORBIS`.

## Apply

From a clean FFmpeg n9.1 checkout:

```powershell
python C:\path\to\OVCM-M\ffmpeg\patches\n9.1\apply.py C:\src\FFmpeg
```

The script copies `ovcmdec.c`, `ovcmenc.c` and the bridge header into
`libavcodec`, then updates the codec ID, descriptor, registration list,
Makefile and RIFF/WAVE tag table. It is strict and idempotent: it stops if
source anchors do not match instead of applying a partial patch.

The six WAVE tags map to one distinct FFmpeg codec identity:

| OVCM-M mode | WAVE tag |
| --- | ---: |
| 1 | 0x674f |
| 2 | 0x6750 |
| 3 | 0x6751 |
| 1+ | 0x676f |
| 2+ | 0x6770 |
| 3+ | 0x6771 |

The WAV demuxer in FFmpeg n9.1 already preserves the WAVEFORMATEX
`cbSize` bytes as `AVCodecParameters.extradata` and sets
`AVCodecParameters.bit_rate` from `nAvgBytesPerSec`. The adapter consumes
that data and does not reinterpret it as current Vorbis extradata.

## Completed WAVE duration metadata

The encoder also copies the selected mode's WAVE tag into `AVCodecContext.codec_tag`. Without this, an explicit `-m 1/2/3` could encode the right stream but leave the container with the generic `0x0750` tag instead of `0x674f/0x6750/0x6751`.

For seekable RIFF/WAVE output, the patched WAV muxer finalizes `nAvgBytesPerSec` after all OVCM packets have been written. It derives the byte clock from the final compressed data size and the final PCM sample count recorded in `fact`; it does not use the nominal VBR quality-profile rate as a duration estimate. Mode 3/3+ stores that legacy profile selector in the `OVM3` WAVEFORMATEX extension, which the shared decoder uses when reconstructing setup headers. The regression check verifies that `data_size / nAvgBytesPerSec` agrees with `fact / sample_rate` for all six tags. This is a completed-file operation: non-seekable WAV pipes cannot be back-patched and retain the nominal header value.

## Build/link boundary

The bridge is platform-neutral and reuses the existing RC3 C++ implementation.
It does not include Windows Media Foundation headers.

For a portable Linux build and bridge test:

```sh
cmake -S OVCM-M/ffmpeg/bridge -B build/ovcm-bridge \
  -DOGG_SOURCE_DIR=OVCM-M/src/libogg \
  -DVORBIS_SOURCE_DIR=OVCM-M/src/libvorbis \
  -DBUILD_TESTING=ON
cmake --build build/ovcm-bridge --parallel
ctest --test-dir build/ovcm-bridge --output-on-failure
```

For the Windows x64 distribution, the existing MFT CMake project also builds
the bridge as `ovcm_ffmpeg_bridge.dll` and produces its import library
`ovcm_ffmpeg_bridge.lib`. Build it with the same MSVC toolchain and runtime
as the FFmpeg build:

```powershell
cmake -S OVCM-M/mf-transform -B build/ovcm-bridge -DOGG_SOURCE_DIR=OVCM-M/src/libogg -DVORBIS_SOURCE_DIR=OVCM-M/src/libvorbis -DBUILD_TESTING=ON
cmake --build build/ovcm-bridge --config Release
ctest --test-dir build/ovcm-bridge -C Release --output-on-failure
```

Apply the FFmpeg patcher, then configure FFmpeg with the bridge import-library
path and the MSVC toolchain, for example:

```powershell
.\configure --toolchain=msvc --enable-decoder=ovcm --enable-encoder=ovcm --extra-ldflags="/LIBPATH:C:\build\ovcm-bridge\Release" --extra-libs="ovcm_ffmpeg_bridge.lib"
```

Exact configure arguments and runtime deployment must be validated against
the selected FFmpeg n9.1 MSVC environment. The bridge DLL must be alongside
the FFmpeg executables at runtime.

## Usage intent

Decoding is selected automatically from the six RIFF WAVE tags. For encoding,
select `-c:a ovcm`. If neither `-m`/`-mode` nor `-tag:a` is supplied, the
encoder selects Mode 2+ (`0x6770`). If neither `-q:a`/`-quality` nor `-b:a` is
supplied, it selects legacy quality q=5 using the 88-profile rate table for
the selected sample rate and channel count. The generic FFmpeg 128 kbps audio
bitrate default is cleared for this codec so omission is distinguishable from
an explicit `-b:a`; explicit bitrate values are preserved. `-q:a` and
`-quality` use integer legacy indices 0 through 10, and fractional qscale
values are rejected. The regression script checks all eight sample-rate /
channel-count rows and the minimum and maximum quality indices. At FFmpeg info
log level, the encoder reports each preset that it selected. Explicit mode and quality
options override their respective presets; an explicit `-tag:a` remains
supported, and conflicting `-m` and `-tag:a` values are rejected. Decode
continues to use the input WAVE tag and never applies these encoder defaults.

## Implemented baseline and remaining validation

The FFmpeg 9.1 integration is included in the published v0.1.1 prerelease. This checklist records implementation and validation evidence, not a live task queue. The current component hand-off is [INTEGRATION-STATUS.md](../../INTEGRATION-STATUS.md).

- [x] Existing RC3-based encoder/decoder exposed through a C ABI.
- [x] Irregular-fragment bridge round-trip test across six modes.
- [x] FFmpeg n9.1 decoder adapter source.
- [x] FFmpeg n9.1 encoder adapter source.
- [x] Reproducible source patcher for codec ID, descriptors, registration,
      build lists and RIFF/WAVE tags.
- [x] Compile the FFmpeg adapters against an actual n9.1 checkout and link the full CLI (Linux runtime CI).
- [x] Verify six-tag WAV/Wave64 demux/mux round trips and random-seek comparisons, including 0.1-second near-start seeks (Linux runtime CI).
- [x] Verify six-tag AVI full decode/PCM fidelity and OVCM AVI header metadata. AVI random seek is not part of the FFmpeg CLI gate; DirectShow graph tests are the current AVI random-seek authority.
- [x] Verify non-seekable WAVE input and output through pipes for all six tags (Linux runtime CI).
- [ ] Add FFmpeg-level FATE/regression tests and broader original-codec fixtures.
- [ ] Verify explicit decoder discontinuity/reconnect, malformed/truncated input and flush behavior end to end.
- [x] Complete the Windows x64 portable-package runtime matrix: [run 51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579) passed all six WAVE/Wave64 seek cases, six AVI header/full-decode checks, and clean-PATH runtime validation. The AVI header validator accepts both canonical Mode-1 JUNK and fresh encoder outputs with indexed header pages.
- [x] Verify DirectShow active-playback seeking and Stop→Run alignment for all six canonical AVI tags (coordinated Windows run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620)).
- [x] Verify DirectShow WAVE Parser stopped and active seeking for all six duration-normalized temporary WAV copies (coordinated Windows run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620)); unchanged canonical non-plus WAVE headers remain outside this pass claim.
- [x] Verify Windows WAVE/Wave64 random access for all six tags in the package matrix (AVI random access remains a DirectShow test).
- [x] Resolve generated-AVI segment-stop PCM truncation; the issue #3 fix is covered by the DirectShow graph matrix in [run 51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620).

The Linux runtime matrix passed the six-tag WAV/Wave64/AVI decode and seek checks, 22.05 kHz mono cases, and non-seekable pipe round trips in [run 51908355425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51908355425). The standalone Windows FFmpeg package matrix passed in [run 51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579). DirectShow's coordinated Windows package matrix passed 19/19 tests in [run 51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620). The coordinated run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) completed with conclusion `cancelled`; the later run [51909497299](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909497299) also completed `cancelled`. Neither is pending or queued. The release-tag run [52052764127](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52052764127) subsequently passed the FFmpeg FATE job and FFmpeg package job for the v0.1.1 source commit. These run records apply only to their exact SHAs.
