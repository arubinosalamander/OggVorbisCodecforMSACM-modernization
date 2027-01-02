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
WAVE tags to it. Mode 1 obtains its original RC3 setup only from the in-band
BOS/header sequence; it never synthesizes replacement setup from WAVE
parameters. A fresh Mode 1 decoder must start at BOS. A seek on an existing
decoder retains the setup already parsed from BOS while resetting transport
and synthesis state; if the decoder is recreated, input must restart at BOS.
Mode 2 carries Ogg header pages in WAVEFORMATEX extra data. Mode 3/3+
uses the fixed RC3 setup-header table generated from the preserved
`src/vorbisacm/dump.inl` by default. For decoder comparison testing, configure
the standalone bridge with `-DOVCM_MODE3_USE_DYNAMIC_HEADERS=ON` to generate
headers through the linked RC3 encoder instead; the default is `OFF`.
Encoding continues to use the RC3 encoder's profile selection. File-level
profile-generation identifiers are not implemented, so the current product
assumes RC3 Mode 3/3+ files. The canonical `674f` AVI fixture omits its
in-band BOS/header pages and is expected to fail Mode 1 decoding; this does not
apply to valid Mode 1 streams or to the `674f` WAVE fixture. WAV/Wave64 timestamps use PCM-relative decoder sample positions. Do not
subtract the initial Ogg granule origin again: doing so can shift Mode 2
timestamps negative and trim the first samples on seek to zero. AVI preserves packet PTS/DTS so FFmpeg can apply demuxer seek offsets. Earlier
FFmpeg matrices exercised AVI VBR index seeks with bounded preroll, but the
A Windows n9.1 package test observed no audio after a five-second AVI seek.
Until that platform discrepancy is resolved, the FFmpeg package gate checks AVI
header metadata and full decode only; DirectShow graph tests are the current
Windows AVI random-seek authority. WAV/Wave64 random-seek coverage remains in
the FFmpeg matrix. The container-specific WAVEFORMATEX alignment is intentional: AVI must
advertise `nBlockAlign=0` so DirectShow's AVI Splitter indexes variable-size
pages by packet; ordinary WAV/Wave64 must advertise `nBlockAlign=1`, matching
the standalone legacy CLI. On WAV/Wave64 input, the demuxer normalizes that
on-disk value back to internal `codecpar->block_align=0` before packet sizing,
because OVCM packets are variable-size Ogg pages.
These formats are not interchangeable with current Vorbis extradata.

## Windows portable package quick start

The Windows x64 ZIP contains `ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`, the OVCM
bridge DLL, SDL2, and the runtime DLLs required by these tools. Keep all DLLs
in the same directory as the executables; do not separate or remove them. The
package runs without an installed MSYS2 environment or an MSYS2 runtime
directory on `PATH`.

The distributable Windows build uses FFmpeg's normal upstream configure defaults rather than
`--disable-everything`. OVCM encoder/decoder support is added on top of the standard
component set. GPL and nonfree components remain disabled for the package's LGPL
distribution policy; optional external-library integrations are enabled when
their dependencies are present in the build environment. The Linux minimal
runtime workflow is a test-only profile and does not define the product feature
set.

The FFmpeg libraries are dynamically linked as replaceable DLLs. The
`avcodec`, `avformat`, `avutil`, `avdevice`, `avfilter`, `swresample`,
and `swscale` DLLs may be replaced with modified builds that retain the same
DLL names and an interface-compatible ABI. Keep the replacement DLLs beside
the executables and retain the OVCM bridge and required runtime dependencies.
The package includes the exact FFmpeg 9.1 corresponding source archive with
the OVCM changes applied, the standalone patch, the configure recipe and
configuration log, the LGPL v2.1 license, and FFmpeg's per-file licensing
summary. See `NOTICE.txt`,
`FFmpeg-SOURCE.txt`, and `FFmpeg-CONFIGURE.txt` in the ZIP.

`ffplay.exe` uses SDL2 directly for real-time audio/video playback, including
audio decoded by the OVCM codec. `ffprobe.exe` inspects container and stream
metadata. The FFmpeg build enables the Windows DirectShow (`dshow`) input
device for capture from supported devices.

FFmpeg 9.1's `libavdevice` does not include Windows `dsound` or `wasapi` output devices, nor an SDL output muxer. Therefore `ffmpeg.exe -f dsound default` and `-f wasapi default` are not valid commands in an upstream FFmpeg 9.1 build.
Use `ffplay.exe -i legacy.avi` for real-time speaker playback. SDL2 selects an
available Windows audio backend automatically. To force a backend, set the SDL
audio driver before launching FFplay:

```bat
set SDL_AUDIODRIVER=wasapi
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=directsound
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=
```

