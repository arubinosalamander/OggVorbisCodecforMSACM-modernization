# Project status

Updated: 2026-12-30  
Active branch: `development`  
Functional implementation baseline: `a0c526a762493dac488a6a0778306c9e86ae3e54`  
`master` has not been modified.

## Mode 3 profile handling

The default behavior remains identifier-based fixed-table lookup:

- Product/RC3 path: fixed RC3 table generated from `src/vorbisacm/dump.inl`.
- Upstream path: build-generated table from the vendored libvorbis 1.3.7 snapshot.
- Existing dynamic-header comparison switch remains optional and decoder-side.

An explicitly selected experimental file-I/O path is now implemented in the shared bridge, `vorbis.exe`, and FFmpeg 9.1 codec adapters:

- Encode exports the exact complete three-header Ogg-page bundle used by the encoder.
- Decode reads that bundle and bypasses profile-table lookup.
- CLI options: `--profile-out FILE` and `--profile-in FILE`.
- FFmpeg private options: `profile_out=FILE` and `profile_in=FILE`.
- Sidecars are bounded to 1 MiB, validated as exactly the three Vorbis headers, and have no table fallback.
- This experiment is for file workflows only. DirectShow and MFT are unchanged; default table behavior is unchanged.
- A syntactically valid but different same-rate/channel profile may not always be detectable because Mode 3 audio packets carry no independent setup fingerprint. The bridge test records the actual behavior rather than claiming perfect detection.

Design: [MODE3-EXTERNAL-PROFILE-EXPERIMENT.md](../development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).

## Mode 1 AVI and seeking

The canonical `0x674f` AVI retains the two original Ogg header pages (BOS sequence 0 and sequence 1) concatenated in one unindexed `JUNK` chunk. A separate JUNK chunk contains a padding-stream page and must remain unindexed. The first indexed audio page is sequence 2.

The AVI Splitter does not deliver the unindexed BOS/header pages to the DirectShow transform. The decoder correctly rejects the original AVI rather than synthesizing a setup from WAVEFORMATEX, which contains only the Mode 1 version prefix.

A test-only fixture utility, `test-data/tools/restore_mode1_avi_headers.py`, validates the header pages and CRCs, promotes the header bundle into an indexed audio chunk, and leaves the canonical corpus untouched.

- DirectShow run [52592383246](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52592383246): 48/48 tests passed. Both filter variants decode/seek the restored AVI. The generic five-second segment-stop assertion is disabled only for this AVI because its packet/timestamp behavior produces 4.796 seconds for that request.
- FFmpeg run [52591359920](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52591359920): the restored AVI decoded with exact PCM alignment against the WAVE decode. The original AVI was rejected and produced no valid PCM.

Mode 1 WAVE also stores headers in-band. A nonzero input-side seek before the decoder has consumed the BOS/header pages cannot initialize a fresh decoder. The in-process seek test primes the decoder, then exercises same-context seeks. A run exposed that a start-seek metadata path recreated the decoder and discarded the cached in-band setup; commit `a0c526a762493dac488a6a0778306c9e86ae3e54` changes this to reset the existing decoder with zero preroll. Validation is pending. The runtime matrix uses output-side trimming for nonzero Mode 1 seeks and retains input-side seek tests for Modes 2/3.

Analysis: [MODE1-AVI-MISSING-BOS-ANALYSIS.md](../development/MODE1-AVI-MISSING-BOS-ANALYSIS.md).

## CI status

Passed:

- Windows MFT/CLI package and external-profile tests: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) MFT/CLI job passed.
- Mode 3 bridge round-trip, external-profile validation, and canonical-rate tests: [run 52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed.
- DirectShow restored Mode 1 AVI and full graph suite: [run 52596686316](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686316) passed.
- FFmpeg Linux runtime: [run 52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed all WAV/Wave64/AVI, sidecar, seek, high-bitrate, and pipe tests.
- Documentation validation: [run 52592901589](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52592901589).

Pending:

- FFmpeg Linux runtime rerun with external-profile options and Mode 1 seek-boundary adjustments: [run 52594113275](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52594113275).
- Windows x64 release build covering MFT, DirectShow, and FFmpeg: [run 52594113183](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52594113183).

Do not call the full integration work complete until both pending workflows finish successfully. The remaining known limitation is Mode 1 input-side seeking before in-band headers have been read.
