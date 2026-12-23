# Legacy Vorbis ACM / Media Foundation Transform

This repository contains the original Windows Audio Compression Manager (ACM) Vorbis codec and a separate Windows 10/11 x64 Media Foundation Transform (MFT) implementation with a command-line encoder/decoder.

The original ACM implementation and its documentation are retained. The MFT and CLI are developed separately under [`mf-transform/`](mf-transform/README.md). Future player integrations are being organized under [`directshow/`](directshow/README.md) and [`ffmpeg/`](ffmpeg/README.md).

## Media Foundation Transform and command-line tools

The `mf-transform/` project provides:

- `vorbis_mf.dll` — synchronous Media Foundation Transform for the six legacy Vorbis WAVE formats.
- `vorbis.exe` — command-line encoder/decoder for creating and inspecting verification files.
- `interop_wav.exe` — compatibility name for the verification CLI.

### Download

**Release downloads:** [GitHub Releases](https://github.com/arubinosalamander/ogg-acm-codec/releases). The DirectShow decoder is distributed separately as the experimental `vorbis-directshow-x64.zip` α-preview asset; it contains the x64 filter DLL, registration/unregistration scripts, README, and license notices. MPC-HC/MPC-BE playback is not yet verified. Version tags beginning with `v` trigger the release workflow, which builds and tests both the MFT/CLI and DirectShow filter, then attaches their separate ZIP packages to a prerelease GitHub Release.

### Quick CLI examples

```bat
vorbis.exe -e -i input.wav -o encoded.wav -m 1 -q 5
vorbis.exe -e -i input.wav -o encoded-plus.wav -m 1p -q 5
vorbis.exe -d -i encoded.wav -o decoded.wav
```

Available modes are `1`, `2`, `3`, `1p`, `2p`, and `3p`. See the [MFT/CLI documentation](mf-transform/README.md) for the full argument reference, supported PCM formats, build instructions, and interoperability notes.

## Original ACM codec

The original ACM driver source, installation files, and documentation remain in the repository.

- [Original Japanese README](readme.txt)
- [Original English README](readme-eng.txt)

## Build and validation

The MFT/CLI is built for Windows x64 with Visual Studio 2022, the Windows SDK, and CMake. CI builds the DLL and executables, runs codec tests, checks COM registration/unregistration, and creates temporary development artifacts. A separate tag-triggered workflow publishes versioned binaries to GitHub Releases.

One manual test also verified decoding a Mode 3+ file to PCM WAVE; MediaInfo recognized the output as PCM and playback sounded normal. This is a single-file result, not comprehensive compatibility coverage. See [`mf-transform/README.md`](mf-transform/README.md) for build, installation and registration details. The DirectShow directory contains an experimental filter implementation and build scripts. Windows CI now compiles it against pinned Microsoft BaseClasses, tests COM registration/unregistration, and instantiates the filter through `CoCreateInstance`; real playback in MPC-HC/MPC-BE and all six modes remains unverified. The FFmpeg directory contains a version-pinned integration plan for FFmpeg 9.1; no FFmpeg decoder patch is included.

## License

See [LICENSE](LICENSE) and [COPYING.txt](COPYING.txt). The repository declares the BSD 3-Clause license; retain the license and copyright notices when redistributing.
