# Repository working agreement

## Start of session
1. Read README.md and PROJECT-STATUS.md.
2. Inspect the current branch HEAD, relevant open issues and latest Actions results; do not assume the status snapshot is current.
3. Read component design/validation documents before changing code.

## Scope and changes
- Preserve the original ACM codec and its documentation. Keep modern MFT/CLI, DirectShow and FFmpeg integration changes scoped to their components.
- Prefer small, reviewable changes and regression tests. Do not claim a fix until the relevant tests pass on the affected platform.
- Keep canonical FFmpeg-generated AVI fixture artifacts immutable. DirectShow-specific compatibility transforms must operate only on downloaded test copies after artifact upload.
- For segment-stop validation, check PCM byte count and final media time, and compare the emitted PCM byte-for-byte with the corresponding prefix of the full-decode baseline.
- DirectShow A/V timing tests must verify that the video samples contain changing frame content; timestamp alignment alone is not evidence of visible synchronization.
- For video-bearing AVI fixtures, verify audio/video start and end timestamps during full playback and segment-stop within two video frames; do not infer graph synchronization from container metadata alone.
- Use the GitHub connector and hosted CI when working remotely. Do not assume a local checkout or ask the user to run local Git/PowerShell commands.
- Do not delete workflow runs, artifacts, releases, branches or issues without explicit approval and a reviewed selection. Preserve linked evidence and active runs.
- Follow ffmpeg/CI-OPERATIONS.md for CI scope, artifact retention and run-history policy. Documentation-only changes should not trigger full builds.
- Keep personal information, credentials, machine paths and account identifiers out of committed records.

## Documentation ownership
- PROJECT-STATUS.md: current cross-repository snapshot, priorities, blockers and next actions.
- GitHub Issues: individual tasks, acceptance criteria, discussion and evidence; #2 is the integration tracker, #3 the DirectShow segment-stop investigation.
- Component READMEs/design documents: stable specifications and build/use instructions.
- ffmpeg/INTEGRATION-STATUS.md: detailed technical evidence and historical experiments.
- ffmpeg/CI-OPERATIONS.md: CI policy and operational procedures, not the global project tracker.

## End of session / handoff
Update PROJECT-STATUS.md with branch, verified commit/run IDs, current blockers, next action and outstanding user decisions. Update affected issues with evidence and link to the status file; do not duplicate the entire log. Mark stale results as historical. Record any unverified result as unverified. Keep the README entry points current. Never rely on chat memory alone.

## Reusable status template
- Snapshot date and branch:
- Objective and scope:
- Component status (verified / in progress / blocked):
- Latest verified commit and CI run links:
- Open issues and acceptance criteria:
- Next actions in priority order:
- Operational constraints / pending decisions:
- Evidence and design links:
