# Upstream codec license bundle

This directory contains separately named, distribution-ready copies of the notices for the two vendored upstream codec components. These files are intentionally separate; do not merge them into one generic Ogg/Vorbis license file.

| Bundle file | Verbatim source | Applies to |
|---|---|---|
| `libogg-COPYING.txt` | `../libogg/COPYING` | Upstream libogg 1.3.6 |
| `libvorbis-COPYING.txt` | `../libvorbis/COPYING` | Upstream libvorbis 1.3.7 |
| `libogg-AUTHORS.txt` | `../libogg/AUTHORS` | Upstream libogg contributor attribution |
| `libvorbis-AUTHORS.txt` | `../libvorbis/AUTHORS` | Upstream libvorbis contributor attribution |

The COPYING files are exact standalone copies of their corresponding upstream files. Keep each file's full copyright statement, redistribution conditions, and disclaimer intact. The AUTHORS files are kept separate from the license texts and from each other.

## Packaging rule

Any future binary package that contains code from both libraries must include **both** COPYING files as distinct files in its accompanying license/notice directory (or reproduce both complete texts separately in its documentation). Include the AUTHORS files as attribution material when shipping the corresponding upstream source tree. A package containing only one codec need include only the notice applicable to that codec, subject to the exact shipped dependency inventory.

Do not substitute the RC3-era Xiphophorus notice, do not rename these files to a single `LICENSE.txt`, and do not edit their copyright years. If either upstream snapshot changes, refresh the corresponding bundle copy from its component source and verify byte identity before packaging.

These bundle files do not cover the OVCM adapter, FFmpeg, DirectShow BaseClasses, original ACM-derived material, or unrelated dependencies. Review and package those notices independently.
