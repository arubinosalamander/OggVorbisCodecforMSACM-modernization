# Isolated Vorbis ACM-compatibility experiment

This directory is an isolated working copy of the product components. All implementation changes for this experiment belong under `experiments/`; the production directories at the repository root remain unchanged. It is not the authoritative source tree for the root product components and is not the standalone Repair utility under `OVCM-repair/`. The duplicated sources are intentional experimental copies and must not be confused with `upstream/`, which contains selected upstream source snapshots.

## Component layout

- `src/`: RC3 libogg/libvorbis dependencies and preserved ACM reference sources.
- `mf-transform/`: Media Foundation Transform and CLI encoder/decoder.
- `directshow/`: DirectShow decoder filter.
- `ffmpeg/`: FFmpeg 9.1 integration and the shared codec bridge.
- `legacy/`: preserved original distribution material; it is not the active implementation.

The product components use the RC3 codec sources under `experiments/src/libogg` and `experiments/src/libvorbis`. The original ACM implementation under `experiments/src/vorbisacm` is reference material, not a driver to install or ship from this experiment.

Python 3.9 or newer is required for CMake configuration. At configure time, `mf-transform/tools/generate_mode3_header_table.py` extracts the original 88 Mode 2 and 88 Mode 2+ Setup Header page sequences from `src/vorbisacm/dump.inl` into a build-directory header. It validates Ogg page boundaries, lengths, and CRCs before emitting the table. Mode 3 uses the Mode 2 table; Mode 3+ uses Mode 2+. Passing `allow_legacy_fixed_headers=false` bypasses the table and regenerates headers with RC3.

The checked-in `test-data/` corpus at the repository root is shared read-only by the experiment. Do not modify or regenerate it as part of ordinary tests.

## Media Foundation Transform / CLI

Run from the repository root in a Visual Studio 2022 x64 developer environment:

```powershell
cmake -S experiments/mf-transform -B build-experiments-mf -A x64 `
  "-DOGG_SOURCE_DIR=$pwd/experiments/src/libogg" `
  "-DVORBIS_SOURCE_DIR=$pwd/experiments/src/libvorbis"
cmake --build build-experiments-mf --config Release
ctest --test-dir build-experiments-mf -C Release --output-on-failure
```

The CTest suite includes:

- `codec_roundtrip`: encode/decode coverage across the six legacy WAVE modes, supported rates, channels and quality profiles. The canonical Mode 1 AVI fixture omits its in-band BOS/header pages. This RC3-only experiment reconstructs setup pages with the same RC3 encoder so AVI Splitter can start at an audio page; the codec test compares the reconstructed bytes exactly with the original in-band headers in the Mode 1 WAVE fixture and exercises duplicate-header skipping on complete streams.
- `mode3_decode_6751_fixed`, `mode3_decode_6751_generated`, `mode3_decode_6771_fixed` and `mode3_decode_6771_generated`: both header paths decode the original Mode 3/3+ fixtures and are checked against the canonical PCM.
- `mode3_header_table_compare`: Mode 3 and Mode 3+ table ON/OFF comparisons across all 176 profiles. It requires identical generated/fixed Setup Header bytes, then decodes the same synthetic Mode 3+ stream through both paths and compares PCM.
- `ffmpeg_bridge_roundtrip`: shared codec bridge regression.
- `mft_host`: MFT COM activation, negotiation, input, output and drain.
- `vorbis_cli_help`: CLI startup smoke test.

## DirectShow

Configure with the same RC3 source paths and the pinned Microsoft DirectShow BaseClasses source:

```powershell
cmake -S experiments/directshow -B build-experiments-dshow -A x64 `
  "-DOGG_SOURCE_DIR=$pwd/experiments/src/libogg" `
  "-DVORBIS_SOURCE_DIR=$pwd/experiments/src/libvorbis" `
  "-DDIRECTSHOW_BASECLASSES_SOURCE_DIR=$pwd/external/Windows-classic-samples/Samples/Win7Samples/multimedia/directshow/baseclasses"
cmake --build build-experiments-dshow --config Release
```

Use the existing DirectShow test preparation and registration procedure documented in `docs/project/LOCAL-TEST-COMMANDS.md`, substituting the `experiments/directshow` source path and `build-experiments-dshow` build path. Tests consume the unchanged repository-root WAV/AVI fixtures.

## FFmpeg bridge

The codec bridge can be built independently on Linux or Windows:

```sh
cmake -S experiments/ffmpeg/bridge -B build-experiments-bridge \
  -DOGG_SOURCE_DIR="$PWD/experiments/src/libogg" \
  -DVORBIS_SOURCE_DIR="$PWD/experiments/src/libvorbis" \
  -DBUILD_TESTING=ON
cmake --build build-experiments-bridge --parallel
ctest --test-dir build-experiments-bridge --output-on-failure
```

The full FFmpeg integration applies the OVCM patch set to the pinned FFmpeg 9.1 source checkout. That external FFmpeg checkout is a build dependency; it is not the repository-level Vorbis `upstream/` tree and is not copied into `experiments/`.

## Relationship to other repository trees and release workflow

- `experiments/` is the isolated experimental product copy (MFT/CLI, DirectShow, FFmpeg, and RC3 codec sources). It is distinct from the root product source trees, the vendored `upstream/` snapshots, and the standalone unshipped `OVCM-repair/` utility.
- `.github/workflows/experiments-release.yml` validates/packages the experiment. Development pushes and pull requests run validation/package jobs according to changed paths; they do not publish a release.
- The `experiments-v*` tag path is the release gate. The publish job has `contents: write` and creates a draft prerelease only after all required package, corpus, FATE, and assembly gates succeed.
- The manual `workflow_dispatch` input `refresh_test_data=true` enables a separate maintenance job with `contents: write` and `actions: write`. That job regenerates the shared corpus, commits it directly to `development`, then dispatches validation again. Do not use this input for ordinary tests; it is a repository-writing operation.
- These workflow permissions do not grant the Repair utility release or package status. Repair remains excluded from all three experiment packages.

## Scope boundary

This is a non-release experiment. Do not install or register the historical ACM driver, modify `legacy/vorbis.acm`, change the root product directories, or alter the shared test corpus. A passing codec-level test does not by itself establish DirectShow graph, MFT host, or FFmpeg package compatibility; run the component-specific tests as well.

The isolated Windows x64 validation runs from `.github/workflows/experiments-mode3.yml` on changes under `experiments/` or `test-data/`. Its `build-and-test` job builds the MFT/codec/FFmpeg bridge tree and runs its full CTest suite; `directshow-build-and-test` builds both Baseline and ASC_S filters against pinned Microsoft BaseClasses, then runs the six-tag playback/decode/seek matrix and A/V-sync matrix. Both jobs use only the preserved RC3 sources under `experiments/src/` and the read-only canonical corpus under `test-data/`.

Observed Windows x64 validation: [run 52491817302](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52491817302) configured and built the isolated tree successfully, then passed all 9 CTest cases. This includes the 176-profile fixed/generated header comparison, all four Mode 3/3+ fixture decode variants, the FFmpeg bridge round-trip, MFT host test, codec round-trip matrix and CLI smoke test.
