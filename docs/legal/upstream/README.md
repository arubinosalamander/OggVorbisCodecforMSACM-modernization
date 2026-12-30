# Upstream legal bundle

Canonical package-input files for the future upstream-backed OVCM-M product. This bundle mirrors the complete current-product legal directory structure: project-level license, original ACM attribution, and separate libogg/libvorbis component notices. The component notices are from the imported upstream snapshots, not the RC3-era copies.

## Canonical layout

```text
upstream/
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

## Common files in both upstream ZIPs

| ZIP path | Canonical source |
|---|---|
| `LICENSE-project.txt` | `docs/legal/upstream/LICENSE` |
| `ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` | `docs/legal/upstream/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` |
| `licenses/libogg/COPYING` | `docs/legal/upstream/libogg/COPYING` |
| `licenses/libogg/AUTHORS` | `docs/legal/upstream/libogg/AUTHORS` |
| `licenses/libvorbis/COPYING` | `docs/legal/upstream/libvorbis/COPYING` |
| `licenses/libvorbis/AUTHORS` | `docs/legal/upstream/libvorbis/AUTHORS` |

The project-level `LICENSE` is currently byte-identical to the repository root `LICENSE`. The original ACM attribution is included because the upstream track is intended to replace the current product, not to discard the original codec's provenance or distribution-condition record. These two files are intentionally the same across both product tracks; the codec component notices differ by source revision.

## Package-specific additions

**Upstream MFT / CLI**
- No additional dependency license text is currently staged beyond the six common files above.

**Upstream DirectShow**
- `licenses/LICENSE-DirectShow-BaseClasses-MIT.txt` — copied from the pinned Microsoft Windows-classic-samples BaseClasses `LICENSE`.

Each COPYING and AUTHORS file is retained separately and byte-identically from its corresponding imported source tree. Do not concatenate, rename, rewrite, or omit the AUTHORS files.

The upstream release workflow stages all six common files from this directory and validates their presence in both ZIPs. Run `python3 docs/legal/verify_bundles.py` to verify every canonical file against its authoritative source. This check establishes byte identity only; it does not establish distribution permission or legal compliance.