These are SDL2 backend names, not FFmpeg `-f` output formats. SDL2's Windows
backend source includes both WASAPI and DirectSound implementations. Direct PCM
output from `ffmpeg.exe` to a Windows audio endpoint would require a separate
custom `libavdevice` implementation, not an upstream configure switch.

For network live streams, the portable build enables HTTP/HTTPS, TCP/UDP, RTP,
RTSP/SDP input, and native Ogg/Vorbis decoding:

```bat
ffplay.exe https://example.invalid/live.avi
ffplay.exe -rtsp_transport tcp rtsp://camera.example.invalid/live
```

For a lower-buffering live playback attempt, add FFplay's low-latency flags
(the source stream and network still determine achievable latency):

```bat
ffplay.exe -fflags nobuffer -flags low_delay -framedrop -rtsp_transport tcp rtsp://camera.example.invalid/live
```

Replace these example URLs with an actual stream URL. The stream must carry a
container and codec supported by this FFmpeg build; enabling a transport does
not add decoders for arbitrary codecs. The OVCM decoder is available for OVCM AVI streams, and the native Vorbis
decoder handles standard Ogg/Vorbis streams. Network access is enabled in the build, but no external network
endpoint is assumed by CI.

For live audio capture from a Windows DirectShow device, list devices first:

```bat
ffmpeg.exe -list_devices true -f dshow -i dummy
```

Then play the selected capture device through FFplay's SDL audio output:

```bat
ffplay.exe -f dshow -i audio="Microphone (device name)" -vn
```

For the full Windows speaker/backend, live-stream, and DirectShow capture
acceptance procedure, see [WINDOWS-LIVE-PLAYBACK-TEST.md](WINDOWS-LIVE-PLAYBACK-TEST.md).

Inspect streams and codec tags:

```bat
ffprobe.exe -v error -show_streams -show_format legacy.avi
```

List DirectShow capture devices (run in an interactive Windows session):

```bat
ffmpeg.exe -list_devices true -f dshow -i dummy
```

Capture from a DirectShow audio device and encode it as OVCM (replace the
device name with one shown by the preceding command):

```bat
ffmpeg.exe -f dshow -i audio="Microphone (device name)" -c:a ovcm -tag:a 0x674f -b:a 450000 capture.avi
```

The capture command is a live-input path; actual device availability and
permissions depend on the Windows host.

Check that the legacy codec is registered:

```bat
ffmpeg.exe -codecs | findstr /i ovcm
```

Decode a legacy OVCM AVI/WAVE audio stream to ordinary PCM WAV:

```bat
ffmpeg.exe -i legacy.avi -vn -c:a pcm_s16le decoded.wav
```

Encode a WAV file as OVCM in a WAV container with the safe presets:

```bat
ffmpeg.exe -i input.wav -c:a ovcm encoded.wav
```

When encoding, omitted mode and quality options select **Mode 2+** (`0x6770`) and legacy ACM quality **q=5**. FFmpeg prints both preset decisions at `info` log level. The quality preset is resolved through the legacy 88-profile table for the input sample rate and channel count; it is not a generic Vorbis quality value. The selected profile's nominal `nAvgBytesPerSec` is preserved in WAVE metadata as the legacy profile key; it is not replaced with a measured payload-duration rate. Sample-frame duration belongs in the RIFF `fact` chunk. Supported input PCM formats are 11.025, 22.05, 44.1 and 48 kHz, mono or stereo.

Override either preset explicitly:

```bat
ffmpeg.exe -i input.wav -c:a ovcm -m 1 -q:a 7 encoded-mode1.wav
ffmpeg.exe -i input.wav -c:a ovcm -m 2p -q:a 5 encoded-mode2plus.wav
```

`-mode` / `-m` accepts `1`, `2`, `3`, `1p`, `2p`, or `3p` (`1+`, `2+`, `3+` are also accepted). `-quality` accepts the integer legacy quality index 0..10; FFmpeg's standard `-q:a` quality option is also mapped to that index. Fractional `-q:a` values are rejected. An explicit `-tag:a` remains supported; if it conflicts with `-m`, encoding fails rather than silently choosing one. An explicit `-b:a` bitrate is retained when `-q:a`/`-quality` is omitted; the q=5 preset is used only when both quality and bitrate are omitted. Explicit `-q:a`/`-quality` takes precedence over `-b:a`.

Decode remains automatic from the input WAVE tag. For example:

```bat
ffmpeg.exe -i encoded.wav -c:a pcm_s16le decoded.wav
```

FFmpeg cannot safely infer encode versus decode from `.wav` alone: both ordinary PCM WAV and OVCM-compressed WAV use the same container extension. Select the encoder on the output with `-c:a ovcm`; for decoding, the input codec is detected from its WAVE tag.

