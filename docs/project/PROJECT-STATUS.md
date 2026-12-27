# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-27

## Current integration target

- Working branch: `development`; obtain the live PR #19 HEAD SHA from GitHub rather than pinning a self-staling SHA in this hand-off. Product-validation source baseline: `5fcc84a92770364cc883ab409e2b0d0ab091241e`. The 34 commits from source baseline `31c2b61d42166ae24942f120e7faebe01a1b8625` to intermediate head `dabc150d91277f0de78a7bf62d1a60981f47088f` changed 11 GitHub Actions workflows and operating documentation without changing product source or canonical fixtures; subsequent commits `8c7474922b485ef5a4bd8d08009237e5dc039931` and `ad6cb79494ea09a7e0229b2c19f6220389842685` are documentation-only corrections.
- Product-validation baseline: `5fcc84a92770364cc883ab409e2b0d0ab091241e`. The current PR head is a CI/operations and documentation follow-up to that product baseline; current-head CI must complete before promotion.
- Promotion target: PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) into `master`. It is open, unmerged, and GitHub reports it mergeable.
- Product scope for this promotion: Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1.
- **Playback scope decision:** Manual player/application playback comparison is explicitly deferred and is not an acceptance criterion for PR #19. Do not ask the user to perform player playback, do not treat its absence as a blocker, and do not reopen this decision unless the user explicitly changes scope. Automated decoder, graph, seek, A/V timing, PCM-reference, package, and CI checks remain the applicable evidence.
- All active development, including both DirectShow variants, remains on `development`. Retain both `development` and `master` as long-lived branches; do not delete either. Before each release promotion, the mandatory procedure in [RELEASING.md](../../RELEASING.md) requires an immutable pre-merge backup of both branch tips: `archives/master-yyyymmdd` and `(main-change-deliverable)-release-version-yyyymmdd`. After merging, verify `master`, `development`, and the development backup identify the same commit; the master backup preserves the distinct pre-merge master state. Backup creation is never automatic. Register each planned branch and its exact base SHA, present the proposed refs to the operator, and wait for an explicit GO covering those specific creations. Starting or documenting the release procedure is not authorization to create any branch. The release tag will pin the approved `master` commit.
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
| Latest coordinated Windows gate | Passed | Run [51982171551](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171551): DirectShow package build, registration, tests and staging succeeded. |

The implementation is present on `development`; it is not merged into `master`. The known unchanged non-plus WAV duration/time-to-byte limitation belongs to the upstream WAVE Parser and is distinct from the two decoder variants. Canonical fixture headers remain unchanged.

## Current PR checks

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

## PR completion gate

1. Freeze PR #19 to the already validated three-product scope; no additional feature work, ACM experiments, player-specific diagnostics, or unrelated CI changes belong in this promotion.
2. Require the affected Windows product jobs, FFmpeg Linux runtime when applicable, docs validation, and static analysis to pass on the current head.
3. Full FFmpeg FATE and standalone diagnostic workflows are not routine PR gates; run them only for explicit qualification or a concrete unresolved risk.
4. Once the required checks pass, stop changing the PR and request human review. Present the merge decision to the user; do not merge autonomously.
5. Keep ACM experiment repair and player-level WAV investigation deferred; neither blocks this promotion.

## Release and legal boundaries

- Published preview [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) retains its existing tag and Release page identity. The three attached ZIPs were identified as incorrectly provenance-stamped (`master` / `2a0b1c4...`) rather than `v0.1.1` / tag commit `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. The agreed action is to replace those three assets with exact-tag builds only after all package/FATE/assembly gates and independent ZIP/provenance inspection pass; see Issue #2 comment 8073251141 and PR #19 comment 8072024838. Do not move the tag or create a second v0.1.1 Release page. Publication/replacement still requires explicit approval.
- The Release page body is standardized by [`.github/RELEASE_TEMPLATE.md`](../../.github/RELEASE_TEMPLATE.md), wired into `.github/workflows/release.yml`; do not use auto-generated commit notes as the sole user-facing description.
- CI artifacts are not release assets. No new version/tag is authorized by this status update.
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
