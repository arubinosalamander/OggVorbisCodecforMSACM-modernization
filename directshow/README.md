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

Install the Microsoft Visual C++ 2015–2022 Redistributable (x64) if it is not already present. Extract the ZIP to a permanent folder. Open **64-bit PowerShell as Administrator**, change to the extracted folder, then run:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\install.ps1
```

To uninstall, run `.\uninstall.ps1` from the extracted folder before deleting it. The scripts register only this filter's CLSID using the 64-bit `regsvr32.exe`; they do not install the Media Foundation Transform or modify the original ACM codec. Do not move or delete the DLL while it is registered.

## Validation status

The Windows x64 CI build, COM registration/unregistration, and COM activation test (`CoCreateInstance` plus `IBaseFilter`) pass.

The shared decoder has automated tests for contiguous granule-based PCM positions, recovery after starting partway through an Ogg page, and the actual `test-data/OVCM.AVI` fixture. The AVI test decodes its 618 audio chunks, handles duplicated in-band headers and pseudo-CBR padding pages, checks loop-to-zero PCM identity, and verifies nonzero-seek recovery.

**The DirectShow graph regression** builds an AVI source/splitter → this decoder → a PCM-capture renderer graph. It verifies initial playback to EOS, bit-identical loop-to-zero playback, a nonzero seek after stopping, and a five-second seek while playback is running. The active seek checks the graph's current media position, the discontinuity marker on the first post-seek PCM, and PCM correspondence with uninterrupted playback. It also tests Stop→Run without a seek: the graph's source position remains stable and captured PCM realigns with uninterrupted playback within one 1024-sample Vorbis block (not sample-exact at the Stop boundary).

The FFmpeg Windows workflow generates AVI fixtures for all six legacy tags. Its dependent DirectShow job runs the graph regression against each generated AVI as well as the supplied legacy `OVCM.AVI` fixture. Each generated-tag test verifies active-playback seeking and Stop→Run alignment. Segment-stop clamping remains covered on the supplied legacy fixture; generated AVI segment-stop behavior is a separate unresolved issue. The integrated Windows 2022 DirectShow CTest passed 8/8 tests: active-playback seeking and Stop→Run alignment for all six generated tags, plus the legacy fixture's five-second segment-stop assertion. Generated-tag segment-stop now runs diagnostically without asserting PCM length: the graph reaches its requested ~4.992-second stop, but the transform emits only 0 or 6,400 PCM bytes. The root cause is the AVI WAVEFORMATEX `nBlockAlign=4`: Windows AVI Splitter interprets variable-size Ogg page bytes as PCM blocks and assigns incorrect sample durations. The OVCM encoder requests `block_align=0`, but FFmpeg's generic RIFF/WAVE writer replaced it with 4; the FFmpeg patcher now preserves zero. Linux header/runtime checks pass; Windows DirectShow segment-stop validation is running (see [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3)).

This remains an **α preview**, not a stable release. Pause→Run, repeated rapid seeks, audio/video synchronization, other real-world files, and player-specific behavior remain separate coverage items. The CI result demonstrates only the AVI paths actually exercised; it does not establish universal compatibility or sample-accurate seeking for every player and file.

The filter accepts the six legacy compressed WAVE tags and outputs signed 16-bit PCM. The original fixed Mode 3+ header has been restored for the tested format tuple **mono / 22050 Hz / 21000 bytes/sec**. Other Mode 3/Mode 3+ format tuples still need their matching original header-table entries; do not assume they decode correctly. Confirm in the player's filter/graph information that this filter is actually in use when testing.

The detailed comparison with the original ACM source, the relevant Ogg/Vorbis rules, identified defects, and the seek-recovery design are documented in [SEEKING_DESIGN.md](SEEKING_DESIGN.md).

## Implementation and build

The filter reuses the decoder and mode/header parsing implementation under `mf-transform/include` and the bundled RC3 libogg/libvorbis sources. It does not load or wrap `vorbis_mf.dll`. PCM output timestamps are derived from the absolute PCM sample position in Vorbis/Ogg granule positions and mapped onto the DirectShow segment timeline; compressed-input byte lengths and VBR timestamps are not treated as PCM durations. Input chunks that have not yet produced PCM are dropped using the BaseClasses `Transform`/`S_FALSE` convention; `CTransformFilter::Receive` returns `S_OK` upstream and continues delivery. The Ogg parser resynchronizes after byte-level or page-level seek gaps.

The reproducible CI build uses Visual Studio 2022, Windows SDK, CMake 3.20+, and Microsoft DirectShow BaseClasses from the pinned Windows-classic-samples commit `434f6002bdf9cf9829406c3ff2b33387982d6168`. The BaseClasses are built from source in CI and are not included in the binary ZIP.

For source-build instructions and implementation details, see this directory's CMake configuration and the repository workflow `.github/workflows/directshow.yml`.
