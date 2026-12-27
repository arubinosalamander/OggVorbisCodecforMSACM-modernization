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

## Mandatory pre-merge backup and promotion procedure

Before promoting a release candidate from `development` to `master`, preserve **both branch tips independently**. These backups are mandatory; an existing release snapshot is not a substitute unless it is verified to represent the exact required pre-operation tip and is explicitly designated for this release. **Backup creation is never automatic.** The operator must first review the proposed exact branch names and base SHAs and give an explicit GO for creating those backup refs. Until that GO is given, stop before branch creation; this procedure is not standing or implied authorization for an assistant, script, or workflow to create them.

1. **Back up `master` before merging.**
   - After the operator's explicit GO for this specific backup, create an immutable archive branch named `archive/master-yyyymmdd`, based on the exact current `master` HEAD.
   - This backup is mandatory even when `master` is expected to equal the previous development snapshot. Important or urgent changes may have been applied to both branches, so `master` may no longer represent that snapshot.
2. **Back up `development` before merging.**
   - After the operator's explicit GO for this specific backup, create an immutable backup branch named `(main-change-deliverable)-release-version-yyyymmdd`, based on the exact current `development` HEAD.
   - `development` is the only routine development branch. Every development-stage result must therefore be preserved before it is merged into `master`.
3. **Merge `development` into `master`.**
   - Use the approved, history-preserving merge procedure. Do not force-push or reset either branch.
4. **Verify the resulting commit identity.**
   - Confirm the merge commit has the expected pre-merge `master` and `development` parents.
   - Confirm the development backup still resolves to the exact pre-merge development SHA.
   - Confirm the resulting `master` tree equals the development backup tree. Do not require commit-SHA equality: a history-preserving merge makes `master` one merge commit ahead.
   - The master backup is intentionally the pre-merge master state and is not expected to match the post-merge tree.
   - If parent topology or tree equality is unexpected, stop and inspect the merge; do not reset or force-push.
5. **Release from the verified `master` commit.**
   - Confirm the exact `master` commit and follow the qualification, packaging, tag, and publication steps below. Do not build or publish from the backup branch or an unverified development tip.

Branch creation is still subject to the repository's branch-register process: record each planned branch before creating it, present the exact planned refs and base SHAs to the operator, and wait for an explicit GO covering those specific creations. **Do not create either backup automatically or merely because a release procedure has started.** A GO for one operation does not authorize other branch operations. This documented procedure defines the required sequence; it is not by itself authorization for an assistant or automation to create branches. Record each created branch's actual starting SHA and retain the backups unchanged as archive evidence.

## Completed promotion record — 2026-12-27

PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) was merged into `master` with a history-preserving merge at `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.

The pre-merge backups are:
- `archive/master-20261227` — exact pre-merge `master` tip `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`.
- `ffmpeg-v0.1.1-20261227` — exact pre-merge `development` tip `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`.

After the merge:
- `master` points to merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.
- `development` and `ffmpeg-v0.1.1-20261227` both point to `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`.
- The `master` merge commit has the same resulting tree as the development head. Therefore the three post-promotion trees are equal, but the three refs do **not** resolve to the same commit: `master` is one merge commit ahead. This is the expected result of the history-preserving merge used here.

Do not require commit-SHA equality across these refs after a merge commit is created. Verify instead that the development backup equals the pre-merge development SHA, that the merge commit has the expected parents, and that `master`'s tree equals the development backup's tree. Keep the pre-merge master backup distinct and unchanged. This completed record supersedes stale statements elsewhere in this checklist that describe the promotion as still pending.

## Release gates

Before creating a release tag:

1. Finish/confirm FFmpeg integration validation, including the full FATE/regression run and Windows portable-package checks. Physical speaker/backend and live network-input acceptance remain explicitly deferred from the current preview scope.
2. Confirm the existing DirectShow graph, Stop/Run, seek, and A/V timestamp CI evidence; describe known player-specific seeking limits accurately. Do not require physical capture-device acceptance or universal player coverage unless the next release scope explicitly adds them.
3. Finish MFT/CLI build, tests, COM registration checks, and package inspection.
4. Run the release ZIP validator against all three archives. Verify manifests share one full source commit/version/architecture, required files are present, test/build payloads are absent, and every bundled FFmpeg/MSYS2 runtime DLL has a corresponding license inventory and license text. Verify the FFmpeg executables dynamically link to the shipped shared DLLs, the exact corresponding source archive matches those binaries and includes the OVCM modifications, and the configure recipe/log is included. Record the current decision on external review accurately: the request for independent LGPL/dependency review was declined and closed. Do not claim an independent legal opinion or blanket compliance clearance; engineering/package checks remain technical evidence only.
5. Confirm that the release candidate is based on the already-integrated `master` commit. Do not merge additional work into `master` without explicit approval; run release-candidate checks against the exact approved source commit.
6. Confirm the next version tag is unused. Create an annotated tag on that `master` commit only.

The coordinated three-package pipeline is integrated into `master`. Historical master run [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all three package jobs, upstream FFmpeg FATE, and the three-ZIP assembly check; publication was skipped on the non-tag push. That historical FFmpeg artifact used a static-link build and is not the current FFmpeg release design. Subsequent work on `development` adopted the shared-DLL route and added the exact patched FFmpeg 9.1 corresponding-source archive, configure materials, runtime DLL inventory, and license texts (tracked in [Issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)). The current candidate still requires fresh ZIP/import-table/source integrity inspection and independent legal/compliance review; no legal conclusion is asserted. A partial release must fail rather than publish only whichever component happened to build successfully.

## Current master release candidate — 2026-12-27

The post-PR #19 `master` commit is `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. Its automatic master-push qualification is running as [52045006808](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52045006808). Source verification, change classification, canonical test-data validation, MFT/CLI, and DirectShow package jobs have passed. The FFmpeg package job is still running. FATE is skipped on a master push; the release-tag run must execute FATE before publication.

