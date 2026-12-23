# DirectShow decoder filter (experimental)

This directory contains an initial native x64 DirectShow decoder filter implementation for the six
legacy Vorbis WAVE format tags:

- 0x674f — Mode 1
- 0x6750 — Mode 2
- 0x6751 — Mode 3
- 0x676f — Mode 1+
- 0x6770 — Mode 2+
- 0x6771 — Mode 3+

## Intended design

The filter exposes an input pin for the legacy compressed WAVEFORMATEX formats and an output pin for signed 16-bit PCM. It reuses the decoder and mode/header parsing implementation under `mf-transform/include` and the bundled RC3 libogg/libvorbis sources. It does not load or wrap `vorbis_mf.dll`.

The DLL exports `DllRegisterServer` and `DllUnregisterServer` through the DirectShow BaseClasses registration helpers. Its install/uninstall scripts use the x64 `regsvr32.exe` and only register or unregister this filter's own CLSID.

## Build

The initial filter source and CMake project are present. Build requires the
Windows SDK, Visual Studio 2022, the bundled RC3 sources, and the x64
DirectShow BaseClasses (the directory containing `streams.h` plus a matching
`strmbase.lib`). Build the BaseClasses separately for x64. The BaseClasses
library and this filter must use compatible Visual C++ toolsets, architecture,
and CRT/runtime settings; use the same Visual Studio configuration for both.

```powershell
cmake -S directshow -B build-dshow -A x64 `
  -DOGG_SOURCE_DIR=src/libogg `
  -DVORBIS_SOURCE_DIR=src/libvorbis `
  -DDIRECTSHOW_BASECLASSES_INCLUDE_DIR="C:/path/to/baseclasses" `
  -DDIRECTSHOW_BASECLASSES_LIBRARY="C:/path/to/x64/strmbase.lib"
cmake --build build-dshow --config Release
```

The registration scripts call `%WINDIR%\\System32\\regsvr32.exe`, so run them
from elevated 64-bit PowerShell. They register only this filter CLSID; they do
not install the Media Foundation Transform or alter the original ACM codec.

Register and unregister from elevated 64-bit PowerShell:

```powershell
./directshow/install.ps1
./directshow/uninstall.ps1
```

## Status and limitations

Initial implementation is present, but it has **not yet been compiled or
validated on a Windows machine**. Treat it as experimental source, not as a
tested player component. The filter currently targets the six legacy
compressed WAVE tags and 16-bit PCM output. MPC-HC/MPC-BE playback, seeking, flush/reconnect behavior, and real-world files
across all modes remain to be tested. After building, validate the filter in a
DirectShow graph tool before relying on player integration: connect a legacy
WAVE source to this decoder and a PCM renderer, then test all six tags, seeking,
stop/restart, and graph reconnect. The DirectShow BaseClasses dependency is
external and is not bundled. The current release workflow intentionally does
not package this experimental filter.
