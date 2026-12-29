# Upstream source workspace

This directory is an isolated workspace for the current upstream Ogg/Vorbis
implementation and the OVCM adapters built against it. The product source
directories at the repository root remain unchanged and continue to represent
the RC3 production baseline.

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

## Local Vorbis changes

Issue #46 fixes were applied only inside `upstream/libvorbis`:

- Cast the three Bark-frequency expressions before passing them to `toBARK`.
- Promote the channel-count multiplication to `size_t` before allocating the
  four per-channel work buffers and before the corresponding `memset` size.
- Add `high_rate_vorbis_regression`, which drives the upstream encoder API at
  96 kHz and 192 kHz and verifies that Ogg pages are emitted.

The imported upstream sources remain separate from the RC3 production codec.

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

## Compatibility boundary

The upstream codec libraries are not a drop-in replacement for the RC3
production baseline. In particular, Mode 1 must consume its authoritative
in-band RC3 headers, and Mode 3/3+ must use the exact legacy RC3 setup-header
data rather than newly generated upstream setup headers. Do not change the
root-level product dependencies until the isolated upstream compatibility
and regression gates pass.
