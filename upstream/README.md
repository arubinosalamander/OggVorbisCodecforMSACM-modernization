# Upstream codec migration and compatibility workspace

**Primary objective:** evaluate and integrate current upstream libogg/libvorbis as a codec upgrade while resolving compatibility gaps with the legacy RC3 OVCM formats, especially Mode 3/3+ setup reconstruction. This is not merely a source-snapshot synchronization exercise.

This is the third, independent development track alongside (1) `experiments/`, whose primary purpose is reproducing the original `Vorbis.acm` specification and observable behavior, and (2) the current root products, which remain based on RC3 and adopt reviewed compatibility improvements. This workspace tests what changes when the codec dependency is upgraded and what adapter behavior is required to preserve supported OVCM playback. The independent track boundary is a development-management rule, not a permanent product split: after complete compatibility and release qualification and explicit promotion, this upstream-based product is intended to replace the RC3-based current product in the coordinated release.

The root product source directories remain unchanged by this workspace. See the [canonical development-track definitions](../docs/development/README.md#project-objective-and-development-tracks) and the [RC3/upstream setup compatibility analysis](../docs/development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md).


## Vendored source snapshots

Retrieved from the upstream default branches and verified by comparing every
tracked file path and Git blob SHA against the corresponding upstream commit
tree. The sources are ordinary tracked files, not submodules.

| Component | Upstream repository | Branch | Commit | Files | Bytes |
|---|---|---|---|---:|---:|
| libogg | https://github.com/xiph/ogg | main | `06a5e0262cdc28aa4ae6797627a783b5010440f0` | 125 | 735,059 |
| libvorbis | https://github.com/xiph/vorbis | main | `1b75110b5a2754ba1931d82dd83cb822b266a21d` | 421 | 4,777,568 |

Import verification on 2026-12-29: 125/125 libogg blobs and 421/421
libvorbis blobs matched the selected upstream commit trees by relative path
and Git blob SHA. After that verification, `upstream/libvorbis/lib/psy.c` was
intentionally modified for Issue #46; the remaining imported source files are
unchanged. Recheck upstream `main` before refreshing these snapshots.

## Copyright and distribution notices

The imported libogg and libvorbis trees retain their own upstream `COPYING`, `AUTHORS`, README copyright summaries, and per-file headers. For binary distribution, the complete upstream product legal bundle is maintained under `../docs/legal/upstream/`: project `LICENSE`, original ACM attribution, and the four separate package-ready libogg/libvorbis COPYING and AUTHORS files. The two root-level notices are shared with current-product; the codec component notices are the imported upstream versions. All legal package inputs are managed under `docs/legal/`; no separate root-level `legal/` tree or combined license file is used. `../docs/legal/verify_bundles.py` verifies each file byte-for-byte against its source-tree counterpart. Do not replace these with the RC3-era notices used by the root product, and do not normalize upstream copyright years. The exact imported revisions, notice texts, and future package requirements are recorded in [the upstream codec notice inventory](../docs/legal/UPSTREAM-CODEC-NOTICES.md) and [the upstream package inclusion inventory](../docs/legal/upstream/README.md). No upstream distribution or root-product migration is authorized by this documentation.

## Local Vorbis changes

Issue #46 fixes were applied only inside `upstream/libvorbis`:

- Cast the three Bark-frequency expressions before passing them to `toBARK`.
- Promote the channel-count multiplication to `size_t` before allocating the
  four per-channel work buffers and before the corresponding `memset` size.
- Add `high_rate_vorbis_regression`, which drives the upstream encoder API at
  96 kHz and 192 kHz and verifies that Ogg pages are emitted.

The imported upstream sources remain separate from the RC3 production codec.

## Compatibility adapter preparation

The upstream MFT/CLI adapter now carries the compatibility behavior established
in the Issue #38 investigation:

- The decoder drains upstream synthesis output after each audio packet and
  buffers PCM until the Ogg page granule position is known. This avoids the
  RC3-era assumption that synthesis PCM is released only at the same points.
- Mode 1 uses its original in-band RC3 headers; it does not synthesize a
  replacement setup with the upstream encoder.
- Mode 3/3+ uses a table generated at build time by the vendored upstream
  libvorbis encoder (configure.ac version 1.3.7): 88 supported profiles and
  88 unique setup-header blobs. The generator compiles against the upstream
  libvorbis targets and validates each generated header with the upstream
  synthesis decoder.
- The original RC3 table is preserved separately in
  `legacy_mode3_headers_rc3.generated.h` as a distinct legacy compatibility
  generation. It must remain selectable independently of the default current-
  upstream table; the existing `--rc3-table` fixture probe demonstrates the
  RC3 decode path but does not, by itself, implement the complete file-level
  generation-identity contract.
- CTest covers the 96/192 kHz encoder regression, all 88 current-upstream
  Mode 3 profiles, both legacy RC3 Mode 3/3+ PCM fixtures, and codec round trips.

The initial direct-link build exposed three adapter regressions
(`codec_roundtrip`, `ffmpeg_bridge_roundtrip`, and `mft_host`). The
compatibility adapter changes above are the follow-up fixes; their validation
is tracked by the Windows x64 workflow rather than assumed from source review.

## Build preparation

The top-level `CMakeLists.txt` builds libogg first, then libvorbis, and then
the MFT/CLI adapter against the upstream CMake targets. It also provides an
opt-in DirectShow build because Microsoft DirectShow BaseClasses are an
external prerequisite.

Windows x64 / Visual Studio 2022:

```powershell
cmake -S upstream -B build-upstream -A x64 -DBUILD_TESTING=ON
cmake --build build-upstream --config Release
ctest --test-dir build-upstream -C Release --output-on-failure
```

To include DirectShow, configure with
`-DOVCM_BUILD_DIRECTSHOW=ON` and supply
`DIRECTSHOW_BASECLASSES_SOURCE_DIR` (or the include and library paths).
The FFmpeg bridge is built as part of the MFT project; the FFmpeg 9.1
source-patching/package workflow remains a separate integration step.

## Compatibility boundary and Mode 3 table identity

The upstream codec libraries are not a drop-in replacement for the RC3
current-product baseline. Mode 1 must consume its authoritative in-band RC3
headers. For Mode 3/3+, the upstream successor uses a fixed table generated
from the vendored upstream libvorbis source as its default generation, while
the RC3-derived table remains a separate legacy compatibility generation.
The two tables are not interchangeable and must be selected by explicit
generation identity / compatibility option, not by silently substituting one
for the other.

The agreed decode contract is to inspect the generation identifier together
with the media format/header data, then resolve the matching immutable table:
RC3, the current upstream generation, or a later registered generation. A
missing identifier follows the defined legacy-file rule; an unknown identifier
or contradictory file data is rejected rather than guessed. Setup/header
digests and profile fields are validation evidence, not a substitute for the
generation catalog. The exact identifier encoding and container storage are
still implementation details to be finalized.

**Implementation boundary:** the current workspace has the build-generated
upstream 88-profile table and a separate RC3 legacy decode fixture/probe path.
Those tests establish table generation and the RC3 fixture route, but do not
yet establish complete user-facing table switching plus automatic file-level
identity/data classification. Keep that gap visible in the project hand-off;
do not describe the architecture as absent or the implementation as complete.


## Final compatibility validation recorded for Issue #38

The selected vendored snapshots were built and exercised on Windows x64 with
the OVCM adapters. The final recorded gates are:

- Upstream compatibility workflow
  [52451598138](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598138):
  core CTest 8/8, DirectShow graph regression 49/49, and DirectShow A/V
  synchronization 12/12; workflow succeeded.
- Coordinated product workflow
  [52451598141](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598141):
  MFT/CLI CTest 8/8, DirectShow CTest 63/63, FFmpeg bridge CTest 3/3,
  release assembly passed, and the independent PCM-fidelity gate passed for
  all six legacy WAVE tags in packaged MFT and FFmpeg decoders.
- Each fidelity case produced 529,200 frames. MFT RMSE was 0.816117
  (max absolute error 1; correlation 0.999999996527); FFmpeg RMSE was
  0.816134 (max absolute error 1; correlation 0.999999996528).

These results validate the tested adapter and fixture paths. They do not mean
that unmodified standalone players can directly demux the proprietary OVCM
WAVE container. That separately reported player-matrix discrepancy remains
a distinct investigation.

The original imported-file equivalence check is Git blob/path identity
(125/125 libogg and 421/421 libvorbis). No archive checksum was retained.
The local Issue #46 safety patch in `upstream/libvorbis/lib/psy.c` is an
intentional post-import modification and must be considered separately when
re-verifying the original upstream snapshot.

## Experimental external Mode 3 profile sidecar

The approved external-profile experiment is documented in
[`docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md`](../docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md).
It keeps this workspace's generated upstream profile table as the default.
The product `vorbis.exe` CLI and FFmpeg 9.1 adapter implement the explicit file-I/O sidecar path: they export/import the exact complete three-header Vorbis Ogg-page bundle and bypass table lookup only when requested. The sidecar is the profile itself, not an identifier or a table. This upstream workspace remains a table-generation and compatibility-test workspace; it does not expose its own sidecar CLI options. Its generated upstream table remains the default for upstream tests. DirectShow and MFT do not use sidecars.
