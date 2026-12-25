# Independent licensing review request — v0.1.1 preview

## Purpose

Request an independent review by a qualified open-source licensing/compliance reviewer of the exact three-package Windows x64 preview published as GitHub Release [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1).

This document is a review handoff, not a legal opinion and not a claim that the packages comply. The release is marked prerelease.

## Candidate identity

- Release tag: `v0.1.1`
- Source commit: `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`
- Architecture: Windows x64
- FFmpeg version: 9.1
- FFmpeg upstream immutable commit: `74e4393595cf2b5857f0da925c4e0dd74ea306e5`
- Release page: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1

## Exact release assets

The sizes and SHA-256 values below are reported by GitHub's Release Assets API as of 2026-12-26. The reviewer should download each linked file, independently recompute its SHA-256, and confirm it matches before beginning the review.

| Package | Size | GitHub-reported SHA-256 | Download |
|---|---:|---|---|
| `vorbis-mf-transform-x64.zip` | 487,663 bytes | `3aa314bc0d5e271ec8512021e8a2b8cd3e94bb3baa022f7317eaa0d9d4d66711` | https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/download/v0.1.1/vorbis-mf-transform-x64.zip |
| `vorbis-directshow-x64.zip` | 165,825 bytes | `e83217167e2b664ab3d0f42e94e2ab2826ab3d54808cd79e00e734b6bba34e39` | https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/download/v0.1.1/vorbis-directshow-x64.zip |
| `vorbis-ffmpeg-x64.zip` | 156,784,791 bytes | `54ca1c3ff2cec3209ab63773b6492da4fd6472d94fb6c2596a11072c16263909` | https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/download/v0.1.1/vorbis-ffmpeg-x64.zip |

These values are Release asset digests, not locally recomputed hashes. Do not rely on the Actions artifact-container digest when identifying an inner product ZIP; the workflow artifact is an outer archive containing the product ZIP.

## Current asset provenance warning — do not begin final review yet

A direct inspection of the Actions artifact ZIPs found that the three Release asset digests currently published on the v0.1.1 page exactly match the inner product ZIPs from successful master run [51812544784](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51812544784). Those package manifests identify source commit `2a0b1c4e220a054cfa59388d72dbfbff1d3706e1` and version `master`, not the v0.1.1 tag commit/version.

The tag-triggered run [51819162477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477) is building packages from the correct tag commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. Its MFT/CLI job passed and its inner product ZIP has SHA-256 `301bc04998e08a557e08bec038f7eca91c0311fbfa1d7e788a59607123ea1d06`, size 487,664 bytes, and manifest version `v0.1.1` / source commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. Structural inspection passed: 11 expected entries, no empty files or unsafe paths, and ZIP CRC valid. All three PE payloads are x64 (machine `0x8664`). The three PE payloads have different raw SHA-256 values from the corresponding files in the currently published master-run MFT ZIP: `interop_wav.exe` (master `b689ff48…`, tag `95f1592f…`), `vorbis.exe` (master `9155324b…`, tag `ef3096b1…`), and `vorbis_mf.dll` (master `2ce98aa5…`, tag `8e971b71…`). A byte-level comparison found that each pair differs only at two occurrences of the same PE build timestamp (the COFF timestamp and its duplicate embedded in `.rdata`); after zeroing those timestamp fields, each pair is byte-for-byte identical. Thus the PE payload code/data are identical after timestamp normalization, while the ZIP/manifest provenance still differs. The compare between source commits `2a0b1c4` and `ad2ebc4` shows only `BRANCH-REGISTER.md` and `PROJECT-STATUS.md` changed, with no product source changes. The FFmpeg package and FATE jobs were still in progress at the latest poll; DirectShow and assembly had not yet started.

The pinned `softprops/action-gh-release` action used by the publish job declares `overwrite_files` default `true`. If the tag workflow completes its validation and reaches publication, it is configured to replace same-named existing assets with the tag-built packages. This replacement has **not** been verified yet.

**Review hold:** do not treat the three hashes in the table above as final legal-review targets. After the tag run completes, re-fetch the Release asset metadata, download all three final ZIPs, independently recompute their hashes, and verify each `MANIFEST.json` says version `v0.1.1` and source commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. Then replace the table above with those final verified hashes and release this review packet to the independent reviewer.

## Engineering inspection of currently published assets — 2026-12-26

