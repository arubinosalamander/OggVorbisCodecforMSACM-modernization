# Repository working agreement

## Start of session
1. Read `README.md`, the concise `docs/project/PROJECT-STATUS.md`, `AGENTS.md`, `docs/development/README.md` (document ownership/taxonomy), and `docs/project/BRANCH-REGISTER.md`. Read only the relevant component design and experiment documents for the task.
2. Confirm the actual GitHub refs and HEAD SHAs. The expected work branch is `development`; switch all repository reads and writes to that branch before starting work. Never begin routine work on `master` or the legacy `ffmpeg-integration` branch.
3. Check open GitHub Issues/PRs and the latest Actions runs for `development`; treat the status document as a handoff, not as a substitute for live verification.
4. Read the relevant component design, implementation, and validation documents before changing code.
5. At session end, commit the updated status and task evidence on `development`. Promote documentation/CI or product changes to `master` only through a reviewed, history-preserving PR after checking the diff and applicable validation gates.

## Scope and changes

## Prohibited actions — mandatory hand-off rules

These restrictions apply to the assistant and any automation acting on the repository. They are hard prohibitions unless the user explicitly authorizes the specific operation. A task request, a commit, a release goal, or a procedure documented below is not implied authorization.

- **No unsolicited branch creation.** Never create a branch, worktree, backup ref, tag, or other Git ref on the assistant's initiative. Routine work stays on the existing `development` branch. A separate branch is allowed only after explicit user approval naming the exact ref and its purpose/scope/base.
- **No unsolicited pull-request creation.** Never open, draft, recreate, or convert work into a PR unless the user explicitly asks for that PR. Do not create a PR merely because changes might eventually be promoted, because a workflow expects one, or because it seems cleaner or safer. Do not bundle unrelated or unfinished work into a PR.
- **No unauthorized PR changes.** Do not merge, close, reopen, retarget, mark ready/draft, update, or otherwise alter an existing PR unless the user explicitly requests that exact action.
- **No unsolicited branch/ref mutation.** Do not push commits to a branch other than the authorized working branch, move or force-update refs, delete branches/tags, or rewrite history without explicit approval for the exact operation.
- **No unsolicited Issues or review activity.** Do not create, edit, close, assign, label, comment on, or review Issues/PRs unless specifically requested.
- **No unsolicited workflow or CI operations.** Do not dispatch, cancel, rerun, enable, disable, or modify workflows merely as a precaution or convenience. Run only the validation required by the requested task and documented policy.
- **No unauthorized release operations.** Do not create, retarget, delete, publish, or change the draft/prerelease state of Releases or tags without explicit authorization. The user retains final Release publication unless they explicitly delegate it.
- **No invented process or scope expansion.** Do not add recovery workflows, extra branches, PRs, preflight runs, approval stages, checklists, or other procedural steps that the user did not request and the canonical documents do not require. Do not turn a narrow task into a broader cleanup/refactor.
- **Stop when authorization is missing.** If the requested result appears to require a prohibited operation, do not perform it and do not silently substitute another process. Explain the exact blocker and ask one concise question only when a decision is necessary.

Before any GitHub write or operational action, identify the exact target ref/resource and confirm that the user's instruction authorizes that specific action. When uncertain, read and follow this hand-off and `AGENTS.md`; do not infer permission.

