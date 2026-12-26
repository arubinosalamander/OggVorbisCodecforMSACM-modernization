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

The Windows x64 CI build, COM registration/unregistration, and COM activation test (`CoCreateInstance` plus `IBaseFilter`) pass.

The shared decoder has automated tests for contiguous granule-based PCM positions, recovery after starting partway through an Ogg page, and the six canonical AVI fixtures in `test-data/avi/ovcm-*.avi`. Each contains a moving-picture video stream and one supported OVCM audio tag. The graph matrix checks all six tags for playback, loop-to-zero PCM identity, active/nonzero seek, Stop→Run, and A/V timestamp alignment.

**The DirectShow graph regression** builds an AVI source/splitter → this decoder → a PCM-capture renderer graph. It verifies initial playback to EOS, bit-identical loop-to-zero playback, a nonzero seek after stopping, and a nonzero seek while playback is running. The five-second VBR segment-stop byte count is recorded diagnostically, not treated as a strict pass/fail requirement, because AVI Splitter derives compressed-audio timestamps from byte count and average byte rate. The active seek checks the graph's current media position, the discontinuity marker on the first post-seek PCM, and PCM correspondence with uninterrupted playback. It also tests Stop→Run without a seek: the graph's source position remains stable and captured PCM realigns with uninterrupted playback within one 1024-sample Vorbis block (not sample-exact at the Stop boundary).

The WAVE Parser seek matrix is a separate diagnostic from the AVI Splitter graph matrix. The canonical compressed WAVE fixtures are preserved unchanged; before the WAVE seek tests, CI creates temporary copies with only `WAVEFORMATEX.nAvgBytesPerSec` recalculated from the PCM reference duration. This isolates decoder seeking from the legacy nominal-rate metadata problem. For non-pseudo-CBR tags 0x674f/0x6750/0x6751, the checked-in files declare 56,250 bytes/sec while their data size and 12-second `fact` duration imply roughly 13.8–14.1 kB/sec. The Windows WAVE Parser reports only about 2.95–3.01 seconds from the nominal byte rate, so its time-to-byte seek mapping is wrong for those original headers. The plus variants include padding and their byte-clock duration is about 12 seconds. A decoder reset cannot correct a source parser's incorrect byte offset.

The initial WAVE Parser matrix in [run 51897506268](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51897506268) failed all six WAV graph tests while all six AVI graph tests passed. The revised matrix in [run 51901488226](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51901488226) passed all six normalized WAVE seek tests, all six AVI graph-seek tests, and all six AVI A/V sync tests. The WAVE tests validate stopped and active seeks against uninterrupted PCM within 4,096 frames (about 93 ms). This proves the decoder graph path with duration-consistent source metadata; it does not prove that unmodified legacy non-plus WAV headers seek accurately in every player.

The current Windows CI reads the six checked-in video-bearing OVCM AVI fixtures directly from `test-data/avi/`. It does not build FFmpeg or generate substitute inputs. Corpus creation and validation are a separate, explicit maintenance operation. Duplicate Mode-1 header chunks that consume AVI Splitter byte-clock time remain in the RIFF `movi` list and are accounted for by the test corpus validator.

An earlier complete graph matrix passed 7/7 (legacy plus six generated tags) in [run 51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812); the integrated Windows package/DirectShow run [51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675) also passed. Older generated-fixture runs also exercised five-second segment-stop behavior; current tests do not treat its PCM byte count as authoritative for VBR AVI. Active seeking completed, and Stop→Run alignment remained within the 1,024-frame bound (maximum observed delta: 1,024 frames).

An earlier audio/video timestamp synchronization matrix with changing picture content passed 6/6 generated tags in [run 51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812), and all six A/V tests also passed in integrated Windows run [51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675). CI generates an 80x60, 25-fps, 12-second uncompressed moving-picture AVI; each A/V test verifies 300 changing video frames during full playback and 126 changing frames during five-second segment-stop. All audio/video start deltas were 0; full-playback end deltas were 0; segment-stop end deltas were 0–64.31 ms against an 80 ms tolerance. Segment-stop PCM byte counts are diagnostic because the AVI byte clock is only an approximation for variable-bitrate Vorbis. This verifies timestamp alignment while the video content changes, not event-level correspondence between a visual cue and an audio cue or subjective lip-sync.

The latest Windows package and coordinated release runs [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173) and [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) both passed all 14 DirectShow CTests: COM activation, the legacy fixture, six generated-tag seek graphs, and six moving-picture A/V synchronization graphs. The coordinated three-package assembly validator also passed in run 51792013140. The standalone DirectShow suite took 791.84 seconds and the coordinated suite 791.68 seconds; both reported 100% tests passed, 0 failed. This remains an α preview; pause/resume, reconnect, broader real-world media and release compatibility need additional coverage. See [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3).

This remains an **α preview**, not a stable release. Pause→Run, repeated rapid seeks, event-level audio/video correspondence, other real-world files, and player-specific behavior remain separate coverage items. The CI result demonstrates only the AVI paths actually exercised; it does not establish universal compatibility or sample-accurate seeking for every player and file.

The filter accepts the six legacy compressed WAVE tags and outputs signed 16-bit PCM. The original fixed Mode 3+ header has been restored for the tested format tuple **mono / 22050 Hz / 21000 bytes/sec**. Other Mode 3/Mode 3+ format tuples still need their matching original header-table entries; do not assume they decode correctly. Confirm in the player's filter/graph information that this filter is actually in use when testing.

The cross-component comparison with the original ACM source, Ogg/Vorbis rules, seek-recovery design, and current WAV/AVI verification boundaries are documented in [docs/development/SEEKING-DESIGN.md](../docs/development/SEEKING-DESIGN.md). The old [SEEKING_DESIGN.md](SEEKING_DESIGN.md) path remains as a compatibility pointer.

## Implementation and build

The filter reuses the decoder and mode/header parsing implementation under `mf-transform/include` and the bundled RC3 libogg/libvorbis sources. It does not load or wrap `vorbis_mf.dll`. PCM output timestamps are derived from the absolute PCM sample position in Vorbis/Ogg granule positions and mapped onto the DirectShow segment timeline; compressed-input byte lengths and VBR timestamps are not treated as PCM durations. Input chunks that have not yet produced PCM are dropped using the BaseClasses `Transform`/`S_FALSE` convention; `CTransformFilter::Receive` returns `S_OK` upstream and continues delivery. The Ogg parser resynchronizes after byte-level or page-level seek gaps.

The reproducible CI build uses Visual Studio 2022, Windows SDK, CMake 3.20+, and Microsoft DirectShow BaseClasses from the pinned Windows-classic-samples commit `434f6002bdf9cf9829406c3ff2b33387982d6168`. The BaseClasses are built from source in CI and are not included in the binary ZIP; the package includes the upstream repository's MIT license text as `LICENSE-DirectShow-BaseClasses-MIT.txt` because the compiled filter incorporates BaseClasses code.

For source-build instructions and implementation details, see this directory's CMake configuration and the repository workflow `.github/workflows/directshow-targeted.yml`.