The encoder preset regression script is `ffmpeg/tests/encoder-presets.sh`; run it against a freshly built OVCM-enabled FFmpeg 9.1 binary with `FFMPEG=/path/to/ffmpeg FFPROBE=/path/to/ffprobe bash ffmpeg/tests/encoder-presets.sh test-data/wav/input.wav`. It generates small PCM inputs and verifies the q=5 rate mapping for all eight supported sample-rate/channel combinations, plus quality indices 0 and 10.

The supported legacy tags are `0x674f`, `0x6750`, `0x6751`,
`0x676f`, `0x6770`, and `0x6771`. This build targets FFmpeg 9.1 and
the legacy OVCM-M format only; it is not a general-purpose current-Vorbis
decoder or encoder. Keep the accompanying source attribution, patch, NOTICE,
and license files with the package.


## License and attribution

The portable package keeps the applicable notices alongside the binaries:

- OVCM project code: BSD 3-Clause (`LICENSE-project.txt`).
- FFmpeg 9.1: LGPL v2.1 (`LICENSE-FFmpeg-LGPLv2.1.txt`); the exact patched corresponding source archive, upstream revision, configure recipe/log, per-file licensing summary, and OVCM patch are included.
- libogg and libvorbis: their upstream license texts are included.
- Bundled UCRT64 runtime DLLs: package-owner and license inventory in `MSYS2-RUNTIME-LICENSES.txt`, with the corresponding license texts under `licenses/msys2/`.

Retain the entire package directory and all notice/license files when redistributing.

## Implementation

- `bridge/`: platform-neutral C ABI bridge over the existing OVCM-M
  `Encoder` and `Decoder`. The bridge reuses the RC3 codec implementation
  without importing Windows Media Foundation headers. It exposes incremental
  push, encoder EOF drain, plus-mode padding, decoder reset/preroll and
  mode-specific WAVEFORMATEX extra data.
- `patches/n9.1/libavcodec/ovcmdec.c`: FFmpeg decoder adapter. It accepts arbitrary
  compressed packet fragments and returns interleaved S16 PCM. WAV/Wave64
  frame timestamps use Ogg granule-derived PCM positions; AVI preserves packet
  PTS/DTS so FFmpeg can apply the container's input-seek offset.
- `patches/n9.1/ovcmenc.c`: FFmpeg encoder adapter. It converts S16 frames to
  legacy compressed Ogg pages, drains delayed output at EOF and derives packet
  timing from audio-stream granule positions (ignoring serial -1 padding pages).
- `patches/n9.1/apply.py`: strict, idempotent patcher for FFmpeg 9.1 codec ID,
  descriptor, registration, Makefile, RIFF/WAVE tag table and `riffenc.c`.
  It preserves `WAVEFORMATEX.nBlockAlign=0` for AVI only; WAV/Wave64 use
  `nBlockAlign=1` on disk to match the standalone CLI, then normalize the
  internal demuxer block alignment to zero. It also assigns timestamps to
  zero-duration pseudo-CBR and continuation pages so FFmpeg stream-copy does
  not drop them. It adapts
  the WAV/Wave64 demuxer to emit complete Ogg pages with granule-based packet
  timestamps and to build a one-time page-position index for accurate VBR-safe
  seeks, without changing the legacy compressed stream. For out-of-band
  modes it passes the first positive audio granule to the decoder as packet
  metadata, including after seeking. The adapter applies the RIFF/WAVE or
  Wave64 timestamp-origin correction separately.
- `IMPLEMENTATION.md`: detailed streaming, live-I/O, lifecycle and validation
  contract.

The bridge can be built independently with
[`bridge/CMakeLists.txt`](bridge/CMakeLists.txt), or as part of the Windows
MFT CMake project. The MFT workflow builds and tests the Windows integration;
the FFmpeg package workflow produces a portable `ffmpeg.exe`, bridge DLL and
required runtime DLLs. The runtime matrix exercises OVCM WAVE input from non-seekable stdin pipes and OVCM WAVE output through stdout pipes.

## Historical validation evidence and current status

