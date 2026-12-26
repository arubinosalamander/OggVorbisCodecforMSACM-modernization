# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-27

## Current integration target

- Working branch: `development`. Product-validation source baseline: `31c2b61d42166ae24942f120e7faebe01a1b8625`. Comparison from that baseline to the current PR head contains only documentation changes; no product source or canonical fixture changes are present in the follow-up commits.
- Current `development` / PR #19 head at this check: `de5ac3b7a9b908a5eaf2e4b7258386da235b28a1`.
- Promotion target: PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) into `master`. It is open, unmerged, and GitHub reports it mergeable.
- Product scope for this promotion: Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1.
- All active development, including both DirectShow variants, remains on `development`. The assistant must not independently create any branch without the user's explicit authorization. A separate branch may be created only when the user explicitly authorizes that branch and its purpose/scope.
- DirectShow scope is exactly two independently selectable filters: baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll`. This is a two-target build from the same source tree, not two branch lines.
- The original `vorbis.acm` is reference-only. ACM implementation and isolated ACM seek experiments are not acceptance gates for PR #19.
- Do not modify `legacy/vorbis.acm` or canonical `test-data/` fixtures. Do not merge, publish, tag, install, or register drivers without explicit authorization.

## DirectShow two-variant status

| Item | Status | Evidence / boundary |
|---|---|---|
| Baseline filter | Implemented | `vorbis_dshow.dll`, original CLSID retained. |
| ASC_S filter | Implemented | `vorbis_dshow_asc_s.dll`, separate CLSID and compile-time variant. |
| Independent selection | Implemented | Both filters can be registered and selected independently in MPC-HC. |
| Build/test configuration | Implemented | CMake and targeted Windows workflow build both targets and run the six-tag matrices against each. |
| Manual MPC-HC comparison | Performed; provisional | User observed no playback difference between the two variants. This does not establish that all seek scenarios are equivalent. |
| Targeted automated validation | Passed | Run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086): 48/48 playback/decode/seek tests and 12/12 six-tag A/V-sync tests across both variants. |
| Latest coordinated Windows gate | Not yet verified on current PR | Run [51981822667](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822667) completed successfully, but all product/package jobs were skipped because the follow-up contained documentation changes only. Earlier coordinated PR runs [51980237863](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237863) and [51981412963](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981412963) were cancelled. A green workflow summary here is not a product-validation pass. |

The implementation is present on `development`; it is not merged into `master`. The known unchanged non-plus WAV duration/time-to-byte limitation belongs to the upstream WAVE Parser and is distinct from the two decoder variants. Canonical fixture headers remain unchanged.

## Current PR checks

Latest observed checks for PR #19 head `de5ac3b7a9b908a5eaf2e4b7258386da235b28a1`:

| Check | Result | Notes |
|---|---|---|
| Coordinated Windows x64 release and validation | Completed; product jobs skipped | Run [51981822667](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822667). Change detection and release-source verification passed; MFT, DirectShow, FFmpeg package, corpus, FATE, and assembly jobs were skipped for this documentation-only follow-up. |
| Documentation check | Passed | Run [51981822599](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822599). |
| Experimental tone validator self-test | Passed | Run [51981822620](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822620). |
| FFmpeg 9.1 runtime integration | Pending | Run [51981822638](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822638) had not started any jobs at the latest poll. |
| ACM seek experiment | Failed; non-gating | Run [51981822640](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822640). This isolated ACM experiment is outside PR #19 acceptance and does not indicate a DirectShow or product failure. |

The previous FFmpeg runtime run [51980237874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237874) passed on the same product-source baseline; the seven commits from that baseline to the current PR head modify only documentation. Do not describe PR #19 as fully green while the latest FFmpeg run is pending and the coordinated Windows product jobs have not run on the current PR validation cycle.

## Other product validation already completed

- Coordinated Windows x64 run [51934144552](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51934144552) passed the then-current MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, canonical corpus validation, and release assembly.
- FFmpeg runtime run [51980237874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237874) passed the six-tag/container/seek and PCM-reference matrix on the current product-source baseline.
- Package artifacts from run 51934144552 were inspected. All three nested product ZIPs passed CRC checks; required attribution files were present; no empty files or unsafe paths were found; all 46 PE executables/libraries were x64. These were CI artifacts, not a publication.
- Independent full-waveform comparison passed for all six tags: 529,200 frames per tag, RMSE 0.816124, maximum difference 1 LSB, correlation 0.999999996527.

## Remaining actions on development

1. Poll FFmpeg runtime run [51981822638](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51981822638) and inspect its final job result.
2. Obtain and inspect a fresh coordinated Windows product-validation result for the current product-source baseline; do not count run 51981822667 because its product jobs were skipped.
3. Re-fetch PR #19 checks, diff, and mergeability after required product gates finish. Confirm both DirectShow targets and all three package contents remain represented.
4. Present the validated PR for the user's merge decision. Do not merge autonomously.
5. Keep ACM experiment repair and player-level WAV investigation deferred; neither blocks PR #19.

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
