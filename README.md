# Legacy Vorbis ACM / Media Foundation Transform

This repository preserves the original Windows Audio Compression Manager (ACM) Vorbis codec and develops three separate Windows x64 modernization deliverables: Media Foundation Transform/CLI, DirectShow, and an FFmpeg 9.1 integration.

The original ACM implementation and its documentation are retained. The MFT and CLI are developed under [`mf-transform/`](mf-transform/README.md), the DirectShow filter under [`directshow/`](directshow/README.md), and the FFmpeg integration under [`ffmpeg/`](ffmpeg/README.md).

## Repository startup

When opening this repository, read [Project status and next actions](docs/project/PROJECT-STATUS.md) first for the current task queue, then [Working agreement](AGENTS.md) and [Documentation index](docs/README.md). Confirm the live refs and Actions status. **Do all routine work on `development`; `master` is the release/entry-point branch.** Do not start work on the legacy `ffmpeg-integration` branch.

- [Documentation index](docs/README.md) — document ownership, dependencies, and release-package inclusion policy.\n\n- [Documentation index](docs/README.md) — document ownership, dependencies, and package inclusion rules.\n- [Alpha 5 historical release-note draft](docs/releases/v0.1.0-alpha.5.md) — unpublished historical proposal.\n\n- [Alpha 5 historical release-note draft](docs/releases/v0.1.0-alpha.5.md) — unpublished historical proposal, not the v0.1.1 release notes.\n\n## Repository-wide handoff

- [Project status and next actions](docs/project/PROJECT-STATUS.md) — current cross-component status and validation evidence.
- [Release design](docs/project/RELEASE-DESIGN.md) — coordinated three-package release architecture and branch integration requirements.
- [Release checklist](RELEASING.md) — operator-facing release gates.
- [Working agreement](AGENTS.md) — repository-wide contributor and handoff rules.\n- [Local test command reference](LOCAL-TEST-COMMANDS.md) — consolidated build, CTest, CLI, FFmpeg, and DirectShow commands.
- [Branch register](docs/project/BRANCH-REGISTER.md) — branch purpose, successor, retention/deletion policy, and verified handoff.
- [CI operations](docs/project/CI-OPERATIONS.md) — workflow, artifact and run-history policy.

## Current integration handoff

The active development and cross-component validation work is on `development`. `master` is the release branch and carries these startup instructions; `ffmpeg-v0.1.1-20261226` is the current release snapshot. `ffmpeg-integration` is a legacy branch name and is no longer used for new work. The historical branches `archive/master-legacy` and `directshow-v0.1.0-20261224` are retained as snapshots and are not work branches.

