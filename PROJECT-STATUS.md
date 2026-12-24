# Project status and handoff

Snapshot: 2026-12-25
Active work branch: `ffmpeg-integration`
Canonical release branch: `master`
Historical snapshots: `archive/master-legacy`, `directshow-v0.1.0-20261224`

This file is the current cross-component handoff. Older chronological notes from earlier snapshots were removed from this top-level status and should not be used as current state. Detailed technical experiment history remains in [FFmpeg integration status](ffmpeg/INTEGRATION-STATUS.md).

## Objective

Preserve the original ACM codec and complete three independent Windows x64 deliverables:

1. Media Foundation Transform / CLI
2. DirectShow filter
3. FFmpeg 9.1 integration

Complete and validate FFmpeg on `ffmpeg-integration`, reconcile that work with all master-only history through a reviewable master-based integration branch/PR, merge the validated result into `master`, and build all three packages from the resulting `master` commit. Do not release from the feature branch.

## Current component status

| Component | Latest verified state | Remaining release work |
|---|---|---|
| Original ACM | Source, installation files, and original documentation remain preserved. | No original-driver fixture work is in the current release scope. |
| MFT / CLI | Windows x64 build, four CTests, COM registration checks, and package generation passed in run [51654067139](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51654067139). A current development artifact is available from [run 51663420490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663420490). | Rebuild and inspect the final release ZIP from the integrated `master` commit; include complete notices and manifest. |
| DirectShow | Integrated Windows validation previously passed 14/14 CTests, including six-tag seeking, Stop/Run, segment-stop PCM-prefix, and moving-picture A/V timestamp matrices ([run 51657054675](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054675)). A separate targeted package artifact is available from [run 51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812). | Confirm the latest targeted Pause/Run and integrated runs; rebuild and inspect the final release ZIP from `master`. |
| FFmpeg | Linux FFmpeg 9.1 runtime integration passed in [run 51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696). The Windows portable-package job succeeded and uploaded the development artifact `ovcm-ffmpeg-windows-x64` in [run 51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683); the whole workflow also contains a separate DirectShow job and must not be called complete based only on the package job. | Confirm FATE suite completion, latest Windows/DirectShow matrices, and produce a clean end-user ZIP without fixtures, logs, or source/build trees. |
| Coordinated release | Not implemented yet. Published `v0.1.0-alpha.2` remains immutable and contains only MFT/CLI and DirectShow assets. | Implement three independent package jobs plus a success-only publish fan-in. |

## Current CI evidence and artifact boundaries

- FFmpeg Linux runtime: [51663847696](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847696) — successful six-tag integration/runtime validation.
- FFmpeg Windows: [51663847683](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663847683) — the `windows-package` job succeeded; artifact `ovcm-ffmpeg-windows-x64` is a CI test package, not a release ZIP. The same workflow's separate DirectShow job is not implied to have passed.
- MFT/CLI: [51663420490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51663420490) — development artifact `vorbis-mf-transform-x64`.
- DirectShow: [51657054812](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51657054812) — development artifact `vorbis-directshow-x64`.
- FATE: [51665010740](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51665010740) was corrected after the first attempt exposed missing bridge linkage. Do not mark the FATE gate complete until the corrected workflow has built/linked FFmpeg, synchronized samples, and run the suite successfully.

CI artifacts expire and are not GitHub Release assets. Do not include generated AVI fixtures, test media, configure logs, comparison scripts, CI diagnostics, or a full FFmpeg source/build tree in end-user packages.

## Release target

One GitHub prerelease, built from one tagged `master` commit, with three separate ZIPs:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

The FFmpeg ZIP must contain the portable executable, OVCM bridge, only required runtime DLLs, user documentation, manifest, and all applicable project/FFmpeg/codec/runtime notices and source/patch attribution. Each package must be staged from an empty directory. The publish job must depend on all three package jobs and must not run if any package job fails, is cancelled, or is skipped.

The existing tag-triggered `.github/workflows/release.yml` still has one combined Windows job and publishes only MFT/CLI and DirectShow. The three-package release pipeline is a remaining implementation task, not a completed feature.

Provisional next version: `v0.1.0-alpha.3`. Do not create the tag until every release gate passes on the integrated `master` commit. Never move or reuse published tags.

## Branch and history policy

- `ffmpeg-integration` is the only active FFmpeg work branch.
- `master` remains canonical and must retain all master-only commits.
- `archive/master-legacy` and `directshow-v0.1.0-20261224` are historical snapshots; do not add commits to them.
- Once FFmpeg integration is complete, prepare a reviewable integration branch from current `master`, reconcile the feature branch into it, and preserve the master-only history. Do not force-update `master` or blindly cherry-pick the entire divergent commit set.
- After successful integration into `master`, rename the completed feature ref to `ffmpeg-v0.1.0-YYYYMMDD` (expected date-based name: `ffmpeg-v0.1.0-20261225`). Verify that the renamed ref points to the exact former feature tip before deleting the old ref. Do not rename before the merge succeeds.

The historical progression describes project work sequence, not guaranteed linear Git ancestry. See [release design](RELEASE-DESIGN.md) for the master-only applicability audit and reconciliation procedure.

## Remaining work, in execution order

1. Complete current FFmpeg FATE, DirectShow Pause/Run, and integrated Windows validation; update evidence from actual completed runs only.
2. Implement the release pipeline as separate MFT/CLI, DirectShow, and FFmpeg package jobs plus a fourth success-only publish job.
3. Add clean staging, package manifests, project/root license and dependency notices, and immutable FFmpeg source/patch attribution.
4. Validate each ZIP from an extracted clean directory and verify that the three packages derive from the same source commit.
5. Refresh branch heads and merge-base comparisons; create the master-based integration branch and reconcile all master-only changes without modifying historical snapshots.
6. Run the complete release-candidate matrix on the combined tree, merge the reviewed result to `master`, then build all three release packages from that exact commit.
7. Only after all gates pass, create the unused annotated alpha tag and verify all three release assets.
8. After successful integration, preserve the feature tip under `ffmpeg-v0.1.0-20261225`.

## Operational constraints

- Use hosted CI and repository history as the validation source; do not assume a local checkout.
- Do not prune workflow history or artifacts as part of release work without a separate explicit approval.
- Never report queued, running, cancelled, or partial workflow jobs as successful.
- Keep historical branches immutable.
- Update this file after meaningful implementation or validation changes, recording exact commit SHAs and run IDs.
