# Ogg Vorbis Codec Modernization — coordinated three-product preview

This is a **Windows x64 preview** of three independently installable Ogg Vorbis integrations. The packages are built and qualified as one coordinated release set, but each package targets a different host integration. Install only the package you need.

## Downloads

- **`vorbis-mf-transform-x64.zip` — Media Foundation Transform / CLI:** Media Foundation decoder integration and command-line tools. See the package README for prerequisites, installation, and removal.
- **`vorbis-directshow-x64.zip` — DirectShow:** baseline and ASC_S filters, independently selectable. See the package README for registration, selection, and removal.
- **`vorbis-ffmpeg-x64.zip` — FFmpeg 9.1:** portable FFmpeg tools with OVCM integration and the required shared runtime. See the package README for usage and runtime details.

All packages target **Windows x64**. They are separate ZIPs, not a combined installer. Follow the README included in the selected ZIP; do not copy DLLs between packages or register a filter unless you intend to use that DirectShow integration.

## Supported and validated scope

The release contains the three products listed above. The release qualification checks the exact tagged source revision, builds and tests all three packages, runs the configured FFmpeg FATE suite, and verifies that the three ZIPs have matching version/source/architecture metadata and the required package contents.

Validation results apply only to the tests run for this exact release candidate. They do not imply universal compatibility with every media player, capture device, Windows configuration, or third-party codec environment.

## Known limitations and deferred acceptance

- Physical FFplay speaker/backend playback and live network-input acceptance are not claimed.
- DirectShow physical capture-device acceptance and universal third-party player compatibility are not claimed.
- Seeking behavior is host- and container-dependent. FFmpeg AVI random-seek behavior and DirectShow graph seeking are separate paths; consult the package documentation for known boundaries.
- Unchanged non-plus VBR WAVE headers may cause the Windows WAVE Parser to estimate an incorrect duration. This is a parser/metadata limitation, not a claim that the canonical test corpus was rewritten.

## Source, attribution, and notices

The three packages are produced from the same release tag and source commit. The FFmpeg ZIP includes the corresponding patched FFmpeg 9.1 source, OVCM patch/configuration provenance, and dependency license materials. Each package includes its applicable project, codec, and dependency notices. The historical `vorbis.acm` driver is reference material and is not included as a modernization product.

No independent legal opinion or blanket compliance certification is represented by engineering or CI results. Retain and review the license and attribution files included in each package.

## Installation and support boundary

Extract the selected ZIP and follow its included README. The packages are intended for technically capable Windows x64 users familiar with the corresponding Media Foundation, DirectShow, or FFmpeg host environment. Back up relevant configuration before changing registrations or runtime DLLs.
