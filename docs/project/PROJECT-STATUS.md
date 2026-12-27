# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-27

## Current integration and release target

- PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) was merged into `master` on 2026-12-27. Merge commit: `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.
- `master` is the release branch at that merge commit. `development` remains the canonical work branch; its live HEAD has advanced through the documentation corrections recorded in this hand-off, so fetch the current ref from GitHub rather than treating the pre-merge SHA as its current HEAD. `ffmpeg-v0.1.1-20261227` preserves the exact pre-merge development tip `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`.
- `archive/master-20261227` preserves the exact pre-merge master tip `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`.
- Post-merge verification: the `master` merge commit's tree matches the development backup tree. The refs do not have identical commit SHAs: `master` is one merge commit ahead. This is expected for a history-preserving merge. See [the release procedure](../../RELEASING.md), [branch register](BRANCH-REGISTER.md), and [release design](RELEASE-DESIGN.md).
- Product scope integrated by PR #19: Media Foundation Transform/CLI, DirectShow (baseline and ASC_S variants), and FFmpeg 9.1. The original `vorbis.acm` remains reference-only.
- **Playback scope decision:** Manual player/application playback comparison remains deferred and is not an acceptance criterion for the completed PR #19 promotion. Automated decoder, graph, seek, A/V timing, PCM-reference, package, and CI checks are the applicable evidence.
- Routine implementation, maintenance, CI, and documentation work continues on `development`. Do not create or delete branches without following the branch-register process and obtaining the required explicit authorization.
- Current master package build is [workflow 52045006808](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52045006808) against `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. Source verification, change classification, test-data validation, MFT/CLI, and DirectShow have passed; FFmpeg is still building. This master-push run skips FATE and cannot publish the existing Release. MFT and DirectShow artifacts inspected so far both record `version: master` and the actual master source SHA.
- The release operation is an in-place overwrite of the three existing `v0.1.1` assets, preserving tag SHA `ad2ebc4901c9a9527928ee7fbb2d5921413e8599` and Release page identity. The replacement packages must be built from master SHA `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`; do not create `v0.1.2` or move the tag.
- Workflow gap: `.github/workflows/release.yml` currently stamps master-push artifacts as `version: master`, skips FATE on a push, and only publishes from tag refs. It has no controlled path to qualify master source and overwrite the assets on the existing v0.1.1 Release. Add that path before publication; do not use the old tag-run artifacts as replacements.

## DirectShow two-variant status

| Item | Status | Evidence / boundary |
|---|---|---|
| Baseline filter | Implemented | `vorbis_dshow.dll`, original CLSID retained. |
| ASC_S filter | Implemented | `vorbis_dshow_asc_s.dll`, separate CLSID and compile-time variant. |
| Independent selection | Implemented | Both filters can be registered and selected independently in MPC-HC. |
| Build/test configuration | Implemented | CMake and targeted Windows workflow build both targets and run the six-tag matrices against each. |
| Manual MPC-HC comparison | Performed; provisional | User observed no playback difference between the two variants. This does not establish that all seek scenarios are equivalent. |
| Targeted automated validation | Passed | Run [51971724086](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51971724086): 48/48 playback/decode/seek tests and 12/12 six-tag A/V-sync tests across both variants. |
| Latest coordinated Windows gate | Passed | Run [51982171551](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171551): DirectShow package build, registration, tests and staging succeeded. |

The implementation was promoted to `master` by PR #19. The known unchanged non-plus WAV duration/time-to-byte limitation belongs to the upstream WAVE Parser and is distinct from the two decoder variants. Canonical fixture headers remain unchanged.

## Pre-merge validation record

Historical product-validation baseline head: `5fcc84a92770364cc883ab409e2b0d0ab091241e` (these successful runs are baseline evidence, not current-head CI).

| Check | Result |
|---|---|
| Coordinated Windows x64 | [51982171551](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171551): source verification, change detection, canonical data, FFmpeg FATE, MFT/CLI, DirectShow, FFmpeg package and release assembly all passed. Release-validator check, test-data maintenance and publishing skipped. |
| FFmpeg 9.1 runtime | [51982171602](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171602): Linux runtime passed, including shared WAV/AVI fixtures, seek, reference PCM and streaming. |
| Documentation | [51982171575](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171575): passed. |
| Experimental tone validator | [51982171579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171579): passed. |
| ACM seek experiment | [51982171605](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171605): failed; isolated and non-gating, not part of PR #19 acceptance. |

These results cover the product-validation cycle, not a release publication. The status-record update itself is documentation-only; check the new head's CI separately.

## Other product validation already completed

- Coordinated Windows x64 run [51934144552](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51934144552) passed the then-current MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, canonical corpus validation, and release assembly.
- FFmpeg runtime run [51980237874](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51980237874) passed the six-tag/container/seek and PCM-reference matrix on the current product-source baseline.
- Package artifacts from run 51934144552 were inspected. All three nested product ZIPs passed CRC checks; required attribution files were present; no empty files or unsafe paths were found; all 46 PE executables/libraries were x64. These were CI artifacts, not a publication.
- Independent full-waveform comparison passed for all six tags: 529,200 frames per tag, RMSE 0.816124, maximum difference 1 LSB, correlation 0.999999996527.

