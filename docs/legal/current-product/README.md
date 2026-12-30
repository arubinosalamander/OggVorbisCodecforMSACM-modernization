# Current-product legal bundle

Canonical package-input files for the RC3-based current OVCM-M product. This directory is self-contained for the project-level and original-code notices; component notices are kept in parallel subdirectories.

## Canonical layout

```text
current-product/
├── README.md
├── LICENSE
├── ORIGINAL-VORBIS-ACM-ATTRIBUTION.md
├── libogg/
│   ├── COPYING
│   └── AUTHORS
└── libvorbis/
    ├── COPYING
    └── AUTHORS
```

## Product inclusion inventory

| Product package | Files staged from this directory | Additional package-specific legal files |
|---|---|---|
| MFT / CLI | `LICENSE`, `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`, all four files under `libogg/` and `libvorbis/` | Microsoft VC++ 2015–2022 x64 redistributable is a prerequisite, not bundled. |
| DirectShow | Same six files | Pinned Microsoft DirectShow BaseClasses `LICENSE`, staged as `LICENSE-DirectShow-BaseClasses-MIT.txt`. |
| FFmpeg | Same six files | FFmpeg LGPLv2.1 text and source/license materials; licenses for every bundled MSYS2 runtime package under `licenses/msys2/`, plus `MSYS2-RUNTIME-LICENSES.txt`. |

The four codec files preserve the RC3-era Xiphophorus COPYING and AUTHORS notices. They must not be replaced with the newer upstream notices. The project-level `LICENSE` is the exact root `LICENSE` text; the attribution document preserves the original ACM declaration and explicitly records the unresolved modification/distribution permission question.

The release workflow copies the two root files to package root (retaining the LICENSE-project.txt package filename for compatibility) and copies `libogg/` and `libvorbis/` under package `licenses/`. Package-specific dependency notices are sourced from their respective pinned or built dependency trees, not duplicated here.

Run `python3 docs/legal/verify_bundles.py` to verify every canonical file against its authoritative source. This is a byte-identity check, not a legal opinion or a determination that distribution rights have been obtained.
