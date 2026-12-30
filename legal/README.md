# Distribution legal files

This directory is the source of package-ready legal and attribution files. Keep the two codec tracks separate:

- [`current-product/`](current-product/README.md) — existing RC3-era notices and original ACM attribution used by the root MFT/CLI, DirectShow, and FFmpeg product packages.
- [`upstream/`](upstream/README.md) — one combined `LICENSE-upstream.txt` containing both complete upstream COPYING texts, used by packages built from the independent `upstream/` workspace.

The current-product release workflow must stage only `current-product/` codec and attribution files. The upstream release workflow must stage only the single `upstream/LICENSE-upstream.txt` codec license file. Never substitute or combine the two codec notice sets.

Other dependency notices remain package-specific and are obtained from their authoritative source during packaging (for example, DirectShow BaseClasses MIT, FFmpeg LGPL, and MSYS2 runtime licenses).

Run `python legal/verify_bundles.py` to verify that all static bundle copies are byte-identical to their source originals. This check validates file identity, not legal sufficiency or distribution permission.
