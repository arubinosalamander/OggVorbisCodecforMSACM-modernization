# Coordinated three-product release design

Tags: REL, MNG, SCP, DES, CI, SEC | Owner: `docs/project/RELEASE-DESIGN.md` | Updated: 2026-12-26

## Current release state

- Published preview: [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1), a prerelease with three independent Windows x64 packages.
- `master` is the default/release branch; `development` is the only routine work branch.
- The v0.1.1 tag is immutable. The current development candidate has advanced beyond that tag. Binaries built from the current candidate must not replace v0.1.1 assets. Same-tag asset replacement is permitted only when binaries are built from the exact tagged commit and is explicitly approved; otherwise choose a new unused version after source promotion and validation.
- No new version/tag or asset replacement is authorized by this design document alone.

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
- Never force-push, move a published tag, or overwrite release assets before replacement artifacts are verified.
- Versioned snapshot branches are immutable evidence, not work branches.
- The operator procedure is [RELEASING.md](../../RELEASING.md); current branch lifecycle is [BRANCH-REGISTER.md](BRANCH-REGISTER.md); current validation and blockers are [PROJECT-STATUS.md](PROJECT-STATUS.md).

## Known release boundaries

- Original `vorbis.acm` remains historical/reference material and is not one of the modernization products.
- The six legacy WAVE tags are in scope. ACM seek experiments are non-release and must not be installed or packaged.
- FFmpeg AVI random-seek limitations are separate from DirectShow graph-seek results.
- Unchanged non-plus VBR WAVE headers can cause Windows WAVE Parser to estimate an incorrect duration. Document this limitation; do not silently rewrite the canonical corpus.
- Independent legal review and any user-deferred physical playback/capture acceptance must be tracked explicitly rather than inferred from CI.

