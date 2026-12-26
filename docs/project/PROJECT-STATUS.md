# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-27

## Current integration target

- Working branch: `development` (current HEAD `c71b8c1634a526e7b7b497a44c514b51ef9a8cc1`).
- Branch hygiene correction: `backup/pre-directshow-asc-s-2026-12-27` was created without authorization and without a registry plan. It was verified as an exact duplicate of the then-current `development` HEAD (`a6c7ccc12c3640bee00216f7fa51464074c2d553`), with no PR targeting it. Its disposition is recorded as `pending-delete` in `BRANCH-REGISTER.md`; deletion requires explicit approval for that exact ref. No implementation work was moved off `development`.
- Promotion target: PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) into `master`.
- PR head: see the live [PR #19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19); GitHub reports it open, non-draft, and mergeable/clean. Do not merge until explicitly authorized.
- Product scope for this promotion: Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1.
- The original `vorbis.acm` is reference-only. ACM implementation, ACM seek experiments, and WMP-specific manual testing are deferred to a later phase and are not acceptance gates for PR #19.
- Security hardening, dependency upgrades, and additional features are follow-on branch work after this integration candidate is promoted.
- Do not install/register/package an ACM driver. Do not modify `legacy/vorbis.acm` or canonical `test-data/` fixtures. Do not publish, tag, or replace release assets as part of this promotion.

## Current-head checks

| Check | Current result | Notes |
|---|---|---|
| Documentation check | Queued on corrective registry commit | Latest `development` docs-only check [51980205949](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980205949) is queued for commit `c71b8c1634a526e7b7b497a44c514b51ef9a8cc1`. |
| Tone-validator self-test | Passed | Latest-head PR run [51968697761](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968697761). |
| CodeQL | In progress | Latest-head run [51968693914](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968693914); Python and Actions analysis started, C/C++ analysis running. |
| Coordinated Windows x64 | Passed (component jobs intentionally skipped) | Latest-head run [51968697755](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968697755). Change detection found no product paths in the documentation-only delta; release-source check passed. |
| FFmpeg 9.1 runtime | Passed; latest documentation-follow-up rerun pending | Code-bearing candidate run [51967857294](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51967857294) passed. A repeat on the documentation-only follow-up, [51968327800](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968327800), and the newest follow-up run [51968697741](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51968697741) are redundant rebuilds of unchanged product code. |
| ACM experiment | Deferred / informational only | It is not required for PR #19. Any workflow execution caused by the legacy experiment paths is not an acceptance gate and does not authorize ACM implementation scope. |

## Product validation already completed

- Coordinated Windows x64 run [51934144552](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51934144552) passed MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, canonical corpus validation, and release assembly.
- FFmpeg runtime run [51938747629](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51938747629) passed six-tag WAV/Wave64/AVI decode and seek tests, mono-rate cases, non-seekable pipes, and independent native-Vorbis PCM comparison.
- Package artifacts from run 51934144552 were downloaded and inspected. All three nested product ZIPs passed CRC checks; required attribution files were present; no empty files or unsafe paths were found; all 46 PE executables/libraries were x64. The FFmpeg package contains pinned n9.1 corresponding source, the OVCM patch, configure materials, and runtime DLL inventory. These were CI artifacts, not a publication.
- Independent full-waveform comparison passed for all six tags: 529,200 frames per tag, RMSE 0.816124, maximum difference 1 LSB, correlation 0.999999996527.
- The original ACM no-install experiment is separate research. Its 54 DriverProc and 18 ACM Manager cases passing does not qualify arbitrary nonzero seeking and is not part of this promotion's acceptance.

## Merge readiness / remaining actions

1. Allow the latest FFmpeg documentation-follow-up run and final documentation/CodeQL checks to finish; the code-bearing product candidate has already passed its FFmpeg runtime and coordinated Windows package/FATE gates.
2. Re-fetch PR #19 checks and mergeability. Confirm no failing or pending acceptance checks remain.
3. Confirm the PR diff and package/source provenance remain consistent. Documentation-only changes are not new product-code qualification.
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
