# Coordinated release design: four product deliverables

Tags: REL, MNG, SCP, DES, CI, SEC | Owner: `docs/project/RELEASE-DESIGN.md` | Updated: 2026-12-28

Current branch, tag, published-release, and validation state is maintained only in [PROJECT-STATUS.md](PROJECT-STATUS.md). This document defines the durable release architecture, package contract, and qualification policy; do not copy dated live-state snapshots here.

## Release package set

Every coordinated release contains exactly four independently downloadable product ZIPs, built from the same tagged source commit and architecture: MFT/CLI, DirectShow, FFmpeg 9.1, and the OVCM Repair package (which contains separate Repair and Mode Converter executables).

| Asset | Product | Required contents |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | Media Foundation Transform / CLI | MFT DLL, CLI tools, install/uninstall scripts, README, Japanese and English OVCM codec references, manifests, required license/attribution notices |
| `vorbis-directshow-x64.zip` | Two independently selectable DirectShow filters | Baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll` with separate CLSIDs, install/uninstall scripts, README, Japanese and English OVCM codec references, manifests, required BaseClasses/project/codec notices |
| `vorbis-ffmpeg-x64.zip` | FFmpeg 9.1 integration | FFmpeg executables and shared runtime DLLs, OVCM bridge, usage/compatibility docs, Japanese and English OVCM codec references, manifest, exact patched corresponding-source archive, patch/configure provenance, required dependency licenses |
| `ovcm-repair-x64.zip` | Standalone OVCM Repair utility with the separate Mode Converter executable | `ovcm-repair.exe`, `mode-converter.exe`, Repair and Mode Converter documentation, Japanese and English OVCM codec references, manifest, project/original-code notices, RC3 and upstream libogg/libvorbis license texts |

Keep packages separate; they have different host dependencies and installation/registration behavior. Do not include canonical test fixtures, CI logs, build trees, debug outputs, or experimental ACM binaries.

## Workflow architecture

The release workflow is a fail-closed fan-in pipeline:

1. Build, test, stage, and upload the MFT/CLI package.
2. Build, test, stage, and upload the standalone Repair package with both Mode 3 table providers enabled. This also builds and tests the separate Mode Converter target; no independent converter build switch is used.
3. Build, register/unregister for smoke testing, test, stage, and upload the DirectShow package.
4. Build the OVCM bridge and pinned FFmpeg 9.1, run the portable package/runtime matrix, stage and upload the FFmpeg package.
5. Run upstream FFmpeg FATE against the same pinned source and OVCM patch.
6. Download the exact four package artifacts and validate names, non-empty ZIPs, manifests, package contents, licenses, and source/provenance.
7. Publish only after all required jobs and assembly validation succeed. A partial package set must never be published.

Component-aware branch CI may skip unaffected products/packages; release-tag qualification always runs all four packages and FFmpeg FATE.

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
- Repair + Mode Converter: Windows x64 build with ACM/V1 and upstream Mode 3 profile providers enabled; both executables and their tests are built in the same CMake build; package manifest/content/license validation confirms both executables and their documentation are in the single Repair ZIP.
- Shared test-data: validate manifest hashes, RIFF/Ogg/AVI structure and all six tags; run all affected consumers against unchanged committed fixtures.
- Release assembly: exactly four matching packages, same source SHA/version/architecture, no test fixtures or build artifacts, both Japanese and English OVCM codec references present in every package, all notices and manifests present.
- Security/supply-chain: action SHA pins, dependency provenance, CodeQL/security policy, license and runtime inventory review.

Automated tests prove only the exercised behavior. Keep actual-player compatibility and physical-device acceptance separate from CI claims.

## Branch and change policy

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

The GitHub Release title is a short product identifier, the exact version tag, and a concise release-specific subtitle:

`OVCM-M — vX.Y.Z — Release subtitle`

Use `OVCM-M` in the title because the full historical project name and product context are already explained in the Release body. Keep the subtitle short (normally 2–6 words), factual, and specific to the release's main user-visible change; do not reuse a generic subtitle across releases. Examples include `Compatibility & Modernization`, `Security and Stability`, and `Performance Improvements`. The examples are illustrative, not preset release classifications.

The bare Git tag and title version must match exactly. Store the complete approved title in `.github/RELEASE_TITLE.txt`; the tag-triggered workflow validates its version against the pushed tag and uses that value for the Draft Release title. Update this file during release preparation for each new version. The operator must approve the title together with the version, CHANGELOG entry, and Release body before promotion. Do not infer a subtitle automatically from commit messages. The body comes from [`.github/RELEASE_TEMPLATE.md`](../../.github/RELEASE_TEMPLATE.md).

## Release-note preparation: CHMEMO to CHANGELOG

The development memo and public changelog have separate purposes. Do not maintain parallel copies of development notes.

- During development, record user-visible changes, compatibility effects, limitations, and validation state in `docs/development/CHMEMO.md`. Keep supporting technical evidence in its owning document or `PROJECT-STATUS.md`.
- Do not populate or synchronize root `CHANGELOG.md` during routine development. Preserve its published version history; an empty `## [Unreleased]` heading may remain as a placeholder.
- The operator has selected **v0.2.0** as the next coordinated release. This version is fixed for the current release cycle and must be stated explicitly in CHMEMO and release tracking; do not call it undecided.
- When release preparation is explicitly started, create the dedicated release Issue, then review CHMEMO against the actual source diff and latest published Release. Compose the v0.2.0 CHANGELOG entry from confirmed user-facing changes only. This is a deliberate release-preparation task, not continuous synchronization.
- Before opening or merging the promotion PR, update `.github/RELEASE_TEMPLATE.md` with the complete user-facing Release body. Its `## 更新内容` section must match the versioned CHANGELOG entry and appear before `## ダウンロード`; remove placeholders, examples, empty bullets, and inapplicable headings.
- The operator must review and explicitly approve the v0.2.0 CHANGELOG entry, Release body, and title before the promotion PR. Candidate validation must run against a commit that already contains both approved documents.
- If pre-merge validation fails or the candidate changes, retain CHMEMO and revise the candidate release documents to reflect the actual candidate. Do not clear CHMEMO.
- After the tag-triggered workflow succeeds, inspect the generated Draft Release and compare its body with the versioned CHANGELOG. After operator publication, verify the live Release state, assets, and body/CHANGELOG consistency; only then clear completed CHMEMO entries.
- If the tag-triggered workflow fails after promotion, keep CHMEMO and candidate notes. Correct the source on `development` and follow the reviewed PR/new-unused-tag recovery path; do not rewrite or move an existing tag.

