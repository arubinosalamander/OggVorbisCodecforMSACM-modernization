# Vorbis.acm specification and behavior reproduction experiments

**Primary objective:** faithfully reproduce, characterize, and regression-test the original `Vorbis.acm` format specification and observable codec behavior. This is the repository's specification-reproduction development track. It is not itself the replacement product or a candidate release tree. This development-management separation does not determine the eventual release destination: the independently developed and validated upstream product is intended to replace the RC3-based root products after full qualification and explicit release promotion.

The preserved original ACM source, `dump.inl`, and original distribution material are reference evidence. The isolated RC3-based copies under this directory provide controlled implementations against which hypotheses can be tested without changing the current product. Experiments should establish what the original codec actually does (including legacy profile selection, Mode 1/2/3 and plus-mode header handling, Ogg packet/page behavior, decoding, timing, and edge cases), not merely demonstrate that a copied component builds.

All experimental implementation changes belong under `experiments/`; root product directories remain unchanged. This directory is distinct from:

- **Current product:** root `mf-transform/`, `directshow/`, and `ffmpeg/` trees, based on the RC3 codec baseline and improved selectively using reviewed findings.
- **Upstream migration:** repository-level `upstream/`, which upgrades libogg/libvorbis and works through RC3 compatibility gaps, especially Mode 3/3+.
- **Repair utility:** `OVCM-repair/`, a separate unshipped repair tool, not part of this track.

A finding does not automatically become a product change. Record the experiment and its evidence in the owning technical document, then state its disposition for the current product (adopted, not applicable, deferred, or rejected) with a reason and product-level test evidence. Upstream migration decisions are assessed separately. The root product remains authoritative for shipped behavior; this experiment remains authoritative only for the results of its explicitly described tests.

## Current experiment register and hand-off

