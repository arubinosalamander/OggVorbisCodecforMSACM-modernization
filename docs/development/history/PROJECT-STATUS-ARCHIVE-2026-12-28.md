# Historical project status snapshot — 2026-12-28

> Preserved verbatim from the former live hand-off before the 2026-12-28 status reset. This snapshot contains superseded progress statements and must not be used as current status.

---

# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-28


## Current hand-off — 2026-12-28

- **Repository state:** routine work is on `development`; live HEAD before this status-file update was `9409abc6894bbd42f90c086fbab24ee640e519d7`. `master` remains `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. The live branch inventory matches [BRANCH-REGISTER.md](BRANCH-REGISTER.md): `development`, `master`, and seven retained archive/snapshot branches. No open pull requests were returned by GitHub at this check (2026-12-28).
- **Published baseline:** `v0.1.1` remains the published prerelease on `master`, with the three product ZIP assets. No tag, Release, asset, or branch operation is part of the current hand-off.
- **Completed product scope:** PR #19 promoted the MFT/CLI, DirectShow (baseline and ASC_S), and FFmpeg 9.1 integration. Do not reopen those integration tasks or treat the legacy ACM driver as a released product. The deferred manual player comparison remains non-blocking.
- **FFmpeg component state:** [ffmpeg/INTEGRATION-STATUS.md](../../ffmpeg/INTEGRATION-STATUS.md) records PR #19 as merged and no longer lists its completed validation as a pending action. Historical run IDs there apply only to the exact commits they tested.
- **Active phase tracker:** [Issue #21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) is open and is the continuation index for work deferred from the completed integration phase.
- **Next actionable non-release task:** prepare a standalone ACM modernization design, not an implementation. Use [SEEKING-DESIGN.md](../development/SEEKING-DESIGN.md) for the cross-component constraints and [ACM-SEEK-EXPERIMENT.md](../development/ACM-SEEK-EXPERIMENT.md) for the bounded DriverProc/ACM Manager evidence. The design must cover the DriverProc/ACM Manager API and message model, lifecycle/state ownership, seek feasibility and limitations, compatibility risks, test strategy, and a go/no-go recommendation. Keep `legacy/vorbis.acm` unchanged; do not install/register/package a driver or add ACM to the three-product release gates.
- **Start conditions:** before implementation, the design must be reviewed and the go/no-go decision recorded. Do not infer approval to implement from the design task. Routine work stays on `development`; follow `AGENTS.md` and the relevant operating document.
- **Validation boundary:** the documentation commits in this hand-off do not qualify product binaries. The latest returned development workflow run is `52119158181` and targets `2cb76f9b7b5f7b38d6521be182d129c5fa6cff94`; the returned runs predate this documentation revision and do not validate this documentation commit. These documentation commits do not qualify product binaries. Check live Actions results against the exact current source SHA before relying on any validation claim.
- **Immediate sequence:** (1) write/review the ACM design as a separate design artifact; (2) record its decision and any approved implementation scope in Issue #21; (3) only then begin an explicitly scoped implementation task. Do not mix this work with release publication or unrelated product changes.


## Prior status and evidence

- Backup policy (2026-12-28): promotion backups cover `master` only. Compare with the latest post-merge backup before promotion; create a pre-merge backup only for content changes, and always create a post-merge backup after promotion, subject to explicit operator GO. Latest pointers and the one-time `archive/master-20261227` effective-baseline exception are maintained in [BRANCH-REGISTER.md](BRANCH-REGISTER.md).


## Mandatory prohibitions for every continuation

**Read and obey this section before taking any action.** The assistant must not create process, branches, PRs, or repository-side effects on its own initiative. A user request to fix code or documentation does not grant blanket permission for related GitHub operations.

- Do not create any branch, backup branch, tag, or other ref without explicit approval naming the exact ref and its purpose/scope/base. Continue routine work on the existing `development` branch.
- Do not create, draft, recreate, or submit a pull request unless the user explicitly requests that specific PR. A planned promotion, workflow convention, or belief that a PR is appropriate is not authorization. Never create a PR as an unsolicited workaround.
- Do not merge, close, reopen, retarget, edit, or otherwise change a PR unless that exact action is requested.
- Do not push to another branch, move/force-update/delete refs, or rewrite history without explicit authorization for the exact operation.
- Do not create or modify Issues, comments, reviews, labels, assignments, or milestones unless requested.
- Do not dispatch, rerun, cancel, enable, disable, or alter Actions workflows unless required by the requested task and authorized by the documented operating procedure.
- Do not create, retarget, delete, or publish Releases/tags, or change draft/prerelease state, without explicit authorization. Final Release publication belongs to the user unless explicitly delegated.
- Do not add recovery workflows, extra validation runs, branches, PRs, approval gates, cleanup, or other steps merely because they seem useful. Follow the existing canonical documents and the requested scope; do not expand it.
- If an action would require any of the above and permission is absent, stop before acting. State the precise blocker; never substitute an unrequested workflow.

The user's authorization must cover the specific side effect. Permission for one operation does not authorize adjacent operations. Read `AGENTS.md`, the relevant operating document, and the live repository state before acting. These prohibitions override any inferred convenience or assistant preference.

## Active phase hand-off

- The three-product integration/release-readiness phase tracked by [Issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) is complete; Issue #2 is a closed historical record.
- [Issue #21 — Next phase](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) remains the open phase-level continuation tracker.
- Completed MFT/CLI, DirectShow, and FFmpeg 9.1 integration, plus the published v0.1.1 prerelease, are not reopened by this hand-off. Manual player comparison remains deferred and non-blocking.
- ACM modernization remains design-only and is not a release product. The next non-release task is the standalone design specified in the current hand-off above; no implementation is authorized by that task description.
- [Issue #21 — Next phase](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) is the active phase-level tracker. It carries forward ACM modernization/design and unresolved seek feasibility, security/dependency maintenance, and separately approved feature proposals.
- Security maintenance is now scoped by CodeQL findings: five file-specific investigation/remediation issues [#22–#26](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/22) cover `sharedbook.c`, `latticepare.c`, `residuesplit.c`, `run.c`, and `bitrate.c`. Accepted/deferred findings are consolidated in [Issue #28](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/28).
- The five file-specific issues remain open and contain the initial and follow-up review results. All five source files have received additional defensive changes on \`development\`; latest source commit: \`7c1bfc922a6c2fd34f1aaf7316e1b684ab1101f6\`. Issues #22–#26 were updated with the second-review findings; duplicate automation issues #29–#33 remain closed as duplicates.
- Follow-up review added a pre-multiplication bound in \`sharedbook.c\`; point-list capacity, complete-vector checks, and empty-input rejection in \`latticepare.c\`; checked argument parsing, subgroup limits, correctly sized class storage, and empty-input handling in \`residuesplit.c\`; row/column counter and empty-input guards in \`run.c\`; and backing-allocation, allocation-failure, bin-offset, and stack-growth checks in \`bitrate.c\`.
- CodeQL run [52082899390](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52082899390) completed successfully for the preceding source commit; all three analysis jobs and the deduplicated issue-automation job succeeded, and all three SARIF artifacts were uploaded. The latest source commit is `7c1bfc922a6c2fd34f1aaf7316e1b684ab1101f6`; its CodeQL run [52083404107](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52083404107) is in progress. The VQ utilities are \`EXTRA_PROGRAMS\` in \`src/libvorbis/vq/Makefile.am\`, not part of the default library build; dedicated compilation/runtime validation has not yet been run. Do not describe the changes as validated fixes until those checks pass.
- Next action: review the latest CodeQL result, then obtain supported compilation and runtime/regression evidence for the VQ utilities and shared codec. Do not modify \`master\` or blanket-change DSP floating-point precision.

## Promoted integration and release baseline

- PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) was merged into `master` on 2026-12-27. The release-source candidate is master commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.
- `master` is the release/entry-point branch. `development` is the canonical work branch. The live `development` HEAD includes subsequent documentation updates; always fetch the current ref rather than assuming its SHA from the promotion record.
- `archive/master-20261227` preserves the pre-merge master tip `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`; `ffmpeg-v0.1.1-20261227` preserves the pre-merge development tip `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`. Both are retained archive branches.
- Product scope: Media Foundation Transform/CLI, DirectShow (baseline and ASC_S variants), and FFmpeg 9.1. The original `vorbis.acm` remains historical/reference material, not a modernization release product.
- Manual player/application playback comparison is deferred and is not a release acceptance criterion. Automated decoder, graph, seek, A/V timing, PCM-reference, package, and CI evidence define the validated scope.
- Routine implementation, maintenance, CI, and documentation work continues on `development`. Branch creation/deletion must follow the branch register and explicit operator approval.
- Master qualification run [52045006808](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52045006808) completed successfully against `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`: source verification, test-data validation, MFT/CLI, DirectShow, FFmpeg package, and release assembly passed. **FFmpeg FATE was skipped** because this was a normal master push; no release publication occurred. The run's CI artifacts are not final release assets and their manifests use `version: master`.
- [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) is published as a prerelease with all three ZIP assets. The tag points to `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. The three assets are `vorbis-mf-transform-x64.zip`, `vorbis-directshow-x64.zip`, and `vorbis-ffmpeg-x64.zip`.
- Tag run [52052764127](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52052764127) targeted the v0.1.1 source commit and passed source verification, FFmpeg FATE, all three package jobs, and release assembly. The release-validator and publish jobs were skipped; GitHub currently shows the prerelease and its three uploaded ZIP assets. A normal master push skips FATE; future releases must use the approved tag qualification path and verify source identity.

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

