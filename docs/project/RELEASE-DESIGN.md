# Coordinated three-product release design

Tags: REL, MNG, SCP, DES, CI, SEC | Owner: `docs/project/RELEASE-DESIGN.md` | Updated: 2026-12-28

Current branch, tag, published-release, and validation state is maintained only in [PROJECT-STATUS.md](PROJECT-STATUS.md). This document defines the durable release architecture, package contract, and qualification policy; do not copy dated live-state snapshots here.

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

- Routine code, documentation, and CI changes occur on `development`. `development` is the canonical/latest documentation source, including this design, `RELEASING.md`, branch policy, and CI operations. Resolve documentation inconsistencies on `development`; do not create a documentation-only synchronization PR to `master`.
- `master` is the release/entry-point branch, not a parallel documentation authority. Its entry-point material should direct contributors to the current documentation on `development`. Documentation changes reach `master` only when included in an explicitly approved product/release-candidate promotion, or when a narrowly scoped entry-point change is separately authorized.
- Promote a reviewed product/release candidate to `master` through a history-preserving PR after applicable validation and explicit approval. This promotion PR is not a general-purpose documentation-sync mechanism.
- Before and after every release-candidate promotion, preserve only `master` according to the pre-/post-merge rules in [RELEASING.md](../../RELEASING.md). The latest pre-merge and post-merge refs and exact SHAs are maintained in [BRANCH-REGISTER.md](BRANCH-REGISTER.md). Pre-merge: compare current `master` against the latest post-merge backup (for the transition only, `archive/master-20261227` is accepted as the effective baseline despite one merge-commit difference); if the trees differ (ignoring pure merge-commit differences that do not change content), create `archive/master-yyyymmdd` from the exact pre-merge `master` HEAD. Post-merge: always create `<main-product>-<release-version>-yyyymmdd` from the exact post-merge `master` HEAD. After a history-preserving merge, verify the expected merge-parent topology, that the post-merge backup points to the exact post-merge `master` SHA, and that the resulting `master` tree equals the `development` tip that was merged. Do not require commit-SHA equality: the merge commit makes `master` one commit ahead even when the resulting tree is identical. If a pre-merge backup was created, it intentionally remains at the pre-merge master commit. Stop and investigate any unexpected tree or parent mismatch. Backup creation is never automatic. Before either ref is created, register the exact planned name and base SHA, present the proposed refs to the operator, and obtain an explicit GO for those specific branch creations. Do not create a backup merely because the release process has begun; this design is not authorization to create branches. See [RELEASING.md](../../RELEASING.md) for the operator checklist.
- Never force-push or move a published tag. Inspect live tags and Releases before each release; verify tag/source identity before attaching assets.
- Versioned snapshot branches are immutable evidence, not work branches.
- The operator procedure is [RELEASING.md](../../RELEASING.md); current branch lifecycle is [BRANCH-REGISTER.md](BRANCH-REGISTER.md); current validation and blockers are [PROJECT-STATUS.md](PROJECT-STATUS.md).

## History-preserving promotion verification

A normal merge commit creates a new commit on `master`; therefore ref-SHA equality between `master`, `development`, and the post-merge backup is not a valid post-merge invariant. The correct verification is:
1. Confirm the merge commit's first parent is the recorded pre-merge `master` tip and its second parent is the recorded pre-merge `development` tip (or confirm the exact parent order used by the merge method).
2. Confirm the post-merge backup resolves to the exact post-merge `master` SHA.
3. Compare the resulting `master` tree with the `development` tip that was merged. They must be identical when the merge introduces no additional conflict-resolution changes.
4. If a pre-merge backup was created, confirm it remains at the exact pre-merge `master` SHA and is not advanced.
5. If the trees differ, stop and inspect the merge result; do not “fix” the discrepancy with reset or force-push.

For the 2026-12-27 PR #19 promotion, `master` is merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`; `development` and `ffmpeg-v0.1.1-20261227` remain at `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`. The merge result has the same tree as the development backup. The exact pre-merge master backup is `archive/master-20261227` at `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`.

## Release page body template

Every GitHub Release must use [`.github/RELEASE_TEMPLATE.md`](../../.github/RELEASE_TEMPLATE.md) as its body. The body must not be only GitHub-generated commit notes. It must contain: release status/version context; the three exact asset names and concise product descriptions; Windows x64 requirement; package-specific README installation direction; tested scope and validation boundaries; known limitations and deferred physical-device/player acceptance; and source/attribution/license-material notes. Keep claims limited to evidence for the exact tag commit. The release workflow must publish this template body alongside the three validated ZIPs. Keep the published Release description and assets aligned with the verified release version.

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

## Release-note preparation: CHMEMO to CHANGELOG

Maintain user-visible change notes continuously, but decide the release version only when preparing an actual release.

