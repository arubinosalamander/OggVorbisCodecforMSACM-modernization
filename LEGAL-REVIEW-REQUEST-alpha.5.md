# Independent licensing review request — Alpha 5 candidate

## Purpose

Request an independent review by a qualified open-source licensing/compliance reviewer before public distribution of the Alpha 5 three-package Windows x64 release. This document is a review handoff, not a legal opinion or a claim that the packages comply.

## Exact packages currently available for review

These are the end-user ZIPs extracted from coordinated GitHub Actions run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577). All three manifests identify source commit `11dc910183c06b6549437b52fa73774e4ed7d2b8`, version field `ffmpeg-integration`, and Windows x64. The product-source delta audit from that commit to the current candidate found no product source, package staging, FFmpeg patch, or test implementation changes; it found documentation changes and a two-line `workflow_dispatch` addition to the coordinated workflow only. A final tag-triggered run is still required to establish exact release-tag provenance.

| Package | Size | SHA-256 |
|---|---:|---|
| `vorbis-mf-transform-x64.zip` | 487,673 bytes | `0ab5781414f5b6042f80e6186b61d8a3285cd02c659fe1664df183da035638f7` |
| `vorbis-directshow-x64.zip` | 165,835 bytes | `9bb2af38fec4f6a0e24179725bca2efd2aad5941e23f390ce263f1b127f92cc7` |
| `vorbis-ffmpeg-x64.zip` | 156,783,408 bytes | `53643f7c2eec476bd9ae95acc9cad09149650cfd5c90a765c8b03ff6f4df5d65` |

The downloaded CI artifact containers were also checked; the three inner end-user ZIPs each passed ZIP CRC validation. These hashes identify the inner ZIPs, not the outer workflow-artifact download wrappers.

## Review scope requested

1. **FFmpeg / LGPL 2.1**
   - Review the FFmpeg 9.1 shared-library build and the actual PE import/linkage evidence.
   - Review the exact corresponding patched FFmpeg source archive, OVCM patch, source attribution, configure recipe/log, LGPL text, and user notices.
   - Assess whether the delivered source and replaceable shared-library arrangement satisfy the applicable LGPL 2.1 obligations for this distribution.
2. **Bundled runtime dependencies**
   - Review the package's MSYS2/UCRT64 runtime DLL inventory, package provenance, version/license inventory, and included license texts.
   - Review SDL2 and any other bundled third-party components and notices.
3. **OVCM bridge and project components**
   - Review project license declarations and the boundary between project code, libogg/libvorbis, FFmpeg, and the bridge.
4. **MFT/CLI and DirectShow packages**
   - Review project, libogg, libvorbis, and Microsoft DirectShow BaseClasses license notices and redistribution terms.
5. **Distribution notices**
   - Review whether notices, source offer/materials, and package contents are adequate and internally consistent.

## Evidence and boundaries

- Coordinated validation: run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577).
- Source commit: `11dc910183c06b6549437b52fa73774e4ed7d2b8`.
- FFmpeg upstream commit: `74e4393595cf2b5857f0da925c4e0dd74ea306e5` (FFmpeg 9.1).
- The FFmpeg ZIP contains `FFmpeg-n9.1-source.tar.gz`, `FFmpeg-OVCM-M.patch`, configure materials, license text, and runtime license inventory.
- The packages are prerelease candidates, not published release assets.
- A successful engineering build or this packet does not establish legal compliance.

## Reviewer response requested

Please record reviewer name/organization and qualifications, review date, the exact ZIP hashes reviewed, applicable license versions/sections, findings by package, required remediation, and an explicit conclusion on whether the reviewed artifacts may be distributed under the stated notices. If the candidate changes, repeat review against the new exact ZIP hashes.
