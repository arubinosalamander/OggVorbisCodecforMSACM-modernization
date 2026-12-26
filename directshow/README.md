# DirectShow decoder filter (α preview)

This is an experimental native Windows x64 DirectShow decoder for the six legacy Vorbis WAVE format tags:

- 0x674f — Mode 1
- 0x6750 — Mode 2
- 0x6751 — Mode 3
- 0x676f — Mode 1+
- 0x6770 — Mode 2+
- 0x6771 — Mode 3+

## Preview package

The GitHub Release asset `vorbis-directshow-x64.zip` is a standalone DirectShow package, separate from the MFT/CLI and FFmpeg ZIPs. All three packages are built from the same release-tag commit. It contains:

- `vorbis_dshow.dll` — DirectShow decoder filter
- `install.ps1` / `uninstall.ps1` — register or unregister this filter
- This README, project/libogg/libvorbis license texts, and the Microsoft DirectShow BaseClasses MIT license
- `NOTICE.txt` and `MANIFEST.json` with runtime and source provenance

Install the Microsoft Visual C++ 2015–2022 Redistributable (x64) if it is not already present. Extract the ZIP to a permanent folder. Open **64-bit PowerShell as Administrator**, change to the extracted folder, then run:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\install.ps1
```

To uninstall, run `.\uninstall.ps1` from the extracted folder before deleting it. The scripts register only this filter's CLSID using the 64-bit `regsvr32.exe`; they do not install the Media Foundation Transform or modify the original ACM codec. Do not move or delete the DLL while it is registered.

## Validation status

- Windows x64 build and graph validation passed in [run 51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705): 12/12 graph-seek tests (six canonical AVI fixtures and six temporary duration-normalized WAV copies) and 6/6 moving-picture A/V synchronization tests. The Ninja/sccache build reported 59/59 compile-cache hits.
- The AVI graph tests exercise playback, active/nonzero seek, Stop/Run, PCM alignment and the tested segment behavior for all six tags. The A/V tests verify changing video frames and audio/video timestamp alignment; they do not prove subjective lip-sync or universal player compatibility.
- The WAVE Parser tests use temporary copies whose `nAvgBytesPerSec` is recalculated from the 12-second PCM reference. They validate the decoder graph path with duration-consistent source metadata, not the unchanged canonical non-plus WAV headers.
- The unchanged non-plus tags `0x674f`, `0x6750`, and `0x6751` retain the legacy nominal 56,250 bytes/sec field, while the data size and `fact` duration imply a 12-second stream. The Windows WAVE Parser estimates only about 2.95–3.01 seconds, so its time-to-byte mapping is not reliable for these headers. A decoder reset cannot correct an upstream source parser's incorrect byte offset.
- The user's actual playback observation is that WAV playback works but WAV seeking is problematic, while AVI playback and seeking work in the tested player. An actual-player comparison of the unchanged WAV and a temporary duration-normalized copy remains outstanding.
- The six-tag canonical AVI corpus is consumed directly from `test-data/avi/`; DirectShow does not build FFmpeg or generate substitute test inputs. Corpus regeneration is a separate explicit maintenance operation.
- The filter accepts the six legacy compressed WAVE tags and outputs signed 16-bit PCM. Mode 3/Mode 3+ header-table coverage is format-tuple-specific; do not assume an untested tuple is supported merely because the tag is recognized.

The cross-component comparison with the original ACM source, Ogg/Vorbis rules, seek-recovery design, and current WAV/AVI verification boundaries are documented in [docs/development/SEEKING-DESIGN.md](../docs/development/SEEKING-DESIGN.md). The old [SEEKING_DESIGN.md](SEEKING_DESIGN.md) path remains as a compatibility pointer.

## Implementation and build

The filter reuses the decoder and mode/header parsing implementation under `mf-transform/include` and the bundled RC3 libogg/libvorbis sources. It does not load or wrap `vorbis_mf.dll`. PCM output timestamps are derived from the absolute PCM sample position in Vorbis/Ogg granule positions and mapped onto the DirectShow segment timeline; compressed-input byte lengths and VBR timestamps are not treated as PCM durations. Input chunks that have not yet produced PCM are dropped using the BaseClasses `Transform`/`S_FALSE` convention; `CTransformFilter::Receive` returns `S_OK` upstream and continues delivery. The Ogg parser resynchronizes after byte-level or page-level seek gaps.

The reproducible CI build uses Visual Studio 2022, Windows SDK, CMake 3.20+, and Microsoft DirectShow BaseClasses from the pinned Windows-classic-samples commit `434f6002bdf9cf9829406c3ff2b33387982d6168`. The BaseClasses are built from source in CI and are not included in the binary ZIP; the package includes the upstream repository's MIT license text as `LICENSE-DirectShow-BaseClasses-MIT.txt` because the compiled filter incorporates BaseClasses code.

For source-build instructions and implementation details, see this directory's CMake configuration and the repository workflow `.github/workflows/directshow-targeted.yml`.
