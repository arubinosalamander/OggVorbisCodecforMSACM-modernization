# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-27

## Current integration target

- Working branch: `development` (verified HEAD: `384aca38d8424fa470053822706a1ab82f02ab46`).
- Promotion target: PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) into `master`. At the latest check it is open, unmerged, and mergeable. The latest documentation alignment commits are on the PR head.
- Product scope for this promotion: Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1.
- All active development, including both DirectShow variants, remains on `development`. Do not create a separate DirectShow development branch.
- DirectShow scope is exactly two independently selectable filters: baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll`. This is a two-target build from the same source tree, not two branch lines.
- The original `vorbis.acm` is reference-only. ACM implementation and isolated ACM seek experiments are not acceptance gates for the DirectShow two-variant task or PR #19.
- Do not modify `legacy/vorbis.acm` or canonical `test-data/` fixtures. Do not merge, publish, tag, install, or register drivers without explicit authorization.

## DirectShow two-variant status

| Item | Status | Evidence / boundary |
|---|---|---|
| Baseline filter | Implemented | `vorbis_dshow.dll`, original CLSID retained. |
| ASC_S filter | Implemented | `vorbis_dshow_asc_s.dll`, separate CLSID and compile-time variant. |
| Independent selection | Implemented | Both filters can be registered and selected independently in MPC-HC. |
| Build/test configuration | Implemented | CMake and targeted Windows workflow build both targets and run the six-tag matrices against each. |
| Manual MPC-HC comparison | Performed; provisional | User observed no playback difference between the two variants. This does not establish that all seek scenarios are equivalent. |
| Targeted automated validation | Previously passed | Earlier targeted Windows run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086): 48/48 playback/decode/seek tests and 12/12 six-tag A/V-sync tests passed for the two variants. |
| Latest integrated PR validation | Pending | Latest PR check [51980237863](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237863) is pending; do not treat the latest integrated run as passed until it completes. |

The implementation is present on `development`; it is not yet merged into `master`. The known unchanged non-plus WAV duration/time-to-byte limitation belongs to the upstream WAVE Parser and is distinct from the two decoder variants. Canonical fixture headers remain unchanged.

## Current-head checks

Latest checks observed for `815c6a9c4ce8b7dcb95e2c891727530c95e5eabf` on PR #19:

| Check | Current result | Notes |
|---|---|---|
| Coordinated Windows x64 release and validation | Pending | Latest observed documentation-follow-up PR run [51981260949](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981260949) was pending on the preceding docs commit; no run for the current HEAD was returned at this refresh. This is the integrated validation gate relevant to the two DirectShow targets. |
| Documentation check | Queued | Latest observed PR run [51981260985](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981260985) and push run [51981256763](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981256763) were queued on the preceding docs commit; no run for the current HEAD was returned at this refresh. |
| Experimental tone validator self-test | Queued | Latest observed PR run [51981260954](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981260954) was queued on the preceding docs commit; no run for the current HEAD was returned at this refresh. |
| ACM seek experiment | Queued; non-gating | Latest observed PR run [51981260959](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981260959) was queued on the preceding docs commit; no run for the current HEAD was returned at this refresh. The previous run [51980237891](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237891) failed because the expected `ReleaseStartReset/vorbis-startreset.acm` output was not found. This is isolated ACM research, not a DirectShow failure and not an acceptance gate for the two DirectShow filters. |
| FFmpeg 9.1 runtime integration | Pending | Latest observed PR run [51981261022](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981261022) was pending on the preceding docs commit; no run for the current HEAD was returned at this refresh. The prior run [51980237874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237874) completed successfully. |

Do not describe the PR as fully green while the coordinated Windows and FFmpeg checks are pending/in progress.

## Other product validation already completed

- Coordinated Windows x64 run [51934144552](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51934144552) passed the then-current MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, canonical corpus validation, and release assembly.
- FFmpeg runtime run [51938747629](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51938747629) passed six-tag WAV/Wave64/AVI decode and seek tests, mono-rate cases, non-seekable pipes, and independent native-Vorbis PCM comparison.
- Package artifacts from run 51934144552 were downloaded and inspected. All three nested product ZIPs passed CRC checks; required attribution files were present; no empty files or unsafe paths were found; all 46 PE executables/libraries were x64. These were CI artifacts, not a publication.
- Independent full-waveform comparison passed for all six tags: 529,200 frames per tag, RMSE 0.816124, maximum difference 1 LSB, correlation 0.999999996527.

## Remaining actions on development

1. Wait for the latest coordinated Windows x64 run [51980237863](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237863) and inspect its job results. Resolve any DirectShow build, COM activation, six-tag seek/decode, A/V-sync, or PCM-fidelity failures.
2. Wait for FFmpeg runtime run [51980237874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237874) and resolve any product-gating failures.
3. Re-fetch PR #19 checks and diff after the runs finish. Confirm the two DirectShow targets and package contents are still represented correctly.
4. Keep the two DirectShow variants on `development`. Once required checks are green, report the integration candidate as ready for the user's merge decision. Do not merge autonomously.
5. Treat the failed ACM experiment as a separate optional research repair; it must not block the DirectShow two-variant task.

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
- [Seeking design](../development/SEEKING-DESIGN.md)
- [ACM experiment](../development/ACM-SEEK-EXPERIMENT.md)
