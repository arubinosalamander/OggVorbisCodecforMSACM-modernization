# Upstream legal bundle

This directory is the authoritative source for the codec copyright/license and contributor-attribution files staged in future packages built from the independent `upstream/` workspace.

| Bundle file | Exact source | Scope |
|---|---|---|
| `libogg-COPYING.txt` | `upstream/libogg/COPYING` | Upstream libogg 1.3.6 notice. |
| `libvorbis-COPYING.txt` | `upstream/libvorbis/COPYING` | Upstream libvorbis 1.3.7 notice. |
| `libogg-AUTHORS.txt` | `upstream/libogg/AUTHORS` | Upstream libogg contributor attribution. |
| `libvorbis-AUTHORS.txt` | `upstream/libvorbis/AUTHORS` | Upstream libvorbis contributor attribution. |

Keep the two COPYING files distinct and verbatim. Never substitute the RC3-era Xiphophorus notices from `legal/current-product/`. The copies are checked byte-for-byte by `legal/verify_bundles.py`.

These files cover only the two upstream codec components. The upstream DirectShow package separately includes the pinned Microsoft DirectShow BaseClasses MIT notice obtained from that source checkout. Other components and dependencies require their own applicable notices; neither codec COPYING file grants rights to unrelated OVCM adapter or original ACM-derived material.
