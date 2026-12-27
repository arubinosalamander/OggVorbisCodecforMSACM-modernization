# Changelog

User-facing changes by version. Published releases and unpublished release candidates are labeled explicitly; internal CI runs, experiments, and repository-only maintenance are not listed unless they affect users.

## [Unreleased]

### Changed
- No user-facing changes recorded yet.

## [v0.1.1] — 2026-12-27 (prerelease)

### Added
- Three independent Windows x64 preview packages:
  - Media Foundation Transform and command-line encoder/decoder.
  - DirectShow baseline and ASC_S decoder filters, independently selectable.
  - FFmpeg 9.1 integration with OVCM encode/decode support.
- Six legacy OVCM WAVE tags are represented: `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`.
- Package-specific installation/use documentation, manifests, notices, and applicable license/attribution files.

### Compatibility and limitations
- The original `vorbis.acm` driver is preserved as historical reference material. These packages do not replace or register a new ACM driver.
- DirectShow graph tests cover the six AVI tags and duration-normalized WAV Parser inputs. They do not establish correct time-based seeking for unchanged non-plus VBR WAVE headers whose nominal average byte rate causes the Windows WAVE Parser to estimate a shorter duration.
- FFmpeg 9.1 AVI VBR random seeking has a separate demuxer limitation; full AVI decode and header validation are tested. Do not assume that the FFmpeg seek limitation applies to DirectShow.
- This is a preview release. Review the component READMEs and known limitations before deployment.

### Release assets
- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

[GitHub Release v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) is published as a prerelease with all three Windows x64 packages. The release tag points to `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.

---

## Changelog policy

- Maintain `docs/development/CHMEMO.md` throughout development as the working record of user-visible changes; update it as changes are implemented or their behavior/limitations become clearer.
- Before release-candidate validation, review CHMEMO and transfer the complete, user-relevant contents into a versioned candidate section here. Do not wait until after tagging or publication to create the versioned entry.
- Label the entry explicitly as a release candidate until publication is complete. Do not claim that assets are attached or that a release is published before those facts are verified.
- If candidate validation fails or the candidate changes, update CHMEMO and regenerate/revise the versioned candidate entry from it before rerunning the applicable checks. Keep both documents synchronized with the actual candidate.
- After successful publication, reconcile the version, date, prerelease status, tag, release notes, and actual assets against GitHub. Then clear the completed entries in CHMEMO for the next development cycle.
- Use categories such as Added, Changed, Fixed, Removed, Security, and Compatibility/Limitations.
- Do not include internal test-run diaries, cache statistics, branch management, or unverified claims.
- Mark prereleases clearly. Never describe a CI artifact as a published release asset.
