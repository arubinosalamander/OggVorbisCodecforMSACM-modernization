# Repository working agreement

## Start of session
1. Read `README.md`, the concise `docs/project/PROJECT-STATUS.md`, `AGENTS.md`, `docs/development/README.md` (document ownership/taxonomy), and `docs/project/BRANCH-REGISTER.md`. Read only the relevant component design and experiment documents for the task.
2. Confirm the actual GitHub refs and HEAD SHAs. The expected work branch is `development`; switch all repository reads and writes to that branch before starting work. Never begin routine work on `master` or the legacy `ffmpeg-integration` branch.
3. Check open GitHub Issues/PRs and the latest Actions runs for `development`; treat the status document as a handoff, not as a substitute for live verification.
4. Read the relevant component design, implementation, and validation documents before changing code.
5. At session end, commit the updated status and task evidence on `development`. Promote documentation/CI or product changes to `master` only through a reviewed, history-preserving PR after checking the diff and applicable validation gates.

## Scope and changes
- Retain the original ACM codec source and documentation as historical/reference material only; do not maintain it as a release product or add ACM-path release tests. The products being modernized are standalone MFT/CLI, DirectShow, and FFmpeg integration.
- Prefer small, reviewable changes and regression tests. Do not claim a fix until the relevant tests pass on the affected platform.
- Keep the committed `test-data/` WAV/AVI corpus immutable during component tests. FFmpeg, Media Foundation/CLI, and DirectShow consume the same checked-in inputs unchanged; DirectShow must not depend on FFmpeg build artifacts. Any AVI authoring or compatibility preparation belongs only in the explicit corpus-maintenance procedure before validation and commit.
- DirectShow's WAVE Parser seek diagnostic may create temporary copies under the build directory with `nAvgBytesPerSec` normalized to the PCM reference duration. This is a test-only source-parser isolation step; never write those changes back to `test-data/` or package them as canonical fixtures.
- For segment-stop validation, check PCM byte count and final media time, and compare the emitted PCM byte-for-byte with the corresponding prefix of the full-decode baseline.
- DirectShow A/V timing tests must verify that the video samples contain changing frame content; timestamp alignment alone is not evidence of visible synchronization.
- For video-bearing AVI fixtures, verify audio/video start and end timestamps during full playback and segment-stop within two video frames; do not infer graph synchronization from container metadata alone.
- Use the GitHub connector and hosted CI when working remotely. Do not assume a local checkout or ask the user to run local Git/PowerShell commands.
- Do not delete workflow runs, artifacts, releases, branches or issues without explicit approval and a reviewed selection. Preserve linked evidence and active runs.
- Follow docs/project/CI-OPERATIONS.md for CI scope, artifact retention and run-history policy. Documentation-only changes should not trigger full builds.

- Treat the repository layout as component ownership: `mf-transform/` owns MFT/CLI, `directshow/` owns DirectShow, `ffmpeg/` owns the FFmpeg 9.1 integration and its OVCM patches, and `legacy/` owns preserved original distribution material. `src/libogg/` and `src/libvorbis/` are shared codec dependencies. `src/vorbisacm/` and `src/hmc/` are historical ACM implementation sources; do not casually refactor or reformat them.
- Keep only OVCM-owned integration patches in `ffmpeg/patches/n9.1/`. Do not copy the full upstream FFmpeg tree into that patch directory or commit a second full FFmpeg source tree. The immutable upstream commit and cache/worktree policy are documented in `ffmpeg/upstream/README.md`; change the pin only as a deliberate dependency update with license, patch, configure, and CI review.
- Use the root `.clang-format` (Microsoft-based, four-space indentation, 120-column limit) for newly written or materially edited Windows C++ code in the modern components. Do not run a repository-wide formatter or create unrelated formatting diffs. Nested `DisableFormat: true` configs protect historical ACM sources under `src/vorbisacm/`, `src/hmc/`, and `legacy/`, and vendored upstream sources under `src/libogg/` and `src/libvorbis/`. FFmpeg C integration/patch code should follow the relevant FFmpeg C style, not the Windows C++ style. Preserve original formatting and encoding unless a separately reviewed task explicitly requires a change.
- Use `.github/PULL_REQUEST_TEMPLATE.md` for pull requests. Explain what changed and why, mark affected components, record actual build/test commands and results (or state why tests were not run), and assess all six legacy WAVE tags, Modes 1/2/3 and pseudo-CBR variants, existing-file compatibility, and public/package interfaces where applicable. Documentation-only PRs should identify themselves as such and are not expected to run product builds.
- Any ACM seek investigation is reference/experimental work only. Keep the original behavior available as the baseline and the `ACM_STREAMCONVERTF_START` decoder-reinitialization variant opt-in and separately buildable under `src/vorbisacm/experiments/`. Its build script must disable the historical install step and keep outputs separate. `ACMDM_STREAM_RESET` is an asynchronous-stream message and must not be presented as a synchronous seek fix; async support requires a separate design. Do not turn experiments into an ACM release product, add them to product release gates, or alter the preserved `legacy/vorbis.acm` binary.
- Keep personal information, credentials, machine paths and account identifiers out of committed records.