- Retain the original ACM codec source and `legacy/vorbis.acm` binary as immutable historical/reference material; never rebuild, patch, install, register, or package the ACM driver. Process-local probes may load the exact checked-in binary as a compatibility oracle, and oracle tests are required for the four current product deliverables: MFT/CLI, DirectShow, FFmpeg 9.1, and the combined OVCM Repair package (separate Repair and Mode Converter executables in one ZIP).
- Prefer small, reviewable changes and regression tests. Do not claim a fix until the relevant tests pass on the affected platform.
- Keep the committed `test-data/` WAV/AVI corpus immutable during component tests. FFmpeg, Media Foundation/CLI, and DirectShow consume the same checked-in inputs unchanged; DirectShow must not depend on FFmpeg build artifacts. Any AVI authoring or compatibility preparation belongs only in the explicit corpus-maintenance procedure before validation and commit.
- DirectShow's WAVE Parser seek diagnostic may create temporary copies under the build directory with `nAvgBytesPerSec` normalized to the PCM reference duration. This is a test-only source-parser isolation step; never write those changes back to `test-data/` or package them as canonical fixtures.
- For segment-stop validation, check PCM byte count and final media time, and compare the emitted PCM byte-for-byte with the corresponding prefix of the full-decode baseline.
- DirectShow A/V timing tests must verify that the video samples contain changing frame content; timestamp alignment alone is not evidence of visible synchronization.
- For video-bearing AVI fixtures, verify audio/video start and end timestamps during full playback and segment-stop within two video frames; do not infer graph synchronization from container metadata alone.
- Use the GitHub connector and hosted CI when working remotely. Do not assume a local checkout or ask the user to run local Git/PowerShell commands.
- Automatic validation is intentionally split by scope: `.github/workflows/product-release.yml` coordinates path-filtered Windows package/acceptance jobs on `development` pushes and PRs; `.github/workflows/product-mf-transform-ci.yml`, `product-directshow-ci.yml`, `repair-ci.yml`, `experiments-acm-encoder-oracle.yml`, and `ffmpeg-linux-runtime-ci.yml` provide their documented standalone development-push gates. Do not add duplicate triggers that rebuild the same product for an unrelated path. Manual diagnostics and full FFmpeg FATE remain manual/tag-only.
- Canonical corpus refresh is restricted to the explicit `refresh_test_data` operation in `.github/workflows/product-release.yml`: either `workflow_dispatch` with `refresh_test_data=true` or the dedicated `test-data/legacy-acm-refresh.trigger` push request on `development`. Never infer refresh mode from an ordinary test-data edit, PR title, or commit subject. The workflow may commit the regenerated corpus only after verifying the immutable `legacy/vorbis.acm` identity, then must start a separate consumer-validation run.
- On an already validated code PR, mark a documentation-only follow-up commit with the subject prefix `[docs-only]`. The release coordinator then skips product package jobs for that PR synchronize event without cancelling an active code-validation run. Use this marker only when the commit contains no product code, fixtures, licenses, or workflow changes, and only after the affected code gates have passed.
- Keep PR scope frozen after required gates pass. Stop adding unrelated implementation, diagnostics, or CI experiments; request human review and present the PR for an explicit merge decision.
- Do not delete workflow runs, artifacts, releases, branches or issues without explicit approval and a reviewed selection. Preserve linked evidence and active runs.
- Follow docs/project/CI-OPERATIONS.md for CI scope, artifact retention and run-history policy. Documentation-only changes should not trigger full builds; full FATE is not a routine PR gate.

- Treat the repository layout as component ownership: `mf-transform/` owns MFT/CLI, `directshow/` owns DirectShow, `ffmpeg/` owns the FFmpeg 9.1 integration and its OVCM patches, and `legacy/` owns preserved original distribution material. `src/libogg/` and `src/libvorbis/` are shared codec dependencies. `src/vorbisacm/` and `src/hmc/` are historical ACM implementation sources; do not casually refactor or reformat them.
- Keep only OVCM-owned integration patches in `ffmpeg/patches/n9.1/`. Do not copy the full upstream FFmpeg tree into that patch directory or commit a second full FFmpeg source tree. The immutable upstream commit and cache/worktree policy are documented in `ffmpeg/upstream/README.md`; change the pin only as a deliberate dependency update with license, patch, configure, and CI review.
- Use the root `.clang-format` (Microsoft-based, four-space indentation, 120-column limit) for newly written or materially edited Windows C++ code in the modern components. Do not run a repository-wide formatter or create unrelated formatting diffs. Nested `DisableFormat: true` configs protect historical ACM sources under `src/vorbisacm/` (the new `src/vorbisacm/experiments/` folder deliberately overrides this for new probe code), `src/hmc/`, and `legacy/`, and vendored upstream sources under `src/libogg/` and `src/libvorbis/`. FFmpeg C integration/patch code should follow the relevant FFmpeg C style, not the Windows C++ style. Preserve original formatting and encoding unless a separately reviewed task explicitly requires a change.
- Use `.github/PULL_REQUEST_TEMPLATE.md` for pull requests. Explain what changed and why, mark affected components, record actual build/test commands and results (or state why tests were not run), and assess all six legacy WAVE tags, Modes 1/2/3 and pseudo-CBR variants, existing-file compatibility, and public/package interfaces where applicable. Documentation-only PRs should identify themselves as such and are not expected to run product builds.
- Update the owning documentation and the concise project hand-off as part of every material task, before reporting completion. Audit CI triggers for scope and redundant work when changing workflows; record manual-only versus automatic policy in CI-OPERATIONS.md. Do not treat a task as complete with stale documentation.
- Any ACM seek investigation is reference/experimental work only. Keep the original behavior available as the baseline and the `ACM_STREAMCONVERTF_START` decoder-reinitialization variant opt-in and separately buildable under `src/vorbisacm/experiments/`. Its build script must disable the historical install step and keep outputs separate. `ACMDM_STREAM_RESET` is an asynchronous-stream message and must not be presented as a synchronous seek fix; async support requires a separate design. The experiments track is not a fifth product and must not ship as an ACM driver. Process-local probes may be used by product CI to load the exact immutable `legacy/vorbis.acm`; never build/install/register the historical driver or alter the preserved binary.
- Keep personal information, credentials, machine paths and account identifiers out of committed records.

## Branch lifecycle and handoff

