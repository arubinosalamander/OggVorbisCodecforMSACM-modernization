# Releasing

The detailed package, workflow, qualification, branch-integration, and publication design is maintained in [`docs/project/RELEASE-DESIGN.md`](docs/project/RELEASE-DESIGN.md). This file is the operator-facing release checklist. PR #6 merged the initial pipeline into `master` at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`; subsequent fixes are developed on `development`. The default-branch handoff documents and CI branch-management updates are kept synchronized from `development` to `master` through reviewed PRs. Product release promotion, tagging, and publication remain subject to the release gates below.

A version tag on `master` produces **one GitHub Release containing three independently installable/downloadable Windows x64 ZIP packages**. The release is the coordinated distribution point for the MFT/CLI, DirectShow, and FFmpeg products. CI artifacts are previews only; they are not substitutes for release assets.

## Branch and source policy

- `development` is the active development branch for implementation, maintenance, documentation, and CI fixes.
- `master` is the default/entry-point and release branch. It carries current startup instructions and task handoff so fresh repository loads lead contributors to `development`.
- Keep operational documentation, branch policy, and CI branch-management changes synchronized to `master` through small, reviewed, history-preserving PRs. Routine engineering work remains on `development`.
- Promote product/release changes from `development` to `master` only after applicable validation gates and explicit release approval; do not use force-push or reset.
- `ffmpeg-v0.1.1-20261226` is the release snapshot for the current candidate. `ffmpeg-v0.1.0-20261225` and older snapshots are immutable historical references.
- `ffmpeg-integration` is a legacy branch name. Do not commit new work there; the active successor is `development`.
- Never tag the development branch or a component-only snapshot for a coordinated release. Create the coordinated release tag on the approved `master` commit only.
- `directshow-v0.1.0-20261224` and older alpha tags are historical; do not move or reuse them.
- The original ACM driver is retained in the repository but is not one of the three modernization packages in this release set.

## Release package set

Every coordinated release must attach all three assets, built from the exact same tagged source commit:

| Asset | Contents | Product |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, MFT install/uninstall scripts, README, required licenses | Media Foundation Transform and CLI |
| `vorbis-directshow-x64.zip` | `vorbis_dshow.dll` (baseline), `vorbis_dshow_asc_s.dll` (ASC_S), both CLSIDs, DirectShow install/uninstall scripts, README, manifests, project/libogg/libvorbis licenses, original-code attribution, and Microsoft DirectShow BaseClasses MIT license | Two independently selectable DirectShow filters built from the same source tree |
| `vorbis-ffmpeg-x64.zip` | Portable `ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`, shared FFmpeg DLLs, OVCM bridge DLL, SDL2 and required MinGW runtime DLLs, usage/compatibility notes, exact patched FFmpeg 9.1 corresponding-source archive, OVCM patch, configure recipe/log, and FFmpeg/runtime license texts | FFmpeg 9.1 integration |

Keep the packages separate. They have different host dependencies, installation procedures, and compatibility boundaries; a single combined installer would obscure those differences. Publish one GitHub Release so users can identify a matched set of component builds. Do not include test fixtures under `test-data/wav/` and `test-data/avi/`, generated diagnostics, or CI-only debug files in the FFmpeg release ZIP. CI test packages are not release packages. Validate the coordinated release artifacts separately.

## Release gates

Before creating a release tag:

1. Finish/confirm FFmpeg integration validation, including the full FATE/regression run and Windows portable-package checks. Physical speaker/backend and live network-input acceptance remain explicitly deferred from the current preview scope.
2. Confirm the existing DirectShow graph, Stop/Run, seek, and A/V timestamp CI evidence; describe known player-specific seeking limits accurately. Do not require physical capture-device acceptance or universal player coverage unless the next release scope explicitly adds them.
3. Finish MFT/CLI build, tests, COM registration checks, and package inspection.
4. Run the release ZIP validator against all three archives. Verify manifests share one full source commit/version/architecture, required files are present, test/build payloads are absent, and every bundled FFmpeg/MSYS2 runtime DLL has a corresponding license inventory and license text. Verify the FFmpeg executables dynamically link to the shipped shared DLLs, the exact corresponding source archive matches those binaries and includes the OVCM modifications, and the configure recipe/log is included. Record the current decision on external review accurately: the request for independent LGPL/dependency review was declined and closed. Do not claim an independent legal opinion or blanket compliance clearance; engineering/package checks remain technical evidence only.
5. Confirm that the release candidate is based on the already-integrated `master` commit. Do not merge additional work into `master` without explicit approval; run release-candidate checks against the exact approved source commit.
6. Confirm the next version tag is unused. Create an annotated tag on that `master` commit only.

The coordinated three-package pipeline is integrated into `master`. Historical master run [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all three package jobs, upstream FFmpeg FATE, and the three-ZIP assembly check; publication was skipped on the non-tag push. That historical FFmpeg artifact used a static-link build and is not the current FFmpeg release design. Subsequent work on `development` adopted the shared-DLL route and added the exact patched FFmpeg 9.1 corresponding-source archive, configure materials, runtime DLL inventory, and license texts (tracked in [Issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)). The current candidate still requires fresh ZIP/import-table/source integrity inspection and independent legal/compliance review; no legal conclusion is asserted. A partial release must fail rather than publish only whichever component happened to build successfully.

## Versioning decision

`v0.1.0-alpha.2` is already published and contains the MFT/CLI and DirectShow packages only. It predates the FFmpeg integration and must remain immutable.

The currently published coordinated preview is `v0.1.1` (prerelease), with three product ZIPs. Do not create or move `v0.1.0-alpha.5`; its file under `docs/releases/` is an unpublished historical draft. The next release version is not selected. The current development candidate contains changes after the published v0.1.1 tag, so corrected binaries must not be attached to that release unless they are built from the exact tagged source commit and the asset replacement is explicitly approved. If fixes require newer source, choose a new unused version and tag only after promotion, validation, ZIP inspection, and explicit approval. Physical FFplay speaker/backend playback, live network input, and DirectShow capture-device acceptance remain deferred; player-specific seek behavior is documented as a limitation.

## Publish and verify

The current published release is [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1), tagged on the release commit. The release tag is immutable. Before any new publication or asset replacement:

1. Identify the exact source commit represented by the intended binaries.
2. Confirm whether the operation is a same-tag asset replacement (only if binaries exactly match the existing tag) or a new version release (if source has advanced).
3. Run all applicable gates against that exact commit and inspect all three ZIPs, manifests, DLL imports, corresponding source, and license/NOTICE contents.
4. Obtain explicit approval for the exact version/tag and publication action. Issue #10's request for independent external LGPL/dependency review was declined and closed; do not claim an independent legal opinion or blanket compliance clearance.
5. Never move a published tag, overwrite assets before replacement artifacts are verified, or publish a partial package set.

The required assets are:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

After publication, verify the workflow succeeded, confirm all three assets are attached, download and inspect each ZIP, and check the release notes accurately describe component scope and known limitations. If any package job fails, do not publish a partial release.


The master-only shared-change applicability audit is recorded in [docs/project/RELEASE-DESIGN.md](docs/project/RELEASE-DESIGN.md). Historical branches remain immutable snapshots; forward fixes are applied to the active integration line and then reconciled into master.

## Historical scope decision

The earlier Alpha 5 scope discussion is retained in the unpublished draft `docs/releases/v0.1.0-alpha.5.md`. It is not the current release target. Current deferred acceptance items are listed in the versioning section above.