## Branch lifecycle and handoff

- `development` is the only routine development branch. `master` is the default/entry-point and release branch; it must carry the current startup instructions, project handoff, branch policy, release policy, and CI branch-management configuration. Synchronize these operating files from `development` through reviewed PRs. Versioned snapshot branches are immutable records, not work branches.

- Maintain `docs/project/BRANCH-REGISTER.md` on `development` as the canonical branch inventory and lifecycle ledger; promote its current copy to `master` with the rest of the operating documentation.
- Before creating a branch, record its exact name, base ref/SHA, purpose, scope, acceptance criteria, successor/recipient, intended disposition, and deletion trigger in the register; commit that plan before creating the ref. Record the actual starting SHA immediately afterward.
- Before deleting a branch, record its exact HEAD SHA, why its purpose is complete, where its work was handed off (successor commit or merged PR), and the evidence that no unique commits, open PRs, active CI dependencies, or required artifacts remain. Obtain explicit user approval for the specific ref before deletion.
- After deletion, verify the ref is absent and record the date and evidence. If a ref disappears outside this process, mark it `absent-unverified`; never infer who deleted it or when.
- Disposition must be explicit: `long-lived`, `archive`, `temporary-delete`, `pending-delete`, or `absent-unverified`. Never delete an archive solely because it is old or behind.
- Perform routine implementation, maintenance, and CI fixes on `development`. Create a separate branch only when the task genuinely requires isolation or the user requests it; record it in the branch register.

## Documentation ownership
- docs/project/PROJECT-STATUS.md: current cross-repository snapshot, priorities, blockers and next actions.
- GitHub Issues: individual tasks, acceptance criteria, discussion and evidence; #2 is the integration tracker, #3 the DirectShow segment-stop investigation.
- Component READMEs/design documents: stable specifications and build/use instructions.
- ffmpeg/INTEGRATION-STATUS.md: detailed technical evidence and historical experiments.
- docs/project/CI-OPERATIONS.md: CI policy and operational procedures, not the global project tracker.

## End of session / handoff
Update docs/project/PROJECT-STATUS.md only when branch, verified commit/run IDs, blockers, next action, or user decisions change. Keep it concise; put detailed experiment/failed-run evidence in the owning document or docs/development/history/. Update affected issues with evidence and link to the status file; do not duplicate the entire log. Mark stale results as historical. Record any unverified result as unverified. Update CHANGELOG.md only for user-visible changes. Keep README and docs indexes current. Never rely on chat memory alone.

## Reusable status template
- Snapshot date and branch:
- Objective and scope:
- Component status (verified / in progress / blocked):
- Latest verified commit and CI run links:
- Open issues and acceptance criteria:
- Next actions in priority order:
- Operational constraints / pending decisions:
- Evidence and design links:

## Release continuity rule
- Treat the top Alpha 5 release decision and live handoff section in docs/project/PROJECT-STATUS.md as the authoritative current decision record; older dated sections are historical evidence and may be superseded.
- Do not re-open user-deferred acceptance items (physical FFplay audio, live network input, DirectShow capture) or demand exhaustive player-specific seeking tests for Alpha 5.
- Do not ask the user to repeat host tests already recorded as completed. Clearly separate automated CI, user-confirmed manual tests, deferred scope, and genuine release blockers.
- Every continuation must begin by reading the repository handoff documents and checking the actual branch head, open issues, and latest Actions runs. Every session must end by committing updated progress/decisions/blockers to docs/project/PROJECT-STATUS.md and the relevant issue. Chat history is not the project ledger.