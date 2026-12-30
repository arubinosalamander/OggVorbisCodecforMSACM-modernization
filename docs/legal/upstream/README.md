# Upstream codec legal files

This directory is the canonical legal-file set for packages built from the independent upstream migration workspace.

```text
upstream/
  libogg/
    COPYING
    AUTHORS
  libvorbis/
    COPYING
    AUTHORS
```

The four files are retained separately and verbatim from the imported libogg 1.3.6 and libvorbis 1.3.7 source trees. Do not combine, rename, or rewrite them. Both upstream binary packages stage the same directory structure under `licenses/`. The DirectShow package additionally includes the applicable Microsoft DirectShow BaseClasses MIT notice.