| Investigation | Reproducible result / evidence | Current-product disposition |
|---|---|---|
| Mode 1/2 encoder header oracle | `mode12_header_oracle` compares Mode 1 and Mode 2 generated header pages against all 176 preserved original Mode 2/2+ profile entries. Both modes emit the pages in-band; Mode 2 additionally stores the two header pages after its eight-byte version prefix. | Adopted in the root product encoder; product round-trip and Mode 3 profile tests pass. This is header compatibility evidence, not proof of bit-identical audio packets. |
| Original Mode 3/3+ profile table | Configure-time extraction reads 88 Mode 2 and 88 Mode 2+ Setup Header page sequences from the preserved `src/vorbisacm/dump.inl`; validates Ogg page boundaries, lengths, and CRCs. The `mode3_header_table_compare` test compares fixed and RC3-generated headers over all 176 profiles and compares decoded PCM for a representative synthetic Mode 3+ stream. | The root product has its own product-side fixed/dynamic profile comparison tests. The experiment's generated table is not a runtime dependency of the root product. See [Vorbis setup and Mode 3 compatibility](../docs/development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md) and [legacy ACM format behavior](../docs/development/LEGACY-ACM-CODEC-FORMAT.md). |
| Mode 3/3+ fixture decoding | Four fixed/generated decode cases cover the `0x6751` and `0x6771` fixtures and compare output against canonical PCM. | Evidence for the tested RC3 paths and fixtures only; it does not establish every possible legacy stream or replace separate product regression gates. |
| Mode 1 AVI header delivery | The experiment's RC3-only round-trip test reconstructs missing BOS/header pages and byte-compares them with the in-band headers in the corresponding Mode 1 WAVE fixture; duplicate-header skipping is also exercised. | Do not infer that the root DirectShow/FFmpeg products accept the original unindexed AVI layout. The container/repair boundary is documented separately in [Mode 1 AVI analysis](../docs/development/MODE1-AVI-MISSING-BOS-ANALYSIS.md). |
| Six-tag codec and adapter matrix | `codec_roundtrip` covers six legacy WAVE modes, supported rates/channels/quality profiles; additional tests cover FFmpeg bridge round-trip, MFT host activation, and CLI startup. Windows x64 run [52734633502](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633502) passed all 10 CTest cases after the in-band header correction. | Experiment CI is not product release qualification. Root product CI remains the acceptance evidence for product behavior. |
| Independent six-tag decode/encode cross-check | `bridge_fixture_matrix` decodes all six original compressed-WAVE fixtures, encodes the canonical PCM source into all six modes, and decodes each generated stream. Linux run [52734633482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633482) passed the updated in-band stream matrix against FFmpeg 9.1's native Vorbis decoder and the WAV/Wave64/AVI/seek/pipe runtime checks. | Strong evidence for the tested RC3 decoder and encoder paths at 44.1 kHz stereo / quality 10; not proof of bit-identical encoding or all 88 profile combinations. |
| Original ACM all-profile runtime oracle | The process-local encoder probe accepts the legacy ACM profile index, and deterministic PCM fixtures cover all 88 tuples (4 rates × 2 channel layouts × 11 quality values). Windows run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) passed 528 historical-binary encodes and 1,056 EOF-drain decodes across all six tags and two source/destination buffer pairs, with exact frame counts. The expanded Windows run [52766704675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52766704675) also passed 534 truncated-stream decodes: all 88 profiles × six tags at 137/4,096, plus profile 32 × six tags at 4,096/4,096. | Passed for deterministic one-second fixtures. The 80%-granule truncation procedure now covers all 88 profiles and six tags, with partial PCM and no decoder failure/replay. Arbitrary PCM payload equivalence, corrupt-page/CRC recovery, other truncation boundaries, and random seeking remain separate work. |\n| Original ACM encoder and ACM Manager decoder oracle | The preserved x86 `DriverProc` encoded all six tags from canonical 44.1 kHz stereo / quality-10 PCM. The ACM Manager baseline reproduced a 2,288-frame tail loss for non-plus Mode 1/2/3 under tested small-buffer conditions. The opt-in EOF-drain variant returned exactly 529,200 frames for all six tags across eight source/destination buffer combinations. Windows run [52735164102](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735164102) passed. | The original-ACM queue-drain finding is not automatically a root-product code change. Root MFT/CLI, DirectShow, and FFmpeg have separate decoder implementations and retain their own product acceptance tests. Review any shared behavioral principle against those tests before adoption. |
| Mode-tag dispatch control | The preserved encoder tests Mode flags against the PCM `pwfxSrc`, so its Mode 2/3 header-suppression branch is not reached in normal PCM-to-Vorbis encoding. A destination-tag control exercised that branch and passed all six header layouts plus 48 exact-frame decodes across eight buffer pairs. Windows run [52736547762](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52736547762) passed. | Rejected as a compatibility behavior change: the historical `legacy/vorbis.acm` binary emits in-band headers for all six tags. Keep the control variant for diagnosis; do not promote its Mode 2/3 no-in-band layout to the current product. |

This register is a concise index, not a substitute for detailed experiment records or a claim of complete specification coverage. Unresolved behaviors must remain explicitly unverified until a controlled test and independent oracle exist.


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
- `mode12_header_oracle`: exact Mode 1/2 header reproduction across all 176 original Mode 2/2+ profiles; both modes emit in-band headers and Mode 2 also duplicates them in WAVEFORMATEX extra data.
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

The codec bridge CTest suite also contains `bridge_fixture_matrix`. It decodes all six canonical compressed-WAVE fixtures, encodes the canonical PCM source into all six modes, decodes those generated streams, and writes the PCM/WAVE artifacts for comparison with FFmpeg's independent native Vorbis decoder. The Linux FFmpeg runtime workflow runs that independent comparison for both the original fixtures and the experiment-generated streams; this is distinct from the same-implementation round-trip tests.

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

Observed Windows x64 validation: [run 52491817302](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52491817302) configured and built the isolated tree successfully, then passed all 9 CTest cases. This includes the 176-profile fixed/generated header comparison, all four Mode 3/3+ fixture decode variants, the FFmpeg bridge round-trip, MFT host test, codec round-trip matrix and CLI smoke test. The follow-up Windows x64 codec run [52725926443](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52725926443) passed all 10 CTest cases, including the new `mode12_header_oracle` test.
