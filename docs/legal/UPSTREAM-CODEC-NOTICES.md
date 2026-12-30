# Upstream libogg / libvorbis copyright and license notices

Tags: SEC, MNG | Owner: `docs/legal/UPSTREAM-CODEC-NOTICES.md` | Updated: 2026-12-30

## Scope

This record applies only to the vendored codec migration workspace under `upstream/libogg/` and `upstream/libvorbis/`. It does not replace the RC3-era notices used by the original Vorbis.acm material or the current root-level OVCM-M product.

The upstream snapshots were imported from the upstream default branches and verified by path and Git blob SHA. The selected source revisions and versions are:

| Component | Upstream repository | Imported branch / commit | Source version |
|---|---|---|---|
| libogg | [xiph/ogg](https://github.com/xiph/ogg) | `main` / `06a5e0262cdc28aa4ae6797627a783b5010440f0` | 1.3.6 |
| libvorbis | [xiph/vorbis](https://github.com/xiph/vorbis) | `main` / `1b75110b5a2754ba1931d82dd83cb822b266a21d` | 1.3.7 |

The versions are confirmed by each snapshot's `configure.ac`. The upstream import record is maintained in [upstream/README.md](../../upstream/README.md). These are the selected current upstream-branch snapshots; they are not a claim that the root RC3 product has been upgraded.

## Notices to preserve

Keep each component's own upstream notice with that component. In addition to the source-tree originals, separately named distribution copies are maintained under [`legal/upstream/`](../../legal/upstream/). These are intentionally separate files, not one combined Ogg/Vorbis license:

| Component | Source license file | Separate bundle file | Copyright text in that file | Companion attribution |
|---|---|---|---|---|
| libogg | `upstream/libogg/COPYING` | `legal/upstream/libogg-COPYING.txt` | `Copyright (c) 2002, Xiph.org Foundation` | `upstream/libogg/AUTHORS`, `legal/upstream/libogg-AUTHORS.txt`, and individual source-file headers |
| libvorbis | `upstream/libvorbis/COPYING` | `legal/upstream/libvorbis-COPYING.txt` | `Copyright (c) 2002-2020 Xiph.org Foundation` | `upstream/libvorbis/AUTHORS`, `legal/upstream/libvorbis-AUTHORS.txt`, and individual source-file headers |

Both COPYING files contain the upstream BSD-style three-condition redistribution terms and disclaimer. Preserve their complete text verbatim. The README copyright summaries and individual source/header copyright ranges are also part of the imported upstream source. They are not a single repository-wide year range: for example, the libogg and libvorbis README summaries and individual files contain different historical ranges.

Do **not** mechanically replace these dates with the current year, combine the two components into one invented copyright line, or rewrite upstream source headers to match the RC3-era Xiphophorus notice. A copyright year range is not a release-version marker. Retain each upstream file's own notice as supplied by its source revision.

## Relationship to RC3 and the current product

- **Original Vorbis.acm / RC3 source lineage:** keep the original H. Mutsuki attribution and the RC3-era Xiphophorus/libVorbis notices in their existing locations. Do not replace them with the newer upstream notices.
- **Current root OVCM-M product:** continue using its existing RC3-derived libogg/libvorbis notices and package inventory. This document does not authorize changing those files or package notices.
- **Upstream migration workspace:** use the separate libogg 1.3.6 and libvorbis 1.3.7 COPYING/AUTHORS files and preserve the upstream per-file headers. The local Issue #46 changes in `upstream/libvorbis/lib/psy.c` do not transfer copyright in the surrounding upstream source to this project; keep the upstream notice and document the local change separately.

## Future distribution requirements

Before distributing an upstream-based package:

1. Include the complete `upstream/libogg/COPYING` and `upstream/libvorbis/COPYING` texts, with their corresponding source trees in source distributions.
2. For any binary distribution containing both libraries, include `legal/upstream/libogg-COPYING.txt` and `legal/upstream/libvorbis-COPYING.txt` as two distinct files (or reproduce each complete text separately in accompanying documentation). Never combine them into a generic license file. A single-codec package carries the corresponding component's notice.
3. Retain the corresponding AUTHORS files and all upstream source-file notices when distributing source; the separately named bundle copies are `libogg-AUTHORS.txt` and `libvorbis-AUTHORS.txt`.
4. Identify the exact upstream commits and any local patches in the package's source/provenance inventory.
5. Review any additional third-party code or generated data independently; these two COPYING files do not automatically cover unrelated project code, FFmpeg, DirectShow BaseClasses, original ACM-derived material, or other dependencies.
6. Do not ship the upstream workspace merely because it builds or passes tests. Product migration and distribution remain separate approval decisions.

The upstream release workflow stages the four codec files under `licenses/` in both upstream ZIPs. The DirectShow ZIP additionally carries the pinned Microsoft DirectShow BaseClasses MIT notice. The archive check requires the four upstream codec files in both ZIPs and the BaseClasses notice in the DirectShow ZIP. Both upstream CI and release packaging run `legal/verify_bundles.py` to detect drift between each track-specific bundle and its source originals.

This is a source-provenance and packaging checklist, not a legal opinion or a grant of rights beyond the upstream licenses.