- [FFmpeg technical status](ffmpeg/INTEGRATION-STATUS.md)
- [Master integration tracker #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [Merged master integration PR #6](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/6) — merged at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`. Subsequent implementation and validation fixes are made on `development`; validated release candidates are promoted to `master` through the release workflow.

## Media Foundation Transform and command-line tools

The `mf-transform/` project provides:

- `vorbis_mf.dll` — synchronous Media Foundation Transform for the six legacy Vorbis WAVE formats.
- `vorbis.exe` — command-line encoder/decoder.
- `interop_wav.exe` — compatibility name for the verification CLI.

### Download

**Latest published preview:** [v0.1.1 — OVCM-M Windows x64 Three-Product Preview](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1). It contains three independent Windows x64 packages: Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1 integration. This is a prerelease preview; review its release notes and known limitations before deployment.

**All releases:** [GitHub Releases](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases). The older `v0.1.0-alpha.2` release contains only the MFT/CLI and DirectShow ZIPs and remains unchanged.

### Quick CLI examples

```bat
vorbis.exe -e -i input.wav -o encoded.wav -m 1 -q 5
vorbis.exe -e -i input.wav -o encoded-plus.wav -m 1p -q 5
vorbis.exe -d -i encoded.wav -o decoded.wav
```

Available modes are `1`, `2`, `3`, `1p`, `2p`, and `3p`. See the [MFT/CLI documentation](mf-transform/README.md) for arguments, supported PCM formats, build instructions, and interoperability notes.

## DirectShow

The DirectShow filter is an independent Windows x64 package. CI covers the six legacy tags, active seek, Stop/Run, segment-stop PCM continuity, and moving-picture A/V timestamp alignment. The test suite does not establish universal player compatibility or perceptual lip-sync. See [DirectShow documentation](directshow/README.md) and [seeking design](directshow/SEEKING_DESIGN.md).

## FFmpeg

The FFmpeg integration adds OVCM encode/decode support to a pinned FFmpeg 9.1 source tree. The product build retains upstream configure defaults, adds OVCM, and excludes GPL/nonfree components for the distribution policy. Minimal FFmpeg configurations are used only for targeted tests.

- [FFmpeg usage and build instructions](ffmpeg/README.md)
- [FFmpeg integration status](ffmpeg/INTEGRATION-STATUS.md)
- [Current cross-component validation and next actions](docs/project/PROJECT-STATUS.md)
- [FFmpeg seek regression #12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12), [stream copy #13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13), [feature preservation #14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14)

The independent six-tag CLI seek matrix and DirectShow regression passed in [run 51772806241](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51772806241). The same-process FFmpeg API test passed on Linux [51792013146](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013146) and Windows x64 [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173): all six WAVE tags passed 9→1→5→1 second seeks with mean absolute PCM error 0.00. The coordinated release pipeline [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) passed source verification, all three packages, upstream FATE, DirectShow 14/14 CTests, and final assembly. The publish job was skipped on this feature-branch push; no release was published. Issues #12 and #14 are closed. The independent external review request in #10 was declined; this is not represented as a legal opinion. See the status file for the latest results. CI artifacts are not published release assets.

## Original ACM codec

The original ACM driver source, installation files, and documentation remain in the repository.

- [Original Japanese README](legacy/readme.txt)
- [Original English README](legacy/readme-eng.txt)
- [Original codec copyright and distribution terms](docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md) — records H. Mutsuki's 2001 copyright declaration, the original freeware/unmodified-content condition, and the separate libVorbis terms. The three Windows release packages now carry this attribution and the same summary in NOTICE.txt.

## Build and validation

The MFT/CLI is built for Windows x64 with Visual Studio 2022, the Windows SDK, and CMake. DirectShow is built against the pinned Microsoft BaseClasses revision. FFmpeg uses the pinned 9.1 integration patch and a portable Windows toolchain. CI artifacts are for development/verification and may expire; they are not release assets.

The coordinated release workflow is maintained from `development`; the target remains three independent ZIPs built from the same tagged `master` commit:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`

Branch and pull-request CI selects jobs by changed component: FFmpeg-only changes run FFmpeg build/tests and FATE without rebuilding DirectShow or MFT/CLI; DirectShow-only changes run DirectShow alone; MFT-only changes run MFT/CLI alone. Shared libogg/libvorbis and shared decoder-header changes run all affected components. All three components consume the committed WAV/AVI corpus in `test-data/`; they do not generate test inputs from another component's build. Changes under `test-data/` trigger independent corpus validation and all three consumer test suites. The corpus is regenerated only through the explicit `refresh_test_data` maintenance workflow. AssemblyCheck validates only the ZIPs produced by the selected jobs. Release-tag builds always run all three package/test jobs and publish only after the complete gate succeeds.

See [RELEASE-DESIGN.md](docs/project/RELEASE-DESIGN.md) for required package boundaries, manifests, licenses, and publication gating.

## License and attribution

The root [LICENSE](LICENSE) contains the Xiphophorus BSD license text; it is not a blanket license declaration for every file in this repository. See the [license scope and notice map](docs/legal/LICENSE-SCOPE.md), the [original ACM attribution and distribution terms](docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md), and the component-specific third-party notices. Preserve all applicable notices when redistributing.