The currently published three ZIPs were downloaded as inner product ZIPs from their matching Actions artifact containers from master run [51812544784](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51812544784). Their inner ZIP hashes exactly match the Release asset digests in the table. Structural checks on these currently published files found:

- All three ZIP CRC checks pass; all required package files are present and non-empty; no unsafe absolute/traversal/backslash paths were found.
- MFT/CLI contains 11 files; DirectShow contains 10 files; FFmpeg contains 91 regular files (plus directory records).
- All 42 FFmpeg EXE/DLL PE files are x64. The 39 DLL files exactly match the FFmpeg manifest inventory. PE imports not supplied in the package are Windows system DLLs or Windows API-set imports.
- The FFmpeg corresponding-source archive contains 11,182 members, no .git metadata, no compiled EXE/DLL/object/library/PDB files, and no unsafe paths. Required upstream source files are present; reverse dry-run of the included OVCM patch succeeds against the included source tree.
- The FFmpeg runtime manifest lists 39 DLLs; the runtime license inventory identifies 21 MSYS2 packages, and all 32 included runtime license files are non-empty.
- FFmpeg configure recipe/log confirm --enable-shared --disable-static and --disable-gpl --disable-nonfree; the feature inventory contains the expected upstream capabilities; NOTICE includes LGPL v2.1 and replaceable-DLL language.

This is structural/provenance engineering evidence only. It is not a legal conclusion. These files are not the final v0.1.1 tag-built packages: their manifests say version master and source commit 2a0b1c4. Do not use these hashes as final reviewer targets.

## Review scope requested

1. **FFmpeg 9.1 / LGPL 2.1**
   - Inspect the actual PE import/linkage tables and confirm the shipped executables use the bundled replaceable FFmpeg shared libraries.
   - Review the complete corresponding patched FFmpeg source archive, OVCM patch, immutable upstream source attribution, configure recipe/log, LGPL text, and user notices.
   - Assess the applicable LGPL 2.1 obligations, particularly §6 and the practical DLL replacement mechanism.
   - Confirm that GPL and nonfree FFmpeg components are disabled in the distributed build.

2. **Bundled runtime dependencies**
   - Review the MSYS2/UCRT64 DLL inventory, package provenance, version/license inventory, and included license texts.
   - Review SDL2/SDL3 and all other bundled third-party components and notices.
   - Check license alternatives and exceptions for the actual distributed binaries, including GCC runtime components and packages with multiple license expressions.

3. **OVCM bridge and project components**
   - Review the project BSD 3-Clause license and the boundary between project code, libogg/libvorbis, FFmpeg, and the OVCM bridge.
   - Confirm the source and notices supplied for the bridge and modifications are sufficient.

4. **MFT/CLI and DirectShow packages**
   - Review project, libogg, libvorbis, and Microsoft DirectShow BaseClasses MIT license notices and redistribution terms.

5. **Distribution notices**
   - Review whether notices, source materials, attribution, and user-facing DLL replacement instructions are adequate and internally consistent.
   - Identify any additional written offer, relinking material, or source-delivery requirement that applies to these exact assets.

## Evidence to inspect

- Release assets linked above, not older CI artifacts.
- Repository source at commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`.
- `FFmpeg-n9.1-source.tar.gz`, `FFmpeg-OVCM-M.patch`, `FFmpeg-SOURCE.txt`, `FFmpeg-CONFIGURE.txt`, and `FFmpeg-CONFIGURE.log` inside the FFmpeg package.
- `MANIFEST.json`, `NOTICE.txt`, all `LICENSE-*.txt` files, and the MSYS2 runtime inventory/license directory inside the applicable packages.
- Coordinated tag workflow: https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477

The tag-triggered workflow was still in progress at the latest recorded poll. Its successful completion and exact package inspection must be verified independently; a release-page validation statement is not a substitute for the workflow result.

## Reviewer response requested

Please record:
- Reviewer name/organization and relevant qualifications.
- Review date.
- Exact ZIP hashes independently computed and reviewed.
- Applicable license versions/sections and findings by package/dependency.
- Whether the shared-library replacement route and corresponding-source materials satisfy the applicable obligations.
- Required remediation, if any.
- An explicit conclusion on whether these exact artifacts may be distributed under the stated notices.

If any asset changes, repeat the review against the new exact hashes. Engineering tests, automated package validation, and this request document do not constitute independent legal approval.
