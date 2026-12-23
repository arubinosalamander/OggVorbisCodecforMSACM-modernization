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

## Status

Scaffolding/documentation only. No DirectShow filter DLL is built by the
current CMake project yet, and this directory must not be treated as an
installable filter. MPC-HC/MPC-BE playback validation remains pending.
