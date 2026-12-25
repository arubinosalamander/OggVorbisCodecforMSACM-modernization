# Original vorbis.acm materials

This directory preserves the original vorbis.acm distribution materials as historical source/reference documents. These files are not current project-wide policies and are not automatically included in the modernization product ZIPs.

- `readme.txt` is the original Japanese documentation and the controlling source for the author's original declaration and distribution conditions.
- `readme-eng.txt` is a mechanical English translation; the Japanese original takes precedence if they differ.
- `developer.txt` is preserved as supplied with the legacy material.
- `COPYING.txt` contains the separate libVorbis license text referenced by the original README. It does not replace the original ACM author's separate distribution declaration.
- `vorbisacm.inf` and `uninstall.inf` are preserved legacy installation metadata. The active source-tree copies under `src/vorbisacm/` remain in place for the original source project.

See [`../docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md`](../docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md) for the repository's structured attribution record. Preserve original file contents; do not silently rewrite historical terms.

## Manual reference binary

If a maintainer needs to compare behavior against a manually supplied original ACM binary, place it at `.local/legacy-acm/vorbis.acm`. The entire `.local/` directory is ignored by Git. Do not commit the binary, place it in `test-data/`, or include it in any modernization release ZIP. The shared `test-data/` corpus is reserved for deterministic, redistributable test inputs consumed unchanged by all three modernized components.