## CI operations correction

- PR lifecycle policy has now been narrowed: `release.yml` is the only automatic Windows product coordinator on PR updates and runs only affected component package jobs; `ffmpeg-runtime-linux.yml` is the separate Linux runtime PR gate for FFmpeg/shared/corpus changes. Full FFmpeg FATE is skipped on routine PRs and reserved for manual qualification or release tags.
- Standalone MFT, DirectShow, FFmpeg stream-copy, FFmpeg patch diagnostics, and Actions retention audit workflows are manual-only. Their product/patch coverage is represented in the coordinator where applicable; optional diagnostics are not PR acceptance gates.
- Removed automatic `development` push triggers from DirectShow targeted, FFmpeg copy, FFmpeg patch check, and Actions retention audit. The PR event is now the single automatic development validation path; master push checks remain where applicable.
- Removed the legacy commit-subject `[refresh-test-data]` activation path. Canonical corpus regeneration now requires an explicit manual `release.yml` dispatch with `refresh_test_data=true`; PR updates and ordinary pushes cannot trigger corpus commits. `test-data/README.md` now documents only this supported path.
- This is an operational scope change, not merely a documentation change. The new head's CI must be checked after these workflow edits; no success is claimed before the runs finish.
- Product playback in a desktop player is deliberately out of scope for this PR and is not pending user work. The product validation baseline is the recorded automated matrix; do not list manual player playback as a missing acceptance test.

- ACM seek experiment is manual-only as of `253aadbb3e1f3b7d2bf80589d9dd7c7b701d97e9`; its failed run 51982171605 is historical, not a product gate. WAV parser diagnostic-copy generation is also manual-only; see [CI operations](CI-OPERATIONS.md) for the workflow map.
- Workflow trigger changes are CI changes, not product source changes. The workflow inventory was reviewed: ACM seek and WAV diagnostic-copy generation are manual-only. FFmpeg Linux runtime, coordinated release validation, docs-check, and tone-validator self-test no longer run on `development` pushes when the same changes are validated by PR; they remain enabled for `master` pushes, PRs to `master`, and manual dispatch where configured. The run-history audit found both `push` and `pull_request` events for release workflow on the same `b4e0186` head, confirming actual duplicate triggering (the push run was cancelled). At `f4b09a55e150a55e0ab6aa0f7d9a47082adbf8af`, docs and tone checks were queued; no completed result was verified. Recheck current PR checks before promotion; earlier runs do not validate the new HEAD.

## Completed promotion outcome

1. PR #19 was merged into `master` at `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.
2. The master and development backup refs were verified against their exact pre-merge SHAs.
3. The post-merge `master` tree matches the pre-merge development backup tree; commit-SHA equality is not expected because `master` contains the merge commit.
4. No additional product feature, ACM experiment, or player-specific diagnostic was added to the promotion.

## Release and legal boundaries

- Published preview [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) retains its existing tag and Release page identity. Direct inspection on 2026-12-27 verified that all three attached ZIP manifests identify `v0.1.1` / exact tag commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`, and their SHA-256 hashes match the existing Release asset digests. Tag workflow [51819162477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477) passed all package, FATE, assembly, and publish jobs. The existing assets match the old tag-run packages, but they are not the master deliverables for this promotion. Replace only these three assets with the fully qualified master-built packages, preserving the tag and Release page identity. Do not create a second v0.1.1 page or a v0.1.2 tag.
- The Release page body is standardized by [`.github/RELEASE_TEMPLATE.md`](../../.github/RELEASE_TEMPLATE.md), wired into `.github/workflows/release.yml`; do not use auto-generated commit notes as the sole user-facing description.
- CI artifacts are not release assets. The existing tag-run [51819162477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477) completed successfully, including all three package jobs, FFmpeg FATE, release assembly, and the publish job. Its three workflow artifacts remain available until 2027-01-01 UTC for independent inspection. Workflow success does not replace the required inspection of the new master-built ZIPs. The current workflow does not yet provide a master-source-to-existing-v0.1.1 upload path: master push packages are stamped `version: master`, skip FATE, and are not published. Add that controlled path before asset replacement.
- The original ACM distribution is retained as reference material and is not modified or included in the three modernization product packages. Its historical terms are not an open action item for this PR's three standalone modernization products.
- No independent legal opinion or blanket compliance certification is claimed.

## Canonical references

- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [CI operations](CI-OPERATIONS.md)
- [Branch register](BRANCH-REGISTER.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Seeking design](../development/SEEKING-DESIGN.md)
- [ACM experiment](../development/ACM-SEEK-EXPERIMENT.md)
