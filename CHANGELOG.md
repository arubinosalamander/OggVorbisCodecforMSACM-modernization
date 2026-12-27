# Changelog

User-facing changes by version. Published releases and unpublished release candidates are labeled explicitly; internal CI runs, experiments, and repository-only maintenance are not listed unless they affect users.

## [Unreleased]

### Changed
- No user-facing changes recorded yet.

## [v0.1.1] — draft candidate (unpublished; 2026-12-27 status check)

### Added
- Three independent Windows x64 preview packages:
  - Media Foundation Transform and command-line encoder/decoder.
  - DirectShow decoder filter.
  - FFmpeg 9.1 integration with OVCM encode/decode support.
- Six legacy OVCM WAVE tags are represented: `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`.
- Package-specific installation/use documentation, manifests, notices, and applicable license/attribution files.

### Compatibility and limitations
- The original `vorbis.acm` driver is preserved as historical reference material. These packages do not replace or register a new ACM driver.
- DirectShow graph tests cover the six AVI tags and duration-normalized WAV Parser inputs. They do not establish correct time-based seeking for unchanged non-plus VBR WAVE headers whose nominal average byte rate causes the Windows WAVE Parser to estimate a shorter duration.
- FFmpeg 9.1 AVI VBR random seeking has a separate demuxer limitation; full AVI decode and header validation are tested. Do not assume that the FFmpeg seek limitation applies to DirectShow.
- This is a preview release. Review the component READMEs and known limitations before deployment.

### Planned release assets (not yet attached)
- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

GitHub currently has a draft `v0.1.1` Release with no assets attached. The `v0.1.1` tag observed on 2026-12-27 still points to `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`; the intended master source candidate is `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. This tag/source mismatch must be resolved and the full qualification completed before publication.

---

## Changelog policy

- Update `[Unreleased]` when a user-visible change is merged to the release line.
- On release, move the accumulated entries under the exact version and date; keep the GitHub Release description aligned.
- Use categories such as Added, Changed, Fixed, Removed, Security, and Compatibility/Limitations.
- Do not include internal test-run diaries, cache statistics, branch management, or unverified claims.
- Mark prereleases clearly. Never describe a CI artifact as a published release asset.
