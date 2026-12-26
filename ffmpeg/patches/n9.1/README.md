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
select the OVCM codec and set the intended WAVE tag, e.g. through FFmpeg's
`-tag:a 0x6771` option for Mode 3+. If no tag is supplied, the adapter defaults
to Mode 1 (0x674f). Also set a supported sample rate, channel count and target
bitrate corresponding to the legacy ACM rate table.

## Current implementation status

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
- [ ] Complete the current Windows x64 portable-package runtime matrix; run [51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579) was queued for the current candidate. The AVI header validator now accepts the canonical Mode-1 JUNK layout or a fresh encoder output with indexed header pages.
- [x] Verify DirectShow active-playback seeking and Stop→Run alignment for all six canonical AVI tags (latest completed matrix [51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705)).
- [x] Verify DirectShow WAVE Parser stopped and active seeking for all six duration-normalized temporary WAV copies (included in [run 51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705)); unchanged canonical non-plus WAVE headers remain outside this pass claim.
- [x] Verify Windows WAVE/Wave64 random access for all six tags in the package matrix (AVI random access remains a DirectShow test).
- [ ] Resolve generated-AVI segment-stop PCM truncation (tracked in issue #3).

The Linux runtime CI confirms that the FFmpeg n9.1 adapter and full CLI build and
pass the WAV/Wave64 seek and AVI decode/seek matrix. DirectShow's Windows x64
matrix passed all six AVI and all six normalized-WAV graph seeks plus six
A/V-sync tests in [run 51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705).
The Windows FFmpeg portable-package matrix is still in progress; passing Linux
tests does not replace the Windows-specific compatibility checks.