- `development` is the only routine development branch. `master` is the default/entry-point and release branch; it must carry the current startup instructions, project handoff, branch policy, release policy, and CI branch-management configuration. Synchronize these operating files from `development` through reviewed PRs. Versioned snapshot branches are immutable records, not work branches.

- Maintain `docs/project/BRANCH-REGISTER.md` on `development` as the canonical branch inventory and lifecycle ledger, including the latest pre-merge and post-merge master backup refs and exact SHAs. Promote its current copy to `master` with the rest of the operating documentation. Before promotion, compare master content with the latest post-merge backup (or the explicitly recorded transition baseline); skip pre-merge backup only when effectively identical. After promotion, always back up the exact master tip using the main-product-release-version-yyyymmdd convention. Record and verify each ref; explicit operator GO remains mandatory. Do not back up development as part of this procedure.
- The assistant must never create or delete a branch on its own initiative. The default is to continue on `development`. Branch creation is permitted only after the user explicitly authorizes the creation and identifies the branch's purpose and scope; a separate branch is not categorically prohibited. After approval, record its exact name, base ref/SHA, purpose, scope, acceptance criteria, successor/recipient, intended disposition, and deletion trigger in the register; commit that plan before creating the ref. Record the actual starting SHA immediately afterward.
- Before deleting a branch, record its exact HEAD SHA, why its purpose is complete, where its work was handed off (successor commit or merged PR), and the evidence that no unique commits, open PRs, active CI dependencies, or required artifacts remain. Obtain explicit user approval for the specific ref before deletion.
- After deletion, verify the ref is absent and record the date and evidence. If a ref disappears outside this process, mark it `absent-unverified`; never infer who deleted it or when.
- Disposition must be explicit: `long-lived`, `archive`, `temporary-delete`, `pending-delete`, or `absent-unverified`. Never delete an archive solely because it is old or behind.
- Perform routine implementation, maintenance, and CI fixes on `development`. Create a separate branch only when the task genuinely requires isolation or the user requests it; record it in the branch register.

## Documentation ownership

- `docs/project/PROJECT-STATUS.md`: the single concise cross-repository hand-off and verified status snapshot (HND/STS/SCP). Never append dated diaries.
- `docs/development/README.md`: canonical document taxonomy, ownership, and update rules (HND/MNG/STS/SCP/CHG/REL/DES/EXP/BLD/TST/CI/SEC/USR).
- `docs/development/SEEKING-DESIGN.md`: cross-component seeking design and verified behavior; component implementation remains with its owner.
- `docs/development/ACM-SEEK-EXPERIMENT.md`: non-release original ACM baseline/restart experiment.
- `docs/development/history/`: superseded snapshots and detailed experiment/CI logs only; never use as current hand-off.
- `docs/project/BRANCH-REGISTER.md`: branch lifecycle and hand-off.
- `docs/project/CI-OPERATIONS.md`: current CI policy and workflow map; live run state must be checked in Actions.
- Component READMEs: stable component build/use instructions.
- `ffmpeg/INTEGRATION-STATUS.md`: concise current FFmpeg-specific status only.
- `CHANGELOG.md`: user-facing release changes; keep aligned with GitHub Releases.
- GitHub Issues: individual tasks, acceptance criteria, discussion, and evidence; #2 is the closed historical integration tracker, and #21 is the active next-phase hand-off index.

## End of session / handoff
Update docs/project/PROJECT-STATUS.md only when branch, verified commit/run IDs, blockers, next action, or user decisions change. Keep it concise; put detailed experiment/failed-run evidence in the owning document or docs/development/history/. Update affected issues with evidence and link to the status file; do not duplicate the entire log. Mark stale results as historical. Record any unverified result as unverified. Update CHANGELOG.md only for user-visible changes. Keep README and docs indexes current. Never rely on chat memory alone.

## Reusable hand-off template

- Snapshot date, branch, and exact HEAD:
- Objective and affected components (SCP):
- Verified status and evidence links (STS):
- Current blocker / pending decision:
- Next one to three actions (HND):
- Canonical design / experiment / CI references:

Do not include full run inventories, completed task diaries, or old experiment output. Archive useful detail under `docs/development/history/` and link to it.

## Release continuity rule

- Treat the current top section of `docs/project/PROJECT-STATUS.md` as the only live cross-repository hand-off. Older release decisions and dated snapshots belong in `docs/development/history/` or `docs/releases/`.
- Do not re-open user-deferred acceptance items without new evidence or an explicit request. Clearly separate automated CI, user-confirmed manual tests, deferred scope, and genuine release blockers.
- Do not ask the user to repeat host tests already recorded as completed. Never describe a normalized-fixture test as proof for the unchanged original file.
- Every continuation must check the actual branch head, open Issues/PRs, and latest relevant Actions runs. Update the concise status and relevant Issue after material progress; chat history is not the project ledger.