- During ordinary development on `development`, record user-visible changes, compatibility effects, and limitations in [`docs/development/CHMEMO.md`](../development/CHMEMO.md). CHMEMO is an internal working memo.
- Keep the root [`CHANGELOG.md`](../../CHANGELOG.md) focused on user-visible changes expected in the next release under `## Unreleased`. Do not assign a version number or date during routine development.
- When a release is being prepared, review CHMEMO, determine the version through the project's versioning decision, and promote the reviewed notes into a dated, versioned CHANGELOG entry. For a prerelease, use the established `(prerelease)` suffix.
- Candidate validation must run against a commit that already contains the reviewed CHANGELOG content. A result for an earlier SHA does not validate a later changelog-bearing commit.
- If pre-merge validation fails or the candidate changes, update CHMEMO and the Unreleased/versioned notes to reflect the actual candidate, then rerun applicable checks. Do not clear CHMEMO.
- Once PR checks pass, continue with the documented backup and history-preserving promotion procedure.
- After the tag-triggered workflow and operator publication, clear completed CHMEMO entries after verifying that the versioned change summary describes what was delivered. Do not copy release asset names, asset lists, download links, or publication metadata into CHANGELOG; maintain those on the GitHub Release page.
- If the tag-triggered workflow fails after promotion, keep CHMEMO and the changelog notes. Correct the source on `development` and follow the documented new-PR/new-tag recovery path; do not rewrite or move an existing tag.

The normal release path does not require a manual full-pipeline `workflow_dispatch` preflight. The required PR checks and the single tag-triggered release run retain their distinct roles.

## Normative release execution: one tag run, no duplicate preflight

For an ordinary coordinated release, the tag-triggered workflow is the **single authoritative release qualification and packaging run**. Required PR checks validate the changes before promotion. After those checks pass and the approved change is merged to `master`, do not run the full `workflow_dispatch` pipeline as an additional pre-release test against the same source. That duplicates the three Windows package builds and FFmpeg FATE, consumes CI time, and does not replace the tag run because only the tag run publishes the version-stamped packages to the draft Release.

The required sequence is:

1. Maintain CHMEMO during development and keep the next user-visible changes under `## Unreleased` in `CHANGELOG.md`. Decide the version and date when preparing the release, then create the versioned entry before candidate validation. Ensure the commit being validated contains the reviewed entry. Then, for an actual product/release candidate, open the explicitly authorized promotion PR to `master` and pass its required checks. Documentation-only corrections on `development` do not by themselves require a PR to `master` or delay the documentation source-of-truth update. Fix failures before merge by updating CHMEMO and CHANGELOG; do not add a manual full-pipeline run merely as routine release ceremony.
2. Execute the mandatory pre-/post-merge backup and reviewed, history-preserving promotion procedure in `RELEASING.md`. Each backup ref requires the operator's explicit approval before creation.
3. Verify the resulting `master` merge commit, expected parents, tree equality with the merged `development` tip, that the post-merge backup points to the post-merge `master`, and successful PR checks. Verify that the next version tag is unused.
4. Prepare the Draft Release with canonical title `OggVorbisCodecforMSACM-Modernization — vX.Y.Z`, bare tag `vX.Y.Z`, and body from `.github/RELEASE_TEMPLATE.md`. The `softprops/action-gh-release` name input must use the same canonical title, not a tag-only or “three-product preview” title.
5. Create and push one annotated version tag on the verified `master` commit. This push starts the release workflow.
6. Let that one tag run perform source verification, all three Windows x64 package builds, FFmpeg FATE, exact three-ZIP assembly/package validation, and attachment of the three ZIPs to the existing Draft Release. Do not manually attach branch/manual-run CI artifacts. Wait for all required jobs and asset attachment to finish.
7. Verify the tag target, successful FATE/package/assembly/publication jobs, canonical Draft title/body/prerelease state, and exactly these three assets: `vorbis-mf-transform-x64.zip`, `vorbis-directshow-x64.zip`, and `vorbis-ffmpeg-x64.zip`. Confirm their manifests identify the same tag version, source commit, and Windows x64 architecture.
8. Verify that the versioned `CHANGELOG.md` entry accurately describes the user-visible changes delivered. Do not add Release asset names, asset lists, download links, or publication metadata to CHANGELOG; those belong on the GitHub Release page.
9. The human operator performs the final GitHub Publish release action. Automation and assistants prepare and verify the draft; they do not publish it without the operator's explicit instruction.

### Permitted manual dispatches

A manual `workflow_dispatch` is reserved for a concrete operational need that PR checks and the tag run do not cover, such as the explicitly requested canonical test-data refresh or targeted diagnosis of a workflow change before release. It is not a mandatory pre-release qualification stage. A manual run's artifacts are diagnostic/previews, not final Release assets. If used for diagnosis, document the reason and do not repeat already successful full builds without a specific need.

### Failure handling and duplicate-work avoidance

If the tag run fails, identify the exact failed job and step from its logs. Fix the cause on `development`, promote through the reviewed backup/PR procedure, and use a new unused version tag for the corrected candidate. Never treat a green manual run against another ref as qualification of the tagged commit, and never silently retarget a tag. If all package jobs passed and only draft metadata needs correction, correct and verify the draft without rebuilding unchanged packages. Rerun only failed work when safe and supported; do not start a second unrelated full pipeline.