- The current Linux FFmpeg 9.1 runtime matrix passed in [run 51908355425](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51908355425): bridge and CLI build, six-tag WAV/Wave64/AVI decode and seek checks, 22.05 kHz mono cases, and non-seekable pipe round trips.
- Patch application/idempotency and adapter compile checks passed in [run 51909301585](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909301585).
- The standalone Windows FFmpeg package matrix passed in [run 51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579): six-tag WAVE/Wave64 seek checks, AVI header/full-decode checks, and clean-PATH runtime validation.
- The Windows package gate does not claim FFmpeg AVI random-seek success; the n9.1 AVI demuxer has shown VBR index/timebase inconsistencies. DirectShow graph tests are the current Windows AVI random-seek authority.
- The coordinated Windows run [51907701620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51907701620) passed MFT/CLI, DirectShow (19/19 CTests), and FFmpeg package build/clean-PATH validation. The run-level conclusion was cancelled because its upstream FATE job did not complete and tag-only publication jobs were not applicable; do not claim an FATE pass. The later coordinated run [51909497299](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909497299) completed with conclusion `cancelled`; it is not pending and does not establish a complete qualification.
- The unchanged non-plus WAV header issue remains: DirectShow's WAVE Parser tests use temporary duration-normalized copies and do not establish seeking on the original headers. Do not infer DirectShow or ACM behavior from FFmpeg CLI/API results; see [cross-component seeking design](../docs/development/SEEKING-DESIGN.md).
- These run IDs are historical evidence for their listed source revisions, not validation of the current `development` HEAD. The PR #34 v0.1.2 candidate was promoted to `master` and published as a prerelease; current FFmpeg-specific hand-off is maintained in [INTEGRATION-STATUS.md](INTEGRATION-STATUS.md). Broader discontinuity/reconnect fixtures and real-player compatibility remain separate follow-up coverage.

## CI operations

See [CI-OPERATIONS.md](../docs/project/CI-OPERATIONS.md) for current workflow tiers, dependency caches, triggers, and failure triage. See [INTEGRATION-STATUS.md](INTEGRATION-STATUS.md) for current technical progress and test results.

## Useful upstream references

- [FFmpeg 9.1 source tag](https://github.com/FFmpeg/FFmpeg/tree/n9.1)
- [WAV demuxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavdec.c)
- [WAV muxer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/wavenc.c)
- [RIFF/WAVE codec-tag table](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riff.c)
- [WAVEFORMATEX reader](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riffdec.c)
- [WAVEFORMATEX writer](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavformat/riffenc.c)
- [Codec ID definitions](https://github.com/FFmpeg/FFmpeg/blob/n9.1/libavcodec/codec_id.h)


## Experimental external Mode 3 profile sidecar

The implemented experiment is specified in
[`docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md`](../docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).
The FFmpeg bridge and codec adapters implement an explicit sidecar path while
preserving the current fixed-table default (RC3 in the product bridge and the
generated upstream table in the upstream workspace). When explicitly
selected for file encoding, the encoder exports the exact complete three-header Vorbis Ogg-page
bundle it actually used. When explicitly selected for file decoding,
the decoder reads that bundle and bypasses profile-table lookup. The sidecar
contains the profile itself, not a profile number or generation identifier.

The FFmpeg codec now exposes private options for file workflows:

```sh
# Encode Mode 3 and export the selected profile
ffmpeg -i input.wav -c:a ovcm -tag:a 0x6751 -b:a 450000 -profile_out mode3.ovp mode3.wav

# Decode using that exact profile instead of the fixed table
ffmpeg -c:a ovcm -profile_in mode3.ovp -i mode3.wav -c:a pcm_s16le decoded.wav
```

The options are valid only for Mode 3/3+. The encoder maps the requested bitrate to the nearest supported profile and writes the canonical table-key average rate into output metadata; this prevents the decoder from receiving a noncanonical lookup key. The decoder reads the sidecar once,
bounds it to 1 MiB, and rejects malformed/incomplete headers or format
mismatches without falling back to a table. The encoder writes through a
temporary file and replaces the destination where the platform supports it.
DirectShow and MFT behavior remain unchanged. Linux runtime CI passed the Mode 3/3+ export/import parity and malformed-profile checks; Windows x64 package qualification is tracked by the current FFmpeg CI runs. The sidecar is mandatory only when the explicit `profile_in` path is selected; malformed profiles and detectable format mismatches must fail without table fallback. This is an opt-in extension, not part of the historical `Vorbis.acm` file format and not a requirement for ordinary Mode 3/3+ decoding. The normal `Vorbis.acm` PCM-to-codec path emits in-band Vorbis headers for all six tags; do not generalize the sidecar experiment's out-of-band initialization model to every Mode 3 stream. In the explicit sidecar path, a different but well-formed profile with the same rate/channels cannot always be identified as wrong from the compressed stream alone; the design document defines this validation boundary and its negative tests.


### Mode 1 seek initialization boundary

Mode 1 WAVE stores setup headers in-band, not in WAVEFORMATEX. An input-side
seek before the decoder has consumed the initial BOS/header pages cannot
initialize a fresh Mode 1 decoder. Repeated seeks after initial decoding are tested separately. The FFmpeg adapter
preserves the parsed setup on start-seek metadata by resetting the existing
decoder with zero preroll; the Linux runtime matrix passed this repeated-seek
sequence after Mode 1 header priming. Modes 2/3 continue to test
pre-initialization seeks.
