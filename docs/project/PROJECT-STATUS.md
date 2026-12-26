# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-27

## Current integration target

- Working branch: `development`.
- Promotion target: PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) into `master`.
- PR head: `a3351b85524c034b9ea293903adcc259b1935ad6`; GitHub reports the PR open, non-draft, and mergeable/clean. Do not merge until explicitly authorized.
- Product scope for this promotion: Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1.
- The original `vorbis.acm` is reference-only. ACM implementation, ACM seek experiments, and WMP-specific manual testing are deferred to a later phase and are not acceptance gates for PR #19.
- Security hardening, dependency upgrades, and additional features are follow-on branch work after this integration candidate is promoted.
- Do not install/register/package an ACM driver. Do not modify `legacy/vorbis.acm` or canonical `test-data/` fixtures. Do not publish, tag, or replace release assets as part of this promotion.

## Current-head checks

| Check | Current result | Notes |
|---|---|---|
| Documentation check | Passed | PR run [51967857421](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967857421). |
| Tone-validator self-test | Passed | PR run [51967857347](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967857347). |
| CodeQL | Passed | Latest-head run [51968397170](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968397170): C/C++, Python, and Actions analyses succeeded. |
| Coordinated Windows x64 | Passed (component jobs intentionally skipped) | Run [51967857480](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967857480). Change detection found no product paths in the latest documentation-only delta; release-source check passed. |
| FFmpeg 9.1 runtime | Passed; documentation-follow-up rerun in progress | Code-bearing candidate run [51967857294](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967857294) passed. A redundant run after FFmpeg documentation-only edits, [51968327800](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968327800), is rebuilding the same unchanged product code. |
| ACM experiment | Passed, informational only | Run [51967857384](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967857384). Not required for PR #19 and not a claim of arbitrary-time seeking. |

## Product validation already completed

- Coordinated Windows x64 run [51934144552](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51934144552) passed MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, canonical corpus validation, and release assembly.
- FFmpeg runtime run [51938747629](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51938747629) passed six-tag WAV/Wave64/AVI decode and seek tests, mono-rate cases, non-seekable pipes, and independent native-Vorbis PCM comparison.
- Package artifacts from run 51934144552 were downloaded and inspected. All three nested product ZIPs passed CRC checks; required attribution files were present; no empty files or unsafe paths were found; all 46 PE executables/libraries were x64. The FFmpeg package contains pinned n9.1 corresponding source, the OVCM patch, configure materials, and runtime DLL inventory. These were CI artifacts, not a publication.
- Independent full-waveform comparison passed for all six tags: 529,200 frames per tag, RMSE 0.816124, maximum difference 1 LSB, correlation 0.999999996527.
- The original ACM no-install experiment is separate research. Its 54 DriverProc and 18 ACM Manager cases passing does not qualify arbitrary nonzero seeking and is not part of this promotion's acceptance.

## Merge readiness / remaining actions

1. Allow the redundant FFmpeg documentation-follow-up run 51968327800 to finish; the code-bearing candidate run 51967857294 already passed.
2. Re-fetch PR #19 checks and mergeability after the in-progress documentation and CodeQL checks finish. Confirm no failing or pending acceptance checks remain.
3. Confirm the PR diff and package/source provenance remain consistent. The latest docs-only changes must not be represented as new product-code qualification.
4. After checks complete, the integration candidate is ready for explicit promotion approval. Do not merge autonomously.
5. After promotion, create the next work branch from promoted `master` for vulnerability/dependency review and additional features. Keep ACM implementation in its own later workstream.

## Release and legal boundaries

- Published preview [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) remains untouched and immutable.
- CI artifacts are not release assets. No new release, tag, or asset replacement is authorized.
- Original H. Mutsuki ACM redistribution terms are distinct from Xiph/libVorbis licensing. Attribution presence is not permission to distribute modified ACM-derived binaries. No ACM-derived binary is included in the three modernization packages.
- No independent legal opinion or blanket compliance certification is claimed.

## Canonical references

- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [CI operations](CI-OPERATIONS.md)
- [Branch register](BRANCH-REGISTER.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Seeking design (deferred ACM/WMP investigation)](../development/SEEKING-DESIGN.md)
- [ACM experiment (deferred research)](../development/ACM-SEEK-EXPERIMENT.md)
- [Issue #2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
