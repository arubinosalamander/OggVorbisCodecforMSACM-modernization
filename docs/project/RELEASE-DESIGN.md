# Coordinated three-product release design

Tags: REL, MNG, SCP, DES, CI, SEC | Owner: `docs/project/RELEASE-DESIGN.md` | Updated: 2026-12-26

## Current release state

- Published preview: [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1), a prerelease with three independent Windows x64 packages.
- `master` is the default/release branch; `development` is the only routine work branch.
- Keep the v0.1.1 tag fixed at `ad2ebc4901c9a9527928ee7fbb2d5921413e8599`. Direct inspection on 2026-12-27 verified that the three existing Release ZIP manifests identify the exact tag SHA, version `v0.1.1`, and `Windows x64`; their SHA-256 values match the existing Release asset digests. The tag workflow [51819162477](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51819162477) passed all three package jobs, FFmpeg FATE, release assembly, and publish. The old tag-run assets match the old tag-run packages, but this does not satisfy the current promotion. The intended operation is to replace the same three assets in place with packages built from master merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`, while preserving the existing v0.1.1 tag SHA and Release page identity. The package manifests must identify the actual master source SHA. Do not create v0.1.2 or move the tag.
- The v0.1.1 DirectShow ZIP correctly contains only the baseline filter because its fixed tag predates the ASC_S variant now integrated by PR #19. The current master DirectShow artifact contains both variants and identifies master merge SHA `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`. Do not replace a v0.1.1 asset with a package from a different commit. A release of the current master deliverables requires a new, unused tag on the approved master commit; no version number or tag creation is authorized here.\n- Current master push qualification [52045006808](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52045006808) is in progress. MFT/CLI and DirectShow have passed; FFmpeg packaging is running; FATE is skipped on branch pushes and remains required on a release tag.\n- No new version/tag or asset replacement is authorized by this design document alone.

## Release package set

Every coordinated release contains exactly three independently installable/downloadable ZIPs, built from the same tagged source commit and architecture.

| Asset | Product | Required contents |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | Media Foundation Transform / CLI | MFT DLL, CLI tools, install/uninstall scripts, README, manifests, required license/attribution notices |
| `vorbis-directshow-x64.zip` | Two independently selectable DirectShow filters | Baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll` with separate CLSIDs, install/uninstall scripts, README, manifests, required BaseClasses/project/codec notices |
| `vorbis-ffmpeg-x64.zip` | FFmpeg 9.1 integration | FFmpeg executables and shared runtime DLLs, OVCM bridge, usage/compatibility docs, manifest, exact patched corresponding-source archive, patch/configure provenance, required dependency licenses |

Keep packages separate; they have different host dependencies and installation/registration behavior. Do not include canonical test fixtures, CI logs, build trees, debug outputs, or experimental ACM binaries.

## Workflow architecture

The release workflow is a fail-closed fan-in pipeline:

1. Build, test, stage, and upload the MFT/CLI package.
2. Build, register/unregister for smoke testing, test, stage, and upload the DirectShow package.
3. Build the OVCM bridge and pinned FFmpeg 9.1, run the portable package/runtime matrix, stage and upload the FFmpeg package.
4. Run upstream FFmpeg FATE against the same pinned source and OVCM patch.
5. Download the exact three package artifacts and validate names, non-empty ZIPs, manifests, package contents, and source/provenance.
6. Publish only after all required jobs and assembly validation succeed. A partial package set must never be published.

Component-aware branch CI may skip unaffected products; release-tag qualification always runs all three packages and FATE.

## Reproducibility and package integrity

- Build all packages from one exact tag/source SHA, version, and x64 architecture.
- Stage each ZIP in a dedicated empty directory. Never zip a build directory.
- Record toolchain identity, source revision, dependency versions, and bundled runtime DLL ownership/licenses in manifests.
- FFmpeg upstream is pinned to immutable n9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. The package must include the corresponding source with the exact OVCM patch, the patch itself, configure recipe/log, and dependency license inventory.
- FFmpeg package validation must run without MSYS2 runtime directories on PATH and confirm the actual PE imports are satisfied by shipped DLLs.
- Do not claim legal approval from build success. License scope, original ACM attribution, bundled dependency notices, and LGPL obligations must be documented accurately. The request for independent external review in issue #10 was declined and closed; no independent legal opinion or blanket compliance conclusion is claimed. If qualified legal sign-off becomes a release requirement, obtain explicit approval to reopen that work.

## Qualification gates

Before a new tag/publication:

- MFT/CLI: Windows x64 build, CTest, COM activation/registration smoke tests, package manifest and ZIP inspection.
- DirectShow: Windows x64 build, graph/seek/A/V matrix, registration smoke tests, package inspection. Describe WAV Parser metadata limitations accurately.
- FFmpeg: pinned-source patch/idempotency checks, bridge tests, Linux and Windows runtime/package matrix, supported container tests, upstream FATE, clean-PATH package validation, source archive and license checks.
- Shared test-data: validate manifest hashes, RIFF/Ogg/AVI structure and all six tags; run all affected consumers against unchanged committed fixtures.
- Release assembly: exactly three matching packages, same source SHA/version/architecture, no test fixtures or build artifacts, all notices and manifests present.
- Security/supply-chain: action SHA pins, dependency provenance, CodeQL/security policy, license and runtime inventory review.