## Normative release execution: one tag run, no duplicate preflight

For an ordinary coordinated release, the tag-triggered workflow is the **single authoritative release qualification and packaging run**. Required PR checks validate the candidate before promotion. Do not run the full `workflow_dispatch` pipeline as an additional pre-release test against the same source.

1. During development, maintain CHMEMO as the working record. Do not add development notes to CHANGELOG; the next release target is v0.2.0.
2. At release preparation, create the dedicated release Issue. The operator specifies the next version and date.
3. Review CHMEMO and the actual source changes. Compose the v0.2.0 versioned CHANGELOG entry and update `.github/RELEASE_TEMPLATE.md` with the complete matching Release body. The `## 更新内容` section must be before `## ダウンロード`; no prompts or placeholders may remain.
4. Obtain the operator's explicit approval of the version, CHANGELOG entry, and Release body **before opening or merging the promotion PR**. The candidate commit must contain both approved documents. Pass required PR checks; fix failures on `development` before merge.
5. Execute the mandatory pre-/post-merge backup and reviewed, history-preserving promotion procedure in `RELEASING.md`. Each backup ref requires the operator's explicit approval before creation.
6. Verify the resulting `master` merge commit, expected parents, tree equality with the merged `development` tip, post-merge backup identity, and successful PR checks. Verify that the next version tag is unused.
7. Create and push one annotated version tag on the verified `master` commit. This push starts the release workflow. **Do not manually create a Draft Release.**
8. Let that one tag run perform source verification, all four Windows x64 package builds, FFmpeg FATE, exact four-ZIP assembly/package validation, and the final Draft Release operation. If every required job succeeds, `softprops/action-gh-release` creates or updates the Draft Release using:
   - approved title from `.github/RELEASE_TITLE.txt` (format `OVCM-M — vX.Y.Z — Release subtitle`);
   - the pushed bare version tag;
   - body from `.github/RELEASE_TEMPLATE.md`;
   - `prerelease: true` and `draft: true`;
   - the three validated ZIP assets.
9. Verify the tag target, successful FATE/package/assembly/Draft-creation jobs, canonical Draft title/body/prerelease state, and exactly these four assets: `vorbis-mf-transform-x64.zip`, `vorbis-directshow-x64.zip`, `vorbis-ffmpeg-x64.zip`, and `ovcm-repair-x64.zip`. Confirm their manifests identify the same tag version, source commit, and Windows x64 architecture. Compare the actual Draft body with CHANGELOG.
10. The human operator performs the final GitHub Publish release action. Automation and assistants do not publish without the operator's explicit instruction.
11. After publication, verify that the Release is no longer a draft, retains the intended prerelease status, title/body/assets, and still matches CHANGELOG. Only after this final reconciliation may completed CHMEMO entries be cleared.

### Permitted manual dispatches

A manual `workflow_dispatch` is reserved for a concrete operational need that PR checks and the tag run do not cover, such as the explicitly requested canonical test-data refresh or targeted diagnosis of a workflow change before release. It is not a mandatory pre-release qualification stage. A manual run's artifacts are diagnostic/previews, not final Release assets. If used for diagnosis, document the reason and do not repeat already successful full builds without a specific need.

### Failure handling and duplicate-work avoidance

If the tag run fails, identify the exact failed job and step from its logs. Fix the cause on `development`, promote through the reviewed backup/PR procedure, and use a new unused version tag for the corrected candidate. Never treat a green manual run against another ref as qualification of the tagged commit, and never silently retarget a tag. If all package jobs passed and only draft metadata needs correction, correct and verify the draft without rebuilding unchanged packages. Rerun only failed work when safe and supported; do not start a second unrelated full pipeline.

