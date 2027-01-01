# Legacy Vorbis ACM / Media Foundation Transform

[![GitHub release](https://img.shields.io/github/v/release/arubinosalamander/OggVorbisCodecforMSACM-modernization?include_prereleases&style=for-the-badge&logo=github)](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases)
[![CodeQL Advanced (master)](https://img.shields.io/github/actions/workflow/status/arubinosalamander/OggVorbisCodecforMSACM-modernization/security-codeql.yml?branch=master&label=CodeQL%20Advanced%20(master)&logo=github)](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/workflows/security-codeql.yml?query=branch%3Amaster)
[![CodeQL Advanced (development)](https://img.shields.io/github/actions/workflow/status/arubinosalamander/OggVorbisCodecforMSACM-modernization/security-codeql.yml?branch=development&label=CodeQL%20Advanced%20(development)&logo=github)](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/workflows/security-codeql.yml?query=branch%3Adevelopment)


The highest-level engineering objective is to **faithfully reproduce the original Vorbis.acm specification and observable codec behavior**, then use verified findings to maintain and improve compatible playback implementations. The preserved ACM driver and binary remain historical/reference material; this objective does not mean replacing, installing, or shipping a new ACM driver.

Development is separated into three tracks: `experiments/` reproduces and tests the original behavior; the root MFT/CLI, DirectShow, FFmpeg 9.1, and OVCM Repair package are the RC3-based current product deliverables; and repository-level `upstream/` upgrades libogg/libvorbis while resolving RC3 compatibility gaps. The tracks are related but are not interchangeable. See the [canonical development-track definitions](docs/development/README.md#project-objective-and-development-tracks).

This repository preserves the original Windows Audio Compression Manager (ACM) Vorbis codec and develops four Windows x64 modernization product deliverables: Media Foundation Transform/CLI, DirectShow, FFmpeg 9.1 integration, and the OVCM Repair package. The fourth package contains two distinct utilities, `ovcm-repair.exe` and `mode-converter.exe`; Repair is a utility product rather than a codec/playback component.

The original ACM implementation and its documentation are retained. The MFT and CLI are developed under [`mf-transform/`](mf-transform/README.md), the DirectShow filter under [`directshow/`](directshow/README.md), and the FFmpeg integration under [`ffmpeg/`](ffmpeg/README.md), and Repair/Mode Converter under [`OVCM-repair/`](OVCM-repair/README.md).

Windows x64 release packages are published as assets of GitHub Releases. Download the latest published version from [GitHub Releases](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases).

## Repository startup

When opening this repository, read [Project status and hand-off](docs/project/PROJECT-STATUS.md), [Working agreement](AGENTS.md), [Documentation index](docs/README.md), and [Development document map](docs/development/README.md). Confirm the live refs and Actions status. **Do all routine work on `development`; `master` is the release/entry-point branch.** The legacy `ffmpeg-integration` branch name is historical and is not a live work branch.

## Repository-wide handoff

- [Documentation index](docs/README.md) — document ownership, dependencies, and package inclusion rules.
- [Project status and next actions](docs/project/PROJECT-STATUS.md) — current cross-component status and validation evidence.
- [Branch register](docs/project/BRANCH-REGISTER.md) — current live branches and their purposes.
- [Release design](docs/project/RELEASE-DESIGN.md) — coordinated four-package release architecture and branch integration requirements.
- [Release checklist](RELEASING.md) — operator-facing release gates.
- [CI operations](docs/project/CI-OPERATIONS.md) — workflow, artifact and run-history policy.
- [Local test command reference](docs/project/LOCAL-TEST-COMMANDS.md) — consolidated build, CTest, CLI, FFmpeg, and DirectShow commands.
- [Cross-component seeking design](docs/development/SEEKING-DESIGN.md) — WAV/AVI, ACM, DirectShow, and FFmpeg seeking boundaries.
- [User-facing changelog](CHANGELOG.md) — changes by release.
- [Development tracks and experiment hand-off](docs/development/README.md#project-objective-and-development-tracks) — the repository objective and the distinct roles of specification-reproduction experiments, current products, and upstream migration.
- [Development history archive](docs/development/history/README.md) — superseded evidence and explicitly historical records; not current operating guidance.

## Current integration handoff

The active development and cross-component validation work is on `development`. `master` is the release/entry-point branch and carries these startup instructions. The current branch inventory is maintained in the [branch register](docs/project/BRANCH-REGISTER.md). `ffmpeg-integration` is a historical branch name and is not a live work branch.

- [FFmpeg technical status](ffmpeg/INTEGRATION-STATUS.md)
- [Next-phase tracker #21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) — active hand-off for deferred ACM modernization design and explicitly scoped feature proposals.
- [Completed integration tracker #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) — closed historical record of the three-product integration/release-readiness phase.
- [Merged release PR #37](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/37) — promoted v0.1.3 to `master` at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5`. Tag-run [52284110116](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52284110116) passed all three package builds, FFmpeg FATE, release assembly, and automatic Draft Release asset attachment. The [v0.1.3 prerelease](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.3) was published with all three ZIP assets.

## Media Foundation Transform and command-line tools

The `mf-transform/` project provides:

- `vorbis_mf.dll` — synchronous Media Foundation Transform for the six legacy Vorbis WAVE formats.
- `vorbis.exe` — command-line encoder/decoder.
- `interop_wav.exe` — compatibility name for the verification CLI.

### Quick CLI examples

```bat
vorbis.exe -e -i input.wav -o encoded-default.wav -q 5
vorbis.exe -e -i input.wav -o encoded-mode1.wav -m 1 -q 5
vorbis.exe -d -i encoded.wav -o decoded.wav
```

Available modes are `1`, `2`, `3`, `1p`, `2p`, and `3p`. See the [MFT/CLI documentation](mf-transform/README.md) for arguments, supported PCM formats, build instructions, and interoperability notes.

## DirectShow

The DirectShow Windows x64 package contains two independently selectable filters built from the same source tree: baseline `vorbis_dshow.dll` and ASC_S `vorbis_dshow_asc_s.dll`, each with its own CLSID. Install them from a protected, administrator-managed directory under `%ProgramFiles%`; do not register DLLs from a standard-user-writable location. CI validates both variants across the six legacy tags, playback/decode/seek, Stop/Run, segment behavior, and moving-picture A/V timestamp alignment. The test suite does not establish universal player compatibility or perceptual lip-sync. See [DirectShow documentation](directshow/README.md) and the [cross-component seeking design](docs/development/SEEKING-DESIGN.md).

## FFmpeg

The FFmpeg integration adds OVCM encode/decode support to a pinned FFmpeg 9.1 source tree. The product build retains upstream configure defaults, adds OVCM, and excludes GPL/nonfree components for the distribution policy. Minimal FFmpeg configurations are used only for targeted tests.

- [FFmpeg usage and build instructions](ffmpeg/README.md)
- [FFmpeg integration status](ffmpeg/INTEGRATION-STATUS.md)
- [Current cross-component validation and next actions](docs/project/PROJECT-STATUS.md)
- [FFmpeg seek regression #12](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/12), [stream copy #13](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/13), [feature preservation #14](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/14)

Current FFmpeg validation and limitations are tracked in [FFmpeg integration status](ffmpeg/INTEGRATION-STATUS.md). The FFmpeg 9.1 upstream source is pinned; Linux runtime validation has passed, while current Windows package and coordinated validation runs are linked from the status hand-off. FFmpeg AVI demuxer seeking is tracked separately from DirectShow graph seeking. CI artifacts are not published release assets.

## Original ACM codec

The original ACM driver source, installation files, and documentation remain in the repository.

- [OVCM codec reference (日本語)](docs/OVCM-CODEC-REFERENCE.ja.md) — ユーザー向けの日本語リファレンス。
- [OVCM codec reference](docs/OVCM-CODEC-REFERENCE.md) — user-facing explanation of the six WAVE tags, Modes 1/2/3, PLUS pseudo-CBR, and recommended Mode 2+ output.
- [Original Japanese README](legacy/readme.txt)
- [Original English README](legacy/readme-eng.txt)
- [Original codec copyright and distribution terms](docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md) — records H. Mutsuki's 2001 copyright declaration, the original freeware/unmodified-content condition, and the separate libVorbis terms. The three Windows release packages now carry this attribution and the same summary in NOTICE.txt.

## Build and validation

The MFT/CLI is built for Windows x64 with Visual Studio 2022, the Windows SDK, and CMake. DirectShow is built against the pinned Microsoft BaseClasses revision. FFmpeg uses the pinned 9.1 integration patch and a portable Windows toolchain. CI artifacts are for development/verification and may expire; they are not release assets.

The coordinated release workflow is maintained from `development`; the target remains four independent ZIPs built from the same tagged `master` commit:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`
- `vorbis-ffmpeg-x64.zip`
- `ovcm-repair-x64.zip` — standalone Mode 1/Mode 3 to Mode 2 Repair utility

Branch and pull-request CI selects jobs by changed component: FFmpeg-only changes run FFmpeg build/tests and FATE without rebuilding DirectShow or MFT/CLI; DirectShow-only changes run DirectShow alone; MFT-only changes run MFT/CLI alone; Repair-only changes run the standalone Repair build/test/package gate. Shared libogg/libvorbis and shared decoder-header changes run all affected components. All four product deliverables consume the committed WAV/AVI corpus in `test-data/`; they do not generate test inputs from another component's build. Changes under `test-data/` trigger independent corpus validation and all four product test suites. The corpus is regenerated only through the explicit `refresh_test_data` maintenance workflow. AssemblyCheck validates only the ZIPs produced by the selected jobs. Release-tag builds always run all four package/test jobs and publish only after the complete gate succeeds.

See [RELEASE-DESIGN.md](docs/project/RELEASE-DESIGN.md) for required package boundaries, manifests, licenses, and publication gating.

## License and attribution

The root [LICENSE](LICENSE) contains the Xiphophorus BSD license text; it is not a blanket license declaration for every file in this repository. See the [license scope and notice map](docs/legal/LICENSE-SCOPE.md), the [original ACM attribution and distribution terms](docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md), and the component-specific third-party notices. Preserve all applicable notices when redistributing.
