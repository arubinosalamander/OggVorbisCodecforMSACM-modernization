# Releasing

The detailed package, workflow, qualification, branch-integration, and publication design is maintained in [`RELEASE-DESIGN.md`](RELEASE-DESIGN.md). This file is the operator-facing release checklist.

A version tag on `master` produces **one GitHub Release containing three independently installable/downloadable Windows x64 ZIP packages**. The release is the coordinated distribution point for the MFT/CLI, DirectShow, and FFmpeg products. CI artifacts are previews only; they are not substitutes for release assets.

## Branch and source policy

- `master` is the canonical branch for release commits and tags.
- Historical work sequence: `archive/master-legacy` → `directshow-v0.1.0-20261224` → `ffmpeg-integration` → `master`. This is the intended progression; current refs have diverged and their behind-side commits must be reconciled, not discarded.
- Complete FFmpeg qualification on `ffmpeg-integration`; reconcile it with current `master` through a reviewable integration branch/PR while preserving all 23 master-only commits; merge the validated result into `master` and release only from that resulting `master` commit.
- After successful integration, rename `ffmpeg-integration` to `ffmpeg-v0.1.0-YYYYMMDD` (use the project version and integration date, not the upstream FFmpeg release number), verify the renamed ref retains the exact old tip, and keep it as a historical snapshot. Do not rename it before integration succeeds.
- Never tag `ffmpeg-integration` or a component-only snapshot for a coordinated release.
- `directshow-v0.1.0-20261224` and the older alpha tags are historical; do not move or reuse them.
- The original ACM driver is retained in the repository but is not one of the three modernization packages in this release set.

## Release package set

Every coordinated release must attach all three assets, built from the exact same tagged source commit:

| Asset | Contents | Product |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, MFT install/uninstall scripts, README, required licenses | Media Foundation Transform and CLI |
| `vorbis-directshow-x64.zip` | `vorbis_dshow.dll`, DirectShow install/uninstall scripts, README, project/libogg/libvorbis licenses, and Microsoft DirectShow BaseClasses MIT license | DirectShow filter |
| `vorbis-ffmpeg-x64.zip` | Portable `ffmpeg.exe`, OVCM bridge DLL, required MinGW runtime DLLs, usage/compatibility notes, FFmpeg and runtime license texts, FFmpeg 9.1 patch/source attribution | FFmpeg 9.1 integration |

Keep the packages separate. They have different host dependencies, installation procedures, and compatibility boundaries; a single combined installer would obscure those differences. Publish one GitHub Release so users can identify a matched set of component builds. Do not include test fixtures such as `test-data/OVCM.AVI`, generated diagnostics, or CI-only debug files in the FFmpeg release ZIP. The current FFmpeg CI test package is not itself a release package and must be split/cleaned before publication.

## Release gates

Before creating a release tag:

1. Finish FFmpeg integration validation, including the full FATE/regression run and Windows portable-package checks.
2. Finish the DirectShow graph, Stop/Run, seek, and A/V timestamp matrices; describe any remaining manual/player compatibility limits accurately.
3. Finish MFT/CLI build, tests, COM registration checks, and package inspection.
4. Run the release ZIP validator against all three archives. Verify manifests share one full source commit/version/architecture, required files are present, test/build payloads are absent, and every bundled FFmpeg runtime DLL has a corresponding license inventory and license text.
5. Integrate the validated work into `master`. Run the release-candidate checks against the exact resulting `master` commit.
6. Confirm the next version tag is unused. Create an annotated tag on that `master` commit only.

The feature-branch implementation has independent build/package jobs for MFT/CLI, DirectShow, and FFmpeg, a full FFmpeg FATE gate, a ZIP content/provenance validator in the artifact assembly and publish jobs, and a publish job that waits for every gate before attaching all three ZIPs to one GitHub prerelease. The corrected branch run [51669547379](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51669547379) passed the original build/FATE/assembly pipeline; the stricter ZIP validator and MSYS2 license-owner lookup are a subsequent change and require a fresh passing run. A partial release must fail rather than publish only whichever component happened to build successfully.

## Versioning decision

`v0.1.0-alpha.2` is already published and contains the MFT/CLI and DirectShow packages only. It predates the FFmpeg integration and must remain immutable.

**Provisional next version: `v0.1.0-alpha.3`.** Keeping the alpha designation is appropriate for the first coordinated three-component release: FFmpeg support is version-pinned to upstream 9.1, broad real-world compatibility is not yet established, and the remaining FATE/integration gates must pass first. Do not create this tag now. Reassess the version only after the three packages and their release gates are complete; do not promote to a stable version merely because all CI jobs are green.

## Publish and verify

From a clone with the final `master` fetched:

```sh
git switch master
git pull --ff-only origin master
git tag -a v0.1.0-alpha.3 HEAD -m "v0.1.0-alpha.3"
git push origin v0.1.0-alpha.3
```

The tag-triggered workflow must build all three packages from that tag, run the required tests, and create a prerelease with these exact assets:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

After publication, verify the workflow succeeded, confirm all three assets are attached, download and inspect each ZIP, and check the release notes accurately describe component scope and known limitations. If any package job fails, do not publish a partial release; fix the source on `master` and use a new unused version tag after validation. Never move or reuse a published tag.


The master-only shared-change applicability audit is recorded in [RELEASE-DESIGN.md](RELEASE-DESIGN.md). Historical branches remain immutable snapshots; forward fixes are applied to the active integration line and then reconciled into master.


## Windows live playback capability

The Windows package includes `ffmpeg.exe`, `ffplay.exe`, and `ffprobe.exe`. FFplay uses SDL2 directly for real-time audio/video playback and speaker output; FFprobe inspects stream metadata; FFmpeg includes DirectShow capture input. CI exercises FFplay's decode/audio-render path with SDL's dummy audio backend, but physical speaker playback and actual capture devices require a Windows host with hardware.

Upstream FFmpeg 9.1's `libavdevice` does not provide Windows DirectSound/WASAPI output muxers or an SDL output muxer. These are not standard configure switches. The supported stock playback path is `ffplay.exe -i legacy.avi`. Custom `ffmpeg.exe -f dsound/wasapi` devices would be separate extensions.
