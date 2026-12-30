# Current product legal files

This directory is the canonical legal-file set for the RC3-based current product.

```text
current-product/
  LICENSE-project.txt
  ORIGINAL-VORBIS-ACM-ATTRIBUTION.txt
  libogg/
    COPYING
    AUTHORS
  libvorbis/
    COPYING
    AUTHORS
```

The libogg and libvorbis files retain the RC3-era Xiphophorus notices and contributor attribution. The project license and original ACM attribution remain separate because they cover different provenance and terms. These files are staged by the current-product package workflow and verified byte-for-byte by `docs/legal/verify_bundles.py`.
