# Legacy Vorbis ACM / Media Foundation Transform

This repository contains the original Windows Audio Compression Manager (ACM) Vorbis codec and a separate Windows 10/11 x64 Media Foundation Transform (MFT) implementation with a command-line encoder/decoder.

The original ACM implementation and its documentation are retained. The MFT and CLI are developed under [`mf-transform/`](mf-transform/README.md). The experimental DirectShow player integration is under [`directshow/`](directshow/README.md), and the in-tree FFmpeg 9.1 integration is under [`ffmpeg/`](ffmpeg/README.md).

## Repository-wide handoff

- [Project status and next actions](PROJECT-STATUS.md) — start here for the current cross-component snapshot.
- [Working agreement for AI and contributors](AGENTS.md) — repository-wide rules and reusable handoff template.
- [CI operations](ffmpeg/CI-OPERATIONS.md) — workflow, artifact and run-history policy.
- [Security policy](SECURITY.md) — private vulnerability reporting.

## Current integration handoff

The active FFmpeg/DirectShow integration work is tracked on the `ffmpeg-integration` branch.

- [Current technical status and handoff log](ffmpeg/INTEGRATION-STATUS.md)
- [Master integration issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [DirectShow generated-AVI segment-stop investigation #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)

These records contain technical progress and test results only; personal information must not be added.

## Media Foundation Transform and command-line tools

The `mf-transform/` project provides:

- `vorbis_mf.dll` — synchronous Media Foundation Transform for the six legacy Vorbis WAVE formats.
- `vorbis.exe` — command-line encoder/decoder for creating and inspecting verification files.
- `interop_wav.exe` — compatibility name for the verification CLI.

### Download

**Release downloads:** [GitHub Releases](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases). Version tags beginning with `v` trigger the release workflow, which builds and tests both the MFT/CLI and DirectShow filter, then attaches their separate ZIP packages to a prerelease GitHub Release. The DirectShow package is an α preview and is not a stable release.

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

The MFT/CLI is built for Windows x64 with Visual Studio 2022, the Windows SDK, and CMake. CI builds the DLL and executables, runs codec tests, checks COM registration/unregistration, and creates development artifacts. The DirectShow CI build also compiles against pinned Microsoft BaseClasses and tests COM registration/unregistration and COM activation.

DirectShow validation now includes Windows CI-generated AVI fixtures for all six legacy tags. The CI graph tests verify active-playback seeking, PCM alignment after Stop/Run, and five-second segment-stop for the legacy fixture and all six generated tags. The Stop/Run resume path preserves the live Ogg packet state and filters pages replayed by AVI Splitter; all seven graph tests pass with the 1,024-frame bound unchanged ([issue #4](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/4), resolved). Generated-AVI segment-stop PCM matches the full-decode baseline prefix byte-for-byte; the original RIFF `nBlockAlign` issue is resolved ([issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)). Windows CI verifies audio/video sample timestamp alignment during full playback and five-second segment-stop for all six generated OVCM tags. DirectShow CI generates an 80x60, 25-fps moving-picture AVI and verifies changing video-frame content as well as audio/video sample timestamps for all six OVCM tags. This checks timestamp alignment with moving content; event-level audio/video correspondence and perceptual lip-sync remain separate coverage. See [`directshow/README.md`](directshow/README.md) and [`directshow/SEEKING_DESIGN.md`](directshow/SEEKING_DESIGN.md) for the exact validation scope and limitations.

The MFT and DirectShow filter use the shared decoder implementation under `mf-transform/include`. The regression suite includes the AVI fixture, but the AVI is test data only and is not included in either release package. The FFmpeg directory contains a version-pinned FFmpeg 9.1 decoder/encoder integration. Linux runtime, Windows portable packaging, MFT, and the six-tag DirectShow seek/Stop-Run/segment-stop/A-V matrices have passed; the integration remains a draft pending broader FFmpeg FATE/regression coverage, pause/resume and reconnect behavior, and wider real-world media compatibility.

## License

See [LICENSE](LICENSE) and [COPYING.txt](COPYING.txt). The repository declares the BSD 3-Clause license; retain the license and copyright notices when redistributing.
