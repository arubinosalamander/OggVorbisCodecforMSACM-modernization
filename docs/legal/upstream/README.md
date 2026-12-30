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

## Product inclusion inventory

| Product package | Files staged from this directory | Additional package-specific legal files |
|---|---|---|
| Upstream MFT / CLI | All four files under `libogg/` and `libvorbis/` | None currently staged beyond the codec notices. |
| Upstream DirectShow | Same four files | Pinned Microsoft DirectShow BaseClasses `LICENSE`, staged as `licenses/LICENSE-DirectShow-BaseClasses-MIT.txt`. |

Each COPYING and AUTHORS file is retained separately and byte-identically from its corresponding imported source tree. The libogg and libvorbis notices are not interchangeable with the RC3-era current-product notices. Do not concatenate, rename, rewrite, or omit the AUTHORS files.

The upstream release workflow copies these two component directories under package `licenses/`. Run `python3 docs/legal/verify_bundles.py` to verify every canonical file against the imported source tree. This check establishes byte identity only; upstream product migration and distribution still require separate approval.