The master DirectShow package artifact contains both `vorbis_dshow.dll` and `vorbis_dshow_asc_s.dll`, with separate CLSIDs, and its manifest records source commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. The release operation for this promotion is an **in-place v0.1.1 asset refresh**: keep the existing `v0.1.1` tag and Release page identity fixed, and replace only the three ZIP assets with packages built from this approved master commit. Do not create `v0.1.2`, a second Release page, or move the existing tag. The package manifest must make the actual source commit explicit; it must not falsely claim that the old tag commit produced the new binaries.

## Current tag-run evidence — 2026-12-27

The fixed `v0.1.1` tag resolves to `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. Tag workflow run [51819162477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477) completed successfully. The source-verification, MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, release-assembly, and publish jobs all reported success. The three run artifacts remain available until 2027-01-01 UTC:
- artifact `17861641219`: `release-vorbis-mf-transform-x64`
- artifact `17863108667`: `release-vorbis-directshow-x64`
- artifact `17862797213`: `release-vorbis-ffmpeg-x64`

The existing assets were independently checked against the old tag-run packages and match those packages byte-for-byte. That confirms the old assets' provenance only; it does **not** qualify them as the assets for the newly promoted master source. The in-place refresh must use packages built from master merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`, then replace the same three filenames on the existing `v0.1.1` Release page. This technical inspection is not a legal opinion.

## Versioning decision

`v0.1.0-alpha.2` is already published and contains the MFT/CLI and DirectShow packages only. It predates the FFmpeg integration and must remain immutable.

`v0.1.1` is the coordinated three-product preview Release page to be refreshed in place. Keep tag `v0.1.1` fixed at its original SHA `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`; do not move or recreate it. The three currently attached ZIPs match the old tag-run artifacts, but the intended release update is to replace those assets with the three packages built from approved master commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. The new packages must identify their actual master source SHA in their manifests. The Release page version/identity remains `v0.1.1`; no `v0.1.2` tag or second Release page is part of this operation. `v0.1.0-alpha.5` remains an unpublished historical draft. Physical FFplay speaker/backend playback, live network input, and DirectShow capture-device acceptance remain deferred; player-specific seek behavior is documented as a limitation.

## Publish and verify

The current published release is [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1). This promotion explicitly refreshes its three assets in place while preserving the tag SHA `ad2ebc4901c9a9527928ee7fbb2d5921413e8599` and Release page URL.

1. Build all three packages from master merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`, not from the old v0.1.1 tag commit.
2. Run all qualification gates against that master commit, including all three Windows package jobs, FFmpeg FATE, and release assembly.
3. Verify all three manifests identify the actual master source SHA and Windows x64. The Release page remains labelled v0.1.1; do not falsify package provenance by claiming the old tag SHA produced these binaries.
4. Independently download/inspect all three ZIPs, hashes, CRCs, contents, DLL imports, corresponding source, and license/NOTICE materials.
5. Replace only the three existing asset files on the existing v0.1.1 Release page. Preserve the tag and page identity; do not create a second Release page or a v0.1.2 tag. Never publish a partial package set.
6. Issue #10's request for independent external LGPL/dependency review was declined and closed; do not claim an independent legal opinion or blanket compliance clearance.

**Workflow implementation gap:** the current `.github/workflows/release.yml` publishes only when the workflow ref is a tag, and a master-push package run stamps `version: master` and skips FATE. It therefore cannot yet perform the required master-source / existing-v0.1.1-Release refresh as one qualified workflow. Before publication, add an explicitly controlled manual path that (a) builds from the approved master SHA, (b) sets the package release-version field to `v0.1.1` without falsifying `source_commit`, (c) runs FATE and the full three-package assembly validator, and (d) uploads/replaces only the three named assets on the existing v0.1.1 Release without moving the tag.

The required assets are:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

If a future, explicitly approved asset change is made, verify the workflow succeeded, confirm all three asset names and hashes, download and inspect each ZIP, and check the Release body against [the release-page template](.github/RELEASE_TEMPLATE.md). If any package job fails, do not publish a partial release.


The master-only shared-change applicability audit is recorded in [docs/project/RELEASE-DESIGN.md](docs/project/RELEASE-DESIGN.md). Historical branches remain immutable snapshots; forward fixes are applied to the active integration line and then reconciled into master.

## Release page body template

Every coordinated GitHub Release must use [`.github/RELEASE_TEMPLATE.md`](.github/RELEASE_TEMPLATE.md) as its body. The template is part of the publication contract, not optional prose. It must identify the three packages and their product roles, direct users to each package README for installation, state the actual qualification scope without claiming universal compatibility, list known limitations/deferred acceptance, and describe the included source/license notices. Update the template when product scope or limitations change; do not rely solely on GitHub-generated commit notes.

## Historical scope decision

The earlier Alpha 5 scope discussion is retained in the unpublished draft `docs/releases/v0.1.0-alpha.5.md`. It is not the current release target. Current deferred acceptance items are listed in the versioning section above.

## Release title convention

Use the following title format for every coordinated GitHub Release:

`OggVorbisCodecforMSACM-Modernization — vX.Y.Z`

For the current release, the exact title is `OggVorbisCodecforMSACM-Modernization — v0.1.1`. The Git tag remains the bare version (`v0.1.1`); the title includes the project name, an em dash separator, and the same version. Keep the release title distinct from the release-notes body, which must follow [the release-page body template](.github/RELEASE_TEMPLATE.md).
