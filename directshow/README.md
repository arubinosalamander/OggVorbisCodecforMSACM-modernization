# DirectShow decoder filter (α preview)

This is an experimental native Windows x64 DirectShow decoder for the six legacy Vorbis WAVE format tags:

- 0x674f — Mode 1
- 0x6750 — Mode 2
- 0x6751 — Mode 3
- 0x676f — Mode 1+
- 0x6770 — Mode 2+
- 0x6771 — Mode 3+

## Coordinated package contents

The DirectShow package produced by the coordinated build is a standalone ZIP, separate from the MFT/CLI and FFmpeg ZIPs. The published v0.1.2 prerelease includes both decoder variants described below. This source README documents the current source/package layout; later source changes do not alter the immutable assets attached to v0.1.2. The coordinated package contains:

- `vorbis_dshow.dll` — baseline DirectShow decoder; preserves the existing seek/resume behavior
- `vorbis_dshow_asc_s.dll` — separate ASC_S DirectShow decoder; on a non-resume seek segment it rebuilds decoder state (recreating the decoder for Modes 2/3 and reinitializing transport/synthesis in place for Mode 1), then performs Vorbis preroll before emitting PCM. It has a distinct CLSID and can be selected independently in MPC-HC.
- `install.ps1` / `uninstall.ps1` — register or unregister both filters by default
- This README, project/libogg/libvorbis license texts, and the Microsoft DirectShow BaseClasses MIT license
- `NOTICE.txt` and `MANIFEST.json` with runtime and source provenance