Automated tests prove only the exercised behavior. Keep actual-player compatibility and physical-device acceptance separate from CI claims.

## Branch and change policy

- Routine code, docs, and CI changes occur on `development`.
- Promote a reviewed release candidate to `master` through a history-preserving PR after applicable validation and explicit approval.
- Before every release-candidate promotion, create two immutable pre-merge backups: `archive/master-yyyymmdd` from the exact pre-merge `master` HEAD, and `(main-change-deliverable)-release-version-yyyymmdd` from the exact pre-merge `development` HEAD. Both are mandatory because `master` may contain urgent changes not represented by the prior development snapshot, and `development` is the sole routine development branch. After a history-preserving merge, verify the expected merge-parent topology, that the development backup still points to the exact pre-merge development SHA, and that the resulting `master` tree equals the development backup tree. Do not require commit-SHA equality: the merge commit makes `master` one commit ahead even when the resulting tree is identical. The master backup intentionally remains at the pre-merge master commit. Stop and investigate any unexpected tree or parent mismatch. Backup creation is never automatic. Before either ref is created, register the exact planned name and base SHA, present both proposed refs to the operator, and obtain an explicit GO for those specific branch creations. Do not create a backup merely because the release process has begun; this design is not authorization to create branches. See [RELEASING.md](../../RELEASING.md) for the operator checklist.
- Never force-push or move a published tag. For the current v0.1.1 refresh, preserve the tag SHA and Release page identity but replace the three existing ZIP assets with master-built packages from the approved merge SHA. The existing ZIPs matching the old tag-run artifacts is not a reason to skip this refresh. Any replacement must pass independent package inspection and the full qualification gates.
- Versioned snapshot branches are immutable evidence, not work branches.
- The operator procedure is [RELEASING.md](../../RELEASING.md); current branch lifecycle is [BRANCH-REGISTER.md](BRANCH-REGISTER.md); current validation and blockers are [PROJECT-STATUS.md](PROJECT-STATUS.md).

## History-preserving promotion verification

A normal merge commit creates a new commit on `master`; therefore ref-SHA equality between `master`, `development`, and the development backup is not a valid post-merge invariant. The correct verification is:
1. Confirm the merge commit's first parent is the recorded pre-merge `master` tip and its second parent is the recorded pre-merge `development` tip (or confirm the exact parent order used by the merge method).
2. Confirm the development backup remains at the exact pre-merge development SHA.
3. Compare the resulting `master` tree with the development backup tree. They must be identical when the merge introduces no additional conflict-resolution changes.
4. Confirm the master backup remains at the exact pre-merge master SHA and is not advanced.
5. If the trees differ, stop and inspect the merge result; do not “fix” the discrepancy with reset or force-push.

For the 2026-12-27 PR #19 promotion, `master` is merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`; `development` and `ffmpeg-v0.1.1-20261227` remain at `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`. The merge result has the same tree as the development backup. The exact pre-merge master backup is `archive/master-20261227` at `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`.

## Release page body template

Every GitHub Release must use [`.github/RELEASE_TEMPLATE.md`](../../.github/RELEASE_TEMPLATE.md) as its body. The body must not be only GitHub-generated commit notes. It must contain: release status/version context; the three exact asset names and concise product descriptions; Windows x64 requirement; package-specific README installation direction; tested scope and validation boundaries; known limitations and deferred physical-device/player acceptance; and source/attribution/license-material notes. Keep claims limited to evidence for the exact tag commit. The release workflow must publish this template body alongside the three validated ZIPs. For this in-place v0.1.1 refresh, keep the existing page identity and replace only its three ZIP assets after the master-source qualification path passes.

## Known release boundaries

- Original `vorbis.acm` remains historical/reference material and is not one of the modernization products.
- The six legacy WAVE tags are in scope. ACM seek experiments are non-release and must not be installed or packaged.
- FFmpeg AVI random-seek limitations are separate from DirectShow graph-seek results.
- Unchanged non-plus VBR WAVE headers can cause Windows WAVE Parser to estimate an incorrect duration. Document this limitation; do not silently rewrite the canonical corpus.
- Independent legal review and any user-deferred physical playback/capture acceptance must be tracked explicitly rather than inferred from CI.

## Release title convention

The GitHub Release title is a separate, standardized field; it is not the release-notes body and is not generated from the asset names. Use this exact format for every coordinated release:

`OggVorbisCodecforMSACM-Modernization — vX.Y.Z`

The Git tag remains the bare version string (for example, `v0.1.1`). The Release title uses the canonical project name, an em dash, and that same version. For the current v0.1.1 release, use `OggVorbisCodecforMSACM-Modernization — v0.1.1`. The body continues to follow [`.github/RELEASE_TEMPLATE.md`](../../.github/RELEASE_TEMPLATE.md).
