# Upstream legal bundle

The upstream distribution carries one codec license file: `LICENSE-upstream.txt`. It contains the complete upstream libogg 1.3.6 COPYING text followed by the complete upstream libvorbis 1.3.7 COPYING text, each preserved verbatim and clearly separated within the same file.

The original `COPYING` and `AUTHORS` files remain in their respective vendored source trees. The AUTHORS lists are not split out as separate binary-package license files. Source distributions retain the original upstream trees and their per-file notices.

The DirectShow package additionally includes the separately applicable Microsoft DirectShow BaseClasses MIT notice. This bundle does not cover unrelated OVCM adapter code, original ACM-derived material, FFmpeg, or other dependencies.

Run `python legal/verify_bundles.py` to check the single combined file against both source COPYING files and to verify the unchanged current-product bundle.
