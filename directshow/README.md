# DirectShow integration (planned)

This directory is reserved for a native x64 DirectShow decoder filter for the six
legacy Vorbis WAVE format tags:

- 0x674f — Mode 1
- 0x6750 — Mode 2
- 0x6751 — Mode 3
- 0x676f — Mode 1+
- 0x6770 — Mode 2+
- 0x6771 — Mode 3+

## Intended design

The DirectShow filter will expose an input pin accepting the legacy compressed
WAVEFORMATEX formats and an output pin producing signed 16-bit PCM. It will
reuse the codec implementation under \`mf-transform/include\` and the bundled
RC3 libogg/libvorbis sources. It will not load or wrap \`vorbis_mf.dll\`; sharing
the codec layer avoids an unnecessary MFT-to-DirectShow bridge.

The eventual DLL will export \`DllRegisterServer\` and \`DllUnregisterServer\`,
register a DirectShow filter category/merit and a unique CLSID, and ship with
x64 install/uninstall scripts. Registration must be reversible and must not
remove unrelated Vorbis or system filter registrations.

## Build

The initial filter source and CMake project are present. Build requires the
Windows SDK, Visual Studio 2022, the bundled RC3 sources, and the x64
DirectShow BaseClasses (the directory containing `streams.h` plus a matching
`strmbase.lib`). Build the BaseClasses separately for x64.

```powershell
cmake -S directshow -B build-dshow -A x64 `
  -DOGG_SOURCE_DIR=src/libogg `
  -DVORBIS_SOURCE_DIR=src/libvorbis `
  -DDIRECTSHOW_BASECLASSES_INCLUDE_DIR="C:/path/to/baseclasses" `
  -DDIRECTSHOW_BASECLASSES_LIBRARY="C:/path/to/x64/strmbase.lib"
cmake --build build-dshow --config Release
```

Register and unregister from elevated 64-bit PowerShell:

```powershell
./directshow/install.ps1
./directshow/uninstall.ps1
```

## Status and limitations

Initial implementation is present, but it has **not yet been compiled or
validated on a Windows machine**. Treat it as experimental source, not as a
tested player component. The filter currently targets the six legacy
compressed WAVE tags and 16-bit PCM output. MPC-HC/MPC-BE playback, seeking,
flush/reconnect behavior, and real-world files across all modes remain to be
tested. The DirectShow BaseClasses dependency is external and is not bundled.
