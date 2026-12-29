# Project status

Updated: 2026-12-30  
Active branch: `development`  
Functional implementation baseline: `eb8d545a3765e8d75d64d81fe9550b1860834bc0`  
`master` has not been modified.

## Mode 3 profile handling

The default behavior remains identifier-based fixed-table lookup:

- Product/RC3 path: fixed RC3 table generated from `src/vorbisacm/dump.inl`.
- Upstream path: build-generated table from the vendored libvorbis 1.3.7 snapshot.
- The dynamic-header comparison switch remains optional and decoder-side.

An explicitly selected experimental file-I/O path is implemented in the shared bridge, `vorbis.exe`, and FFmpeg 9.1 codec adapters:

- Encode exports the exact complete three-header Ogg-page bundle used by the encoder.
- Decode reads that bundle and bypasses profile-table lookup.
- CLI options: `--profile-out FILE` and `--profile-in FILE`.
- FFmpeg private options: `profile_out=FILE` and `profile_in=FILE`.
- Sidecars are bounded to 1 MiB, validated as exactly the three Vorbis headers, and have no table fallback.
- DirectShow and MFT do not expose the sidecar options; their behavior remains unchanged.
- A syntactically valid but different same-rate/channel profile may not always be detectable because Mode 3 audio packets carry no independent setup fingerprint. The bridge test probes this boundary.

For default Mode 3/3+ encoding, the requested bitrate maps to the nearest supported quality index and the output WAVE metadata uses that profile's canonical average-bytes-per-second table key. The FFmpeg adapter obtains the canonical key from the bridge and updates output bitrate metadata. This prevents a high requested bitrate from becoming an unresolvable fixed-table lookup key.

Design and evidence: [MODE3-EXTERNAL-PROFILE-EXPERIMENT.md](../development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).

## Mode 1 AVI and seeking

The canonical `0x674f` AVI retains two Ogg header pages (BOS sequence 0 and sequence 1) concatenated in one unindexed `JUNK` chunk. A separate JUNK chunk contains a padding-stream page and must remain unindexed. The first indexed audio page is sequence 2.

The AVI Splitter does not deliver the unindexed BOS/header pages to the DirectShow transform. The decoder correctly rejects the original AVI rather than synthesizing setup from WAVEFORMATEX, which contains only the Mode 1 version prefix.

A test-only fixture utility, `test-data/tools/restore_mode1_avi_headers.py`, validates the header pages and CRCs, promotes the header bundle into an indexed audio chunk, and leaves the canonical corpus untouched.

- DirectShow run [52596686316](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686316) passed the full graph suite, including both restored-fixture filter variants.
- FFmpeg Linux runtime run [52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed the restored AVI decode with exact PCM alignment. The original AVI was rejected and produced no valid PCM.

Mode 1 WAVE headers are in-band. A nonzero input-side seek before the decoder consumes BOS/header pages cannot initialize a fresh decoder. The FFmpeg adapter now resets the existing decoder with zero preroll on start-seek metadata, preserving cached in-band setup. Same-context seeks after priming, nonzero output-side trims, 22050 Hz mono/high-bitrate cases, and pipe decoding passed in the Linux runtime run. Nonzero pre-initialization input-side seeks remain unsupported.

Analysis: [MODE1-AVI-MISSING-BOS-ANALYSIS.md](../development/MODE1-AVI-MISSING-BOS-ANALYSIS.md).

## CI status

Passed:

- MFT/CLI package and external-profile tests: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) — MFT/CLI job passed.
- Mode 3 bridge round-trip, external-profile validation, and canonical-rate tests: [run 52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed.
- DirectShow restored Mode 1 AVI and full graph suite: [run 52596686316](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686316) passed.
- FFmpeg Linux runtime: [run 52596686298](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686298) passed all WAV/Wave64/AVI, sidecar, seek, high-bitrate, and pipe tests.
- Upstream generated-table tests: [run 52576594448](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52576594448) passed 12/12.
- Documentation validation: [run 52598784800](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52598784800) passed.

Pending:

- Windows x64 release build covering MFT, DirectShow, and FFmpeg: [run 52596686304](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52596686304) is in progress. MFT/CLI and DirectShow jobs have passed; the portable FFmpeg package job is still building.

Remaining limitations: Mode 1 nonzero input-side seeking before in-band headers have been read; perfect detection of a different but well-formed same-format Mode 3 profile; cross-libvorbis-version sidecar compatibility and filesystem fault-injection testing are not yet qualified.
