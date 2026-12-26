# Original vorbis.acm materials

This directory preserves the original vorbis.acm distribution materials as historical source/reference documents. These files are not current project-wide policies and are not automatically included in the modernization product ZIPs.

- `readme.txt` is the original Japanese documentation and the controlling source for the author's original declaration and distribution conditions.
- `readme-eng.txt` is a mechanical English translation; the Japanese original takes precedence if they differ.
- `developer.txt` is preserved as supplied with the legacy material.
- `COPYING.txt` contains the separate libVorbis license text referenced by the original README. It does not replace the original ACM author's separate distribution declaration.
- `vorbis.acm` is the user-supplied original ACM binary, preserved here for historical/reference comparison. It is not used by the modernized products and is not included in release ZIPs.
- `vorbisacm.inf` and `uninstall.inf` are preserved legacy installation metadata. The active source-tree copies under `src/vorbisacm/` remain in place for the original source project.

See [`../docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`](../docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md) for the repository's structured attribution record. Preserve original file contents; do not silently rewrite historical terms.

## Binary handling

`vorbis.acm` is retained in this directory as a reference artifact. Keep it separate from `test-data/` and from all modernization release staging/package manifests. Do not replace it with a rebuilt binary; preserve the supplied original for reproducible comparisons.
