# Ogg Vorbis Codec modernization — v0.1.0-alpha.5

## Release overview

Alpha 5 is the first coordinated preview of three independent Windows x64 products that remove the need to use the historical `vorbis.acm` driver for the supported workflows.

This is a prerelease. Compatibility outside the documented formats, modes, and host applications is not guaranteed.

## Packages

The release is intended to contain exactly these three independently installable ZIP files:

- `vorbis-mf-transform-x64.zip` — Media Foundation Transform (`vorbis_mf.dll`) and command-line encoder/decoder (`vorbis.exe`, `interop_wav.exe`).
- `vorbis-directshow-x64.zip` — DirectShow decoder filter (`vorbis_dshow.dll`) with install/uninstall scripts.
- `vorbis-ffmpeg-x64.zip` — portable FFmpeg 9.1 tools (`ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`) with OVCM encoder/decoder integration and required runtime DLLs.

Each ZIP has its own README, manifest, and applicable license notices. Keep the packages separate; they have different host dependencies and installation procedures.

## Supported scope

- Windows x64 packages.
- Six legacy OVCM WAVE format tags supported by the project components.
- FFmpeg 9.1 OVCM encode/decode integration.
- Media Foundation Transform / CLI and DirectShow products are independent of the historical ACM driver.
- DirectShow playback has been manually confirmed by the project maintainer in MPC-HC, MPC-BE, and Windows Media Player 32-bit and 64-bit.
- CLI encode/decode has been manually confirmed on a Windows PC.

## Known limitations and deferred acceptance

- This is an Alpha prerelease; broad third-party application compatibility is not claimed.
- Seeking behavior varies by player. Tested Mode 3 and above cases work; universal seek behavior across every player is not guaranteed.
- Physical FFplay speaker/backend acceptance (WASAPI/DirectSound), live network-input acceptance, and DirectShow capture-device acceptance are deferred from Alpha 5.
- No claim of bit-identical encoded output between FFmpeg and the project CLI is made. Interoperability is judged by format correctness and successful decoding/playback, not byte-for-byte identity.
- The historical ACM driver is retained as reference material and is not part of the three modernization packages.

## Installation

Extract only the package corresponding to the host integration you intend to use. Follow that package's README and install/uninstall scripts. Install the Microsoft Visual C++ 2015–2022 Redistributable (x64) where the package documentation requires it. Do not copy DLLs into Windows system directories unless the package instructions explicitly require it.

## Source and licensing

Retain the license and copyright notices included in each package. The FFmpeg package includes the corresponding patched FFmpeg 9.1 source materials and runtime dependency license inventory. Inclusion of these materials is not a substitute for independent legal review; no legal approval is asserted by these release notes.
