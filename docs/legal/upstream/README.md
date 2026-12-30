# Upstream legal bundle

Canonical package-input files for binary packages built from the independent `upstream/` migration workspace. This bundle is intentionally parallel to `docs/legal/current-product/`, with the same codec component directory structure.

## Canonical layout

```text
upstream/
├── README.md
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
| `licenses/libogg/COPYING` | `docs/legal/upstream/libogg/COPYING` |
| `licenses/libogg/AUTHORS` | `docs/legal/upstream/libogg/AUTHORS` |
| `licenses/libvorbis/COPYING` | `docs/legal/upstream/libvorbis/COPYING` |
| `licenses/libvorbis/AUTHORS` | `docs/legal/upstream/libvorbis/AUTHORS` |

## Package-specific additions

**Upstream MFT / CLI**
- No additional license text is currently staged beyond the four codec files above.

**Upstream DirectShow**
- `licenses/LICENSE-DirectShow-BaseClasses-MIT.txt` — copied from the pinned Microsoft Windows-classic-samples BaseClasses `LICENSE`.

Each COPYING and AUTHORS file is retained separately and byte-identically from its corresponding imported source tree. The libogg and libvorbis notices are not interchangeable with the RC3-era current-product notices. Do not concatenate, rename, rewrite, or omit the AUTHORS files.

The upstream release workflow copies these two component directories under package `licenses/`. Run `python3 docs/legal/verify_bundles.py` to verify every canonical file against the imported source tree. This check establishes byte identity only; upstream product migration and distribution still require separate approval.
