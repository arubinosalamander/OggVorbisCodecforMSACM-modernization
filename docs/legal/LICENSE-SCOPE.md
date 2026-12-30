# License scope and notice map

This document records where the repository's existing license texts originate and how they are used in the source tree and release packages. It is an engineering inventory, not an independent legal opinion or a determination that every file has been fully reviewed.

## Canonical legal-file management

All legal records and package-input files are managed under `docs/legal/`. The two distribution tracks use the same component layout:

- `docs/legal/current-product/` is the complete canonical input set for the RC3-based product: `LICENSE`, `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`, and `libogg/{COPYING, AUTHORS}` plus `libvorbis/{COPYING, AUTHORS}`.
- `docs/legal/upstream/` mirrors the complete current-product layout: `LICENSE`, `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`, and `libogg/{COPYING, AUTHORS}` plus `libvorbis/{COPYING, AUTHORS}`. The project-level LICENSE and original ACM attribution are carried over verbatim because upstream is the planned replacement product; only the codec component notices differ.
- Each component's COPYING and AUTHORS remain separate, unchanged files. No consolidated or synthesized license is created.
- The README in each product folder inventories the exact package inclusions and package-specific additions. `docs/legal/verify_bundles.py` verifies every canonical file byte-for-byte against its authoritative source and checks the exact component-folder contents.
- Product release staging takes its project/ACM and codec notices only from `docs/legal/current-product/`; upstream release staging takes its codec notices only from `docs/legal/upstream/`.

DirectShow BaseClasses, FFmpeg, and MSYS2 runtime licenses are package-specific additions staged from the pinned or built dependency source. The current-product inventory identifies which packages receive each addition.

## Repository license files

| Path | Text / origin | Known role | Important limitation |
|---|---|---|---|
| `LICENSE` | Xiphophorus BSD-style license, copyright (c) 2001 | Root-level copy of the Xiphophorus notice used by the bundled Vorbis/Ogg source. | Do not describe this file as proving that every repository file is BSD-licensed. |
| `src/libogg/COPYING` | Same Xiphophorus text | License notice retained with the libogg source. | Keep with the corresponding source. |
| `src/libvorbis/COPYING` | Same Xiphophorus text | License notice retained with the libvorbis source. | Keep with the corresponding source. |
| `upstream/libogg/COPYING` and `upstream/libvorbis/COPYING` | Separate upstream BSD-style notices for libogg 1.3.6 and libvorbis 1.3.7; their copyright statements differ from the RC3-era Xiphophorus text. | Notices for the independently vendored `upstream/` migration workspace only. | Preserve each complete COPYING file, AUTHORS file, and per-file header verbatim in the source trees; the binary-package copies are `docs/legal/upstream/libogg/{COPYING, AUTHORS}` and `docs/legal/upstream/libvorbis/{COPYING, AUTHORS}`, never the RC3 bundle. See [Upstream codec notices](UPSTREAM-CODEC-NOTICES.md). |
| `legacy/COPYING.txt` | Byte-identical Xiphophorus text | Historical copy referenced by the original ACM `readme.txt`. | Preserve the legacy filename and location so the original documentation's reference remains meaningful. |
| `docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` | Summary of the original Japanese `legacy/readme.txt` declaration | Records H. Mutsuki's separate 2001 ACM copyright and original freeware/unmodified-content distribution condition. | The original declaration does not identify itself as BSD, MIT, or LGPL. Do not relabel it. |
| `docs/legal/OVCM-M-AND-REPAIR-AUTHORSHIP.md` | Project development-credit and provenance record | Records ChatGPT as AI-assisted implementation and NARO as project developer/maintainer for OVCM-M and OVCM-Repair. | Development credit is not a copyright assignment, legal authorship determination, license grant, or proof of exclusive ownership. |

## Component and release-package notices

- **Original ACM source:** retain the original Japanese declaration and the accompanying libVorbis notice. The original Japanese README is the controlling source where the mechanical English translation differs.
- **OVCM-M modernization:** use the project-level development credit recorded in [OVCM-M and Repair authorship](OVCM-M-AND-REPAIR-AUTHORSHIP.md). Keep it separate from legal copyright and license statements. Source-derived portions, profile data, and third-party components retain their respective provenance and terms.
- **OVCM-Repair:** its own development credit is ChatGPT (AI-assisted implementation) / NARO (project developer and maintainer). Repair is currently unshipped and excluded from product packages. Any future distribution requires a separate source/data provenance and license review.
- **Original ACM / RC3 current product:** retain the existing RC3-era Xiphophorus/libVorbis notices and original H. Mutsuki attribution in their current locations; do not replace them with the newer upstream notices.
- **Upstream migration workspace:** retain the separate upstream libogg 1.3.6 and libvorbis 1.3.7 `COPYING` / `AUTHORS` files and each imported source file's own copyright header. The exact upstream notice texts and future distribution checklist are in [Upstream codec notices](UPSTREAM-CODEC-NOTICES.md); the package-ready files are maintained under `docs/legal/upstream/`. The root product package inventory is not changed by this upstream record.
- **FFmpeg:** its release package must retain the applicable LGPL notice, corresponding-source materials, and license inventory for bundled runtime dependencies. The package validator and release workflow define the actual staged files.
- **DirectShow:** the release package includes the Microsoft DirectShow BaseClasses MIT notice because the filter statically incorporates BaseClasses code. Keep this notice in the package; do not infer that it applies to unrelated repository files.
- **Media Foundation Transform / CLI:** retain the project, libogg, libvorbis, and original ACM attribution notices required by the package staging and validation rules.

The current-product package requirements are enforced by `.github/workflows/product-release.yml` and `.github/scripts/verify_release_packages.py`; upstream package requirements are enforced by `.github/workflows/upstream-release.yml`. Update these workflows and the two product-folder inventories together when a package's code or dependency inventory changes.

## Maintenance rules

1. Do not treat the root `LICENSE` as a repository-wide blanket license without a source-level ownership audit.
2. Keep original copyright headers and upstream license files with their respective source trees. Do not normalize copyright years across RC3 and upstream snapshots.
3. Keep the legacy `COPYING.txt` because the original Japanese README refers to that filename.
4. Preserve the original ACM declaration separately from the Xiphophorus license text.
5. For each newly bundled dependency, record its exact version, source, license text, and affected package before release.
6. Treat ChatGPT / NARO as a development-credit line, not as a conclusive copyright-ownership statement.
7. Do not claim that the original ACM modification/distribution permission has been resolved. The original attribution record expressly identifies the unmodified-content condition; obtain appropriate permission or legal review before relying on a distribution basis for modified ACM-derived material.
8. If ownership or license scope is uncertain, mark it unresolved and obtain appropriate review; do not guess or silently broaden a license grant.
