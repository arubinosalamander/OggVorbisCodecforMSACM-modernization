# Legacy Vorbis Media Foundation Transform

Windows 10/11 x64, synchronous IMFTransform encoder and decoder. Work is on the mf-transform branch; the original ACM source is unchanged.

## Implemented (not yet compiled or verified)
- Six WAVE tags: 674f, 6750, 6751, 676f, 6770, 6771.
- PCM 16-bit mono/stereo at 11025, 22050, 44100 and 48000 Hz.
- Legacy quality table, VBR encoding, incremental Ogg/Vorbis decoding, mode 1/2/3 header handling, plus-mode padding policy.
- IMFTransform type negotiation, input/output, drain/flush, COM factories and registration exports.
- Codec round-trip smoke test across all modes, rates and channels.

## Build

GitHub Actions: [Windows x64 build and tests](https://github.com/arubinosalamander/ogg-acm-codec/actions/workflows/mf-transform.yml). Pushes to this branch run the build, CTest and ZIP packaging; the ZIP is uploaded as an Actions artifact only after successful tests. CI uses the RC3 sources already bundled under src/libogg and src/libvorbis, avoiding cross-repository credentials.

### Build from RC3 source trees

The CMake source build copies the Vorbis library tree into the build directory and substitutes the portable floating-point path for 32-bit MSVC inline assembly on x64. It does not modify the imported repositories.

```powershell
cmake -S mf-transform -B build-mf -A x64 -DOGG_SOURCE_DIR=src/libogg -DVORBIS_SOURCE_DIR=src/libvorbis
cmake --build build-mf --config Release
ctest --test-dir build-mf -C Release --output-on-failure
```

### Installed libraries
Install Visual Studio 2022 C++ tools, Windows SDK and CMake 3.20+. Build the RC3 libogg, libvorbis and libvorbisenc libraries for x64 with compatible runtime settings, and install their headers and libraries to prefixes. The original ACM tree contains RC3 sources under src/libogg and src/libvorbis; the separate imported repositories are arubinosalamander/ogg-1.0rc3 and arubinosalamander/vorbis-1.0rc3. The CMake project expects installed libraries; it does not build those dependencies itself.

```powershell
cmake -S mf-transform -B build-mf -A x64 -DOGG_ROOT=C:/deps/ogg -DVORBIS_ROOT=C:/deps/vorbis
cmake --build build-mf --config Release
ctest --test-dir build-mf -C Release --output-on-failure
```

If the libraries are shared, make their DLLs available on PATH. For registration, run elevated x64 regsvr32 on build-mf/Release/vorbis_mf.dll; unregister with regsvr32 /u. CLSIDs are in include/mft.h.

A COM host smoke test also exercises type negotiation, input, output and drain without installing the DLL.

## Interoperability utility

The binary package includes `interop_wav.exe` for preparing and checking legacy WAVE fixtures. It uses the same codec core as the MFT, not the COM interface.

```powershell
interop_wav.exe decode legacy.wav decoded.wav
interop_wav.exe encode pcm.wav encoded.wav 674f 5
```

Encode arguments: hexadecimal WAVE tag (674f, 6750, 6751, 676f, 6770, 6771) and quality index 0–10. Input PCM must be signed 16-bit mono/stereo at a supported rate. The tool writes RIFF/WAVE with format extra data for the selected mode. Compare its output using the original ACM, and decode ACM-produced files with this utility.

## Remaining validation
No Windows build or runtime tests have been executed yet. Verify RC3 API compatibility, MF registration and discovery, output timestamps, drain/flush and plus-mode padding against the original ACM. The smoke test is self-round-trip only, not proof of ACM interoperability. Compare both directions with original ACM-generated files, including mode 2 extra data and mode 3 codebooks. Add COM/MFT host tests and package a ZIP after a successful build.