## Historical pre-merge validation record (not current-head validation)

Historical product-validation baseline head: `5fcc84a92770364cc883ab409e2b0d0ab091241e` (these successful runs are baseline evidence, not current-head CI).

| Check | Result |
|---|---|
| Coordinated Windows x64 | [51982171551](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171551): source verification, change detection, canonical data, FFmpeg FATE, MFT/CLI, DirectShow, FFmpeg package and release assembly all passed. Release-validator check, test-data maintenance and publishing skipped. |
| FFmpeg 9.1 runtime | [51982171602](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171602): Linux runtime passed, including shared WAV/AVI fixtures, seek, reference PCM and streaming. |
| Documentation | [51982171575](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171575): passed. |
| Experimental tone validator | [51982171579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171579): passed. |
| ACM seek experiment | [51982171605](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51982171605): failed; isolated and non-gating, not part of PR #19 acceptance. |

These results cover the product-validation cycle, not a release publication. These records are historical evidence for their listed SHAs; the current documentation HEAD must be checked separately.

## Historical product validation records (source SHAs shown; not current-head claims)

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
- `.github/workflows/codeql.yml` is the Advanced CodeQL workflow on `development`: pushes to `development` and PRs targeting `development` trigger analysis only when at least one non-documentation file changes. It uploads findings to Code Scanning and preserves per-language SARIF artifacts for 30 days. Run [52078541965](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52078541965) completed successfully and produced 42 C/C++ findings (29 float arithmetic, 10 integer multiplication, 3 alloca-in-loop), with zero Actions/Python findings. Five source-file issues [#22–#26](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/22) were opened for individual investigation; accepted/deferred findings are recorded in [#28](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/28). The workflow now creates at most one issue per new source-file group on successful pushes to `development`, while excluding the accepted set and existing five remediation groups. Findings remain visible in Code Scanning.
- Workflow trigger changes are CI changes, not product source changes. The workflow inventory was reviewed: ACM seek and WAV diagnostic-copy generation are manual-only. FFmpeg Linux runtime, coordinated release validation, docs-check, and tone-validator self-test no longer run on `development` pushes when the same changes are validated by PR; they remain enabled for `master` pushes, PRs to `master`, and manual dispatch where configured. The run-history audit found both `push` and `pull_request` events for release workflow on the same `b4e0186` head, confirming actual duplicate triggering (the push run was cancelled). At `f4b09a55e150a55e0ab6aa0f7d9a47082adbf8af`, docs and tone checks were queued; no completed result was verified. Recheck current PR checks before promotion; earlier runs do not validate the new HEAD.

## Completed promotion outcome

1. PR #19 was merged into `master` at `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.
2. The master and development backup refs were verified against their exact pre-merge SHAs.
3. The post-merge `master` tree matches the pre-merge development backup tree; commit-SHA equality is not expected because `master` contains the merge commit.
4. No additional product feature, ACM experiment, or player-specific diagnostic was added to the promotion.

## Historical release and repository state — 2026-12-27

- [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) is published as a prerelease with all three ZIP assets. The tag points to `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. Release ID: 499114853.
- The branch listing still contains `master`, `development`, and the registered archive/snapshot branches. The source tree still contains the MFT/CLI, DirectShow, FFmpeg, test-data, and legacy/reference directories at the time of this audit. No additional source-path deletion has been attributed or documented because the exact removed paths were not identified in the available repository state.
- The user owns the GitHub Release creation/publication step. Assistant work is limited to source qualification, FATE, package generation/inspection, and supplying verified release metadata/assets.
- Master-push CI artifacts are not the published release assets; the tag-triggered release qualification is separate.
- The original ACM distribution is retained as reference material and is not included in the three modernization product packages. Its historical terms are not an open action item for the three standalone modernization products.
- No independent legal opinion or blanket compliance certification is claimed.

## Canonical references

- [User-facing changelog](../../CHANGELOG.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [CI operations](CI-OPERATIONS.md)
- [Branch register](BRANCH-REGISTER.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Seeking design](../development/SEEKING-DESIGN.md)
- [ACM experiment](../development/ACM-SEEK-EXPERIMENT.md)
