# DirectShow decoder filter (α preview)

This is an experimental native Windows x64 DirectShow decoder for the six legacy Vorbis WAVE format tags:

- 0x674f — Mode 1
- 0x6750 — Mode 2
- 0x6751 — Mode 3
- 0x676f — Mode 1+
- 0x6770 — Mode 2+
- 0x6771 — Mode 3+

## Preview package

The GitHub Release asset `vorbis-directshow-x64.zip` contains:

- `vorbis_dshow.dll` — DirectShow decoder filter
- `install.ps1` / `uninstall.ps1` — register or unregister this filter
- This README and the libogg/libvorbis license notices

Extract the ZIP to a permanent folder. Open **64-bit PowerShell as Administrator**, change to the extracted folder, then run:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\install.ps1
```

To uninstall, run `.\uninstall.ps1` from the same folder before deleting it. The scripts register only this filter's CLSID using the 64-bit `regsvr32.exe`; they do not install the Media Foundation Transform or modify the original ACM codec. Do not move or delete the DLL while it is registered.

## Validation status

The Windows x64 CI build, COM registration/unregistration, and COM activation test (`CoCreateInstance` plus `IBaseFilter`) pass. The shared decoder also has automated tests for contiguous granule-based PCM positions, recovery after starting partway through an Ogg page, and the actual `test-data/OVCM.AVI` fixture. The AVI test decodes its 618 audio chunks, handles duplicated in-band headers and pseudo-CBR padding pages, checks loop-to-zero PCM identity, and verifies nonzero-seek recovery. These tests exercise the shared parser/decoder, not end-to-end DirectShow graph seeking or Stop/Run. **MPC-HC/MPC-BE playback, looping, stop/restart, and actual seeking have not yet been verified.** This is an α preview, not a stable release. Successful COM activation does not prove that a player's source filter negotiates this decoder or that real files decode correctly.

The filter accepts the six legacy compressed WAVE tags and outputs signed 16-bit PCM. The original fixed Mode 3+ header has been restored for the tested format tuple **mono / 22050 Hz / 21000 bytes/sec**. Other Mode 3/Mode 3+ format tuples still need their matching original header-table entries; do not assume they decode correctly. Real-world playback, all six modes, seeking, stop/restart, flush/reconnect, and player filter selection remain to be tested. Start with a known Mode 3+ file and confirm in MPC-HC's filter/graph information that this filter is actually in use.

The detailed comparison with the original ACM source, the relevant Ogg/Vorbis rules, identified defects, and the intended seek-recovery design are documented in [SEEKING_DESIGN.md](SEEKING_DESIGN.md). The design note distinguishes completed fixes from remaining sample-accurate seeking work.

## Implementation and build

The filter reuses the decoder and mode/header parsing implementation under `mf-transform/include` and the bundled RC3 libogg/libvorbis sources. It does not load or wrap `vorbis_mf.dll`. PCM output timestamps are derived from the absolute PCM sample position in Vorbis/Ogg granule positions and mapped onto the DirectShow segment timeline; compressed-input byte lengths and VBR timestamps are not treated as PCM durations. Input chunks that have not yet produced PCM are dropped using the BaseClasses `Transform`/`S_FALSE` convention; `CTransformFilter::Receive` returns `S_OK` upstream and continues delivery. The Ogg parser resynchronizes after byte-level or page-level seek gaps.

The reproducible CI build uses Visual Studio 2022, Windows SDK, CMake 3.20+, and Microsoft DirectShow BaseClasses from the pinned Windows-classic-samples commit `434f6002bdf9cf9829406c3ff2b33387982d6168`. The BaseClasses are built from source in CI and are not included in the binary ZIP.

For source-build instructions and implementation details, see this directory's CMake configuration and the repository workflow `.github/workflows/directshow.yml`.
