# Current RC3 product legal bundle

This directory is the authoritative source for the static license and attribution files staged in the current root-level RC3-based product packages (MFT/CLI, DirectShow, and FFmpeg).

| Bundle file | Exact source | Scope |
|---|---|---|
| `LICENSE-project.txt` | Repository-root `LICENSE` | Existing RC3-era Xiphophorus notice, retained under the existing package filename. It is not a blanket license for the repository. |
| `LICENSE-libogg.txt` | `src/libogg/COPYING` | RC3-era libogg notice. |
| `LICENSE-libvorbis.txt` | `src/libvorbis/COPYING` | RC3-era libvorbis notice. |
| `ORIGINAL-VORBIS-ACM-ATTRIBUTION.txt` | `docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md` | Original H. Mutsuki attribution and distribution-condition record. |

The copies are checked byte-for-byte by `legal/verify_bundles.py`. Keep the existing package filenames and contents stable. Do not replace these RC3-era codec notices with the newer upstream notices.

Package-specific materials that are generated or obtained during packaging remain staged separately: Microsoft DirectShow BaseClasses MIT notice, FFmpeg LGPL/source materials, and MSYS2 runtime dependency licenses. This directory does not replace those requirements.
