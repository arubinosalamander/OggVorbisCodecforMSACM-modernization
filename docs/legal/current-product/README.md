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

## Common files in all four current-product ZIPs

| ZIP path | Canonical source |
|---|---|
| `LICENSE-project.txt` | `docs/legal/current-product/LICENSE` |
| `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` | `docs/legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` |
| `licenses/libogg/COPYING` | `docs/legal/current-product/libogg/COPYING` |
| `licenses/libogg/AUTHORS` | `docs/legal/current-product/libogg/AUTHORS` |
| `licenses/libvorbis/COPYING` | `docs/legal/current-product/libvorbis/COPYING` |
| `licenses/libvorbis/AUTHORS` | `docs/legal/current-product/libvorbis/AUTHORS` |

## Package-specific additions

**MFT / CLI**
- No additional license text is bundled. Microsoft VC++ 2015–2022 x64 redistributable is a runtime prerequisite and is not bundled.

**DirectShow**
- `LICENSE-DirectShow-BaseClasses-MIT.txt` — copied from the pinned Microsoft Windows-classic-samples BaseClasses `LICENSE`.

**FFmpeg**
- `LICENSE-FFmpeg-LGPLv2.1.txt` — FFmpeg's `COPYING.LGPLv2.1`.
- `FFmpeg-README.md` and `FFmpeg-LICENSE.md` — FFmpeg's own accompanying license/source information.
- `MSYS2-RUNTIME-LICENSES.txt` and `licenses/msys2/<package>/...` — inventory and license texts discovered for every bundled MSYS2 runtime package.

**OVCM Repair package (Repair + Mode Converter)**
- Includes the six common RC3/project notice files above.
- Includes the upstream libogg/libvorbis notices from `docs/legal/upstream/` because the provider-enabled Repair package builds against those vendored upstream sources.

The four codec files preserve the RC3-era Xiphophorus COPYING and AUTHORS notices. They must not be replaced with the newer upstream notices. The project-level `LICENSE` is byte-identical to the root `LICENSE`; the attribution document preserves the original ACM declaration and explicitly records the unresolved modification/distribution permission question.

The release workflow stages the common files above from this directory. Package-specific dependency notices are sourced from their respective pinned or built dependency trees, not duplicated here.

Run `python3 docs/legal/verify_bundles.py` to verify every canonical file against its authoritative source. This is a byte-identity check, not a legal opinion or a determination that distribution rights have been obtained.
