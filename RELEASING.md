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
| `vorbis-directshow-x64.zip` | `vorbis_dshow.dll`, DirectShow install/uninstall scripts, README, project/libogg/libvorbis licenses, and Microsoft DirectShow BaseClasses MIT license | DirectShow filter |
| `vorbis-ffmpeg-x64.zip` | Portable `ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`, shared FFmpeg DLLs, OVCM bridge DLL, SDL2 and required MinGW runtime DLLs, usage/compatibility notes, exact patched FFmpeg 9.1 corresponding-source archive, OVCM patch, configure recipe/log, and FFmpeg/runtime license texts | FFmpeg 9.1 integration |

Keep the packages separate. They have different host dependencies, installation procedures, and compatibility boundaries; a single combined installer would obscure those differences. Publish one GitHub Release so users can identify a matched set of component builds. Do not include test fixtures under `test-data/wav/` and `test-data/avi/`, generated diagnostics, or CI-only debug files in the FFmpeg release ZIP. CI test packages are not release packages. Validate the coordinated release artifacts separately.

## Release gates

Before creating a release tag:

1. Finish/confirm FFmpeg integration validation, including the full FATE/regression run and Windows portable-package checks. Physical speaker/backend and live network-input acceptance are explicitly deferred for Alpha 5.
2. Confirm the existing DirectShow graph, Stop/Run, seek, and A/V timestamp CI evidence; describe known player-specific seeking limits accurately. Do not require physical capture-device acceptance or universal player coverage for Alpha 5.
3. Finish MFT/CLI build, tests, COM registration checks, and package inspection.
4. Run the release ZIP validator against all three archives. Verify manifests share one full source commit/version/architecture, required files are present, test/build payloads are absent, and every bundled FFmpeg/MSYS2 runtime DLL has a corresponding license inventory and license text. Verify the FFmpeg executables dynamically link to the shipped shared DLLs, the exact corresponding source archive matches those binaries and includes the OVCM modifications, and the configure recipe/log is included. Obtain independent LGPL 2.1 legal/compliance review; do not infer legal approval from engineering checks or CI success.
5. Confirm that the release candidate is based on the already-integrated `master` commit. Do not merge additional work into `master` without explicit approval; run release-candidate checks against the exact approved source commit.
6. Confirm the next version tag is unused. Create an annotated tag on that `master` commit only.

The coordinated three-package pipeline is integrated into `master`. Historical master run [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all three package jobs, upstream FFmpeg FATE, and the three-ZIP assembly check; publication was skipped on the non-tag push. That historical FFmpeg artifact used a static-link build and is not the current FFmpeg release design. Subsequent work on `development` adopted the shared-DLL route and added the exact patched FFmpeg 9.1 corresponding-source archive, configure materials, runtime DLL inventory, and license texts (tracked in [Issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)). The current candidate still requires fresh ZIP/import-table/source integrity inspection and independent legal/compliance review; no legal conclusion is asserted. A partial release must fail rather than publish only whichever component happened to build successfully.

## Versioning decision

`v0.1.0-alpha.2` is already published and contains the MFT/CLI and DirectShow packages only. It predates the FFmpeg integration and must remain immutable.

**Target next version: `v0.1.0-alpha.5` (user-confirmed Alpha 5 candidate; verify the tag is unused immediately before release).** Keeping the alpha designation is appropriate for the first coordinated three-component release: FFmpeg support is version-pinned to upstream 9.1, broad real-world compatibility is not yet established, and the remaining FATE/integration gates must pass first. Do not create this tag until the independent LGPL/compliance review, source promotion, exact-candidate CI/package inspection, and explicit publication approval are complete. Physical FFplay speaker/backend playback, live network-input acceptance, and DirectShow capture-device acceptance are explicitly deferred for Alpha 5. Player-specific seek behavior is a documented limitation, not a demand for exhaustive compatibility testing.

## Publish and verify

From a clone with the final `master` fetched:

```sh
git switch master
git pull --ff-only origin master
git tag -a v0.1.0-alpha.5 HEAD -m "v0.1.0-alpha.5"
git push origin v0.1.0-alpha.5
```

The tag-triggered workflow must build all three packages from that tag, run the required tests, and create a prerelease with these exact assets:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

After publication, verify the workflow succeeded, confirm all three assets are attached, download and inspect each ZIP, and check the release notes accurately describe component scope and known limitations. If any package job fails, do not publish a partial release; fix the source on `master` and use a new unused version tag after validation. Never move or reuse a published tag.


The master-only shared-change applicability audit is recorded in [docs/project/RELEASE-DESIGN.md](docs/project/RELEASE-DESIGN.md). Historical branches remain immutable snapshots; forward fixes are applied to the active integration line and then reconciled into master.

## Alpha 5 scope decision — 2026-12-26

The user has identified the current candidate as Alpha 5 because multiple prior near-release attempts were withdrawn. This supersedes the provisional Alpha 3 version note above. Alpha 5 explicitly defers physical FFplay speaker/backend playback, live network-input acceptance, and DirectShow capture-device acceptance. User-confirmed playback in MPC-HC, MPC-BE, and WMP 32/64-bit is accepted as the manual DirectShow host evidence; no additional player-by-player compatibility campaign is required. Seeking differences between players are recorded as a known limitation, not an indefinite release blocker. Do not add ACM-path tests.

The remaining release blockers are: (1) independent LGPL 2.1 / bundled dependency compliance review in issue #10, (2) reconciliation/promotion of the active development candidate to canonical master under the existing branch policy, and (3) fresh coordinated CI and exact three-ZIP inspection against that exact release-candidate commit. Tag v0.1.0-alpha.5 only after the tag is confirmed unused and the user explicitly approves the concrete tag/publication operation.