Install the Microsoft Visual C++ 2015–2022 Redistributable (x64) if it is not already present. Extract the ZIP to a permanent folder that standard users cannot modify; the recommended location is `%ProgramFiles%/OggVorbisCodecforMSACM/DirectShow` (create the directory with administrator privileges). Do not register DLLs from Downloads, Desktop, or another user-writable folder. Open **64-bit PowerShell as Administrator**, change to the extracted folder, then run:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\install.ps1
```

To uninstall, run `.\uninstall.ps1` from the extracted folder before deleting it. By default, the scripts register or unregister both DirectShow CLSIDs using the 64-bit `regsvr32.exe`. To operate on only one DLL, pass its path as the first argument, for example `.\install.ps1 .\vorbis_dshow_asc_s.dll`. The two filters have independent CLSIDs and friendly names; select either decoder in MPC-HC's filter configuration. These scripts do not install the Media Foundation Transform or modify the original ACM codec. Do not move or delete a registered DLL.

## Decoder variants

The package contains two independently registered DirectShow filters:

| DLL | CLSID | Seek behavior |
| --- | --- | --- |
| `vorbis_dshow.dll` | `8c6c71a1-9c7b-4f2a-915d-366a2f704311` | Existing baseline: preserves decoder state on Stop/Run resume and resets the existing decoder's Ogg/Vorbis transport and synthesis state on a non-resume NewSegment. |
| `vorbis_dshow_asc_s.dll` | `6d4a2f91-3b87-4e12-a56c-718e229d40b3` | ASC_S: preserves true Stop/Run resume. On a non-resume NewSegment, Modes 2/3 destroy the decoder object and lazily reconstruct setup from WAVEFORMATEX on the next input; Mode 1 retains its parsed in-band setup and rebuilds transport/synthesis state in place because a random seek no longer carries the original header pages. Both paths perform Vorbis preroll and granule-aligned trimming. |

ASC_S is an implementation analogue of the restart intent behind `ACM_STREAMCONVERTF_START`; it does not pass that ACM flag to DirectShow and does not claim to reproduce the ACM API's exact call semantics. A decoder restart alone is not sufficient for arbitrary Vorbis seeking: source delivery must include a usable earlier Ogg page and the filter must decode preroll before the requested segment boundary.

## Mode 3 profile-table selection

Both DirectShow filter variants use the fixed RC3 Mode 3/3+ table by default.
The table is generated from the preserved `src/vorbisacm/dump.inl` data during
CMake configuration. For comparison testing only, configure with
`-DOVCM_MODE3_USE_DYNAMIC_HEADERS=ON` to reconstruct decoder setup headers
through the linked RC3 encoder; the default is `OFF`. This option does not
change the RC3 encoder used to produce audio packets. File-level profile
generation identifiers are not implemented, so the product currently assumes
RC3 Mode 3/3+ profiles.

## Mode 1 AVI BOS/header delivery

The canonical `0x674f` AVI stores its original Ogg BOS/header pages concatenated in
one unindexed `JUNK` chunk. The AVI Splitter therefore does not deliver those
pages to the decoder, and both DirectShow variants reject the canonical file.
This is a container-indexing limitation, not a reason to synthesize a Mode 1
setup header. The CTest suite now prepares a separate AVI by promoting the
preserved pages into indexed audio chunks and tests both filters through the
real AVI Splitter path. The restored-AVI graph tests disable only the generic five-second segment-stop assertion because this container's packet/timestamp behavior yields 4.796 seconds of PCM for that stop request; BOS/header initialization and PCM production are still exercised. See
[`MODE1-AVI-MISSING-BOS-ANALYSIS.md`](../docs/development/MODE1-AVI-MISSING-BOS-ANALYSIS.md)
for the observed samples, repair utility, and acceptance criteria. The
restored-fixture tests passed in DirectShow CI run [52596686316](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686316), with the full graph test suite passing.

## Actual-player playback compatibility

The following Windows x64 player checks were performed manually with the installed codec components. These are operator-reported real-machine results, not automated CI coverage:

| Player | Tested decode path | Result / required setting |
| --- | --- | --- |
| Windows Media Player | Original ACM codec | Playback verified. |
| MPC-HC | Installed DirectShow decoder filter | Playback verified when the external DirectShow filter is enabled. |
| MPC-BE x64 1.9.3 | Installed DirectShow decoder filter | Playback verified only after disabling MPC-BE's internal WAV, Wave64, and RF64 filters. |

For MPC-BE x64 1.9.3, the observed loaded-filter lists were:

- **Internal WAV/Wave64/RF64 filters disabled:** `Default DirectSound Device`, `Audio Switcher`, `Legacy Vorbis ACM WAVE Decoder`, `Wave Parser`, and `File Source (Async.)`.
- **Internal WAV/Wave64/RF64 filters enabled:** `Default DirectSound Device`, `Audio Switcher`, `Legacy Vorbis ACM WAVE Decoder`, and `MPC Audio Source`.

The setting changes the source side of the DirectShow graph: with the internal filters disabled, the file is handled by `File Source (Async.)` and the standard `Wave Parser`; with them enabled, `MPC Audio Source` replaces that source/parser path. The custom decoder's input contract is a compressed WAVE media type (`MEDIATYPE_Audio` / `FORMAT_WaveFormatEx`) containing one of the six OVCM tags and its codec-specific extra format bytes. A different source filter can negotiate or deliver that media type differently, even though the decoder filter appears in the player's loaded-filter list.

The exact MPC-BE-side incompatibility has not yet been isolated to a specific media-type field or graph connection. The loaded-filter list alone does not prove that the decoder's input pin connected successfully or received the expected WAVEFORMATEX block. Therefore, document this as a tested configuration requirement, not as a confirmed MPC-BE defect or a proven root cause. To isolate it, inspect the actual graph connections and the media type delivered to the decoder input pin with each source-filter setting.

## Validation status

The current branch/PR check state is maintained in [PROJECT-STATUS.md](../docs/project/PROJECT-STATUS.md); the run records below are historical evidence, not a live status indicator.

- The earlier Windows x64 build and graph validation passed in [run 51904582705](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904582705): 12/12 graph-seek tests (six canonical AVI fixtures and six temporary duration-normalized WAV copies) and 6/6 moving-picture A/V synchronization tests. The Ninja/sccache build reported 59/59 compile-cache hits.
- The later targeted two-variant validation passed in [run 51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086): 48/48 playback/decode/seek tests and 12/12 six-tag A/V-sync tests across baseline and ASC_S builds.
- The integrated PR run [51980237863](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237863) completed with conclusion `cancelled`; it is not a passing full-matrix result. The targeted dual-variant run above passed. Current repository hand-off is maintained in `PROJECT-STATUS.md`.
- The AVI graph tests exercise playback, active/nonzero seek, Stop/Run, PCM alignment and segment behavior for the five valid AVI fixtures. The 674f AVI fixture starts at page sequence 2 without Mode 1's in-band BOS/header pages and is excluded; the WAVE matrix still covers all six tags. The A/V tests verify changing video frames and audio/video timestamp alignment; they do not prove subjective lip-sync or universal player compatibility.
- The WAVE Parser tests use temporary copies whose `nAvgBytesPerSec` is recalculated from the 12-second PCM reference. They validate the decoder graph path with duration-consistent source metadata, not the unchanged canonical non-plus WAV headers.
- These duration-adjusted files are seek-diagnostic copies only. They are not legacy-profile compatibility fixtures: changing `nAvgBytesPerSec` can change Mode 3/3+ setup reconstruction in the original ACM. Canonical files and all compatibility checks must retain the nominal profile selector; `fact` carries sample count separately.
- The unchanged non-plus tags `0x674f`, `0x6750`, and `0x6751` retain the legacy nominal 56,250 bytes/sec field, while the data size and `fact` duration imply a 12-second stream. The Windows WAVE Parser estimates only about 2.95–3.01 seconds, so its time-to-byte mapping is not reliable for these headers. A decoder reset cannot correct an upstream source parser's incorrect byte offset.
- The user's actual playback observation is that WAV playback works but WAV seeking is problematic, while AVI playback and seeking work in the tested player. An actual-player comparison of the unchanged WAV and a temporary duration-normalized copy remains outstanding.
- The canonical AVI corpus is consumed directly from `test-data/`; DirectShow does not build FFmpeg or generate substitute test inputs. The 674f file is retained as a negative fixture for the legacy Mode 1 BOS requirement. Corpus regeneration is a separate explicit maintenance operation.
- The filter accepts the six legacy compressed WAVE tags and outputs signed 16-bit PCM. Mode 3/Mode 3+ header-table coverage is format-tuple-specific; do not assume an untested tuple is supported merely because the tag is recognized.

The cross-component comparison with the original ACM source, Ogg/Vorbis rules, seek-recovery design, and current WAV/AVI verification boundaries are documented in [docs/development/SEEKING-DESIGN.md](../docs/development/SEEKING-DESIGN.md). The old [SEEKING_DESIGN.md](SEEKING_DESIGN.md) path remains as a compatibility pointer.

## Implementation and build

The filter reuses the decoder and mode/header parsing implementation under `mf-transform/include` and the bundled RC3 libogg/libvorbis sources. It does not load or wrap `vorbis_mf.dll`. PCM output timestamps are derived from the absolute PCM sample position in Vorbis/Ogg granule positions and mapped onto the DirectShow segment timeline; compressed-input byte lengths and VBR timestamps are not treated as PCM durations. Input chunks that have not yet produced PCM are dropped using the BaseClasses `Transform`/`S_FALSE` convention; `CTransformFilter::Receive` returns `S_OK` upstream and continues delivery. The Ogg parser resynchronizes after byte-level or page-level seek gaps.

The Windows x64 CI builds both DLLs, registers both CLSIDs simultaneously, runs the five-valid-AVI and six-tag-WAVE graph-seek matrices plus the valid-AVI A/V-sync matrix against each decoder, checks COM activation for both, then unregisters both before packaging. The reproducible CI build uses Visual Studio 2022, Windows SDK, CMake 3.20+, and Microsoft DirectShow BaseClasses from the pinned Windows-classic-samples commit `434f6002bdf9cf9829406c3ff2b33387982d6168`. The BaseClasses are built from source in CI and are not included in the binary ZIP; the package includes the upstream repository's MIT license text as `LICENSE-DirectShow-BaseClasses-MIT.txt` because the compiled filter incorporates BaseClasses code.

For source-build instructions and implementation details, see this directory's CMake configuration and the repository workflow `.github/workflows/directshow-targeted.yml`.
