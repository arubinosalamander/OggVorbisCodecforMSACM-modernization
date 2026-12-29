# Project status and hand-off

Tags: HND, STS, SCP | Owner: docs/project/PROJECT-STATUS.md | Updated: 2026-12-29

## Current hand-off

- Repository: routine work is on `development`; the post-v0.1.3 release-process documentation refresh is committed there. The v0.1.3 release candidate was merged to `master` at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5` by PR #37.
- Branch inventory: see [BRANCH-REGISTER.md](BRANCH-REGISTER.md). The live register records the v0.1.3 post-merge backup `ffmpeg-v0.1.3-20261228` at the exact post-merge `master` SHA.
- Release baseline: [v0.1.3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.3) was published on 2026-12-28 at 11:47 UTC as a prerelease. Live API verification confirms `draft: false`, `prerelease: true`, the canonical title, tag `v0.1.3`, and exactly the three expected ZIP assets.
- Tag-run [52284110116](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52284110116) passed source verification, all three Windows x64 package jobs, FFmpeg FATE, release assembly, and Draft Release asset attachment. The live Release body was checked against the v0.1.3 CHANGELOG entry; the summary is consistent.
- CHMEMO was reset after publication and reconciliation. It is now the empty working template for changes after v0.1.3.
- Release procedure correction: the next release must select its version and approve both the versioned CHANGELOG entry and completed `.github/RELEASE_TEMPLATE.md` body before the promotion PR. The tag-triggered Action creates/updates the Draft automatically; no manual Draft creation is part of the process.
- Completed product scope: PR #19 established MFT/CLI, DirectShow (baseline and ASC_S), and FFmpeg 9.1 integration. The legacy ACM driver is not a released product. Manual playback is confirmed on Windows Media Player via ACM, MPC-HC via the installed DirectShow filter, and MPC-BE x64 1.9.3 via DirectShow with its internal WAV/Wave64/RF64 filters disabled; see [DirectShow player compatibility](../../directshow/README.md#actual-player-playback-compatibility). Manual player seeking comparisons remain deferred and non-blocking.
- Active phase tracker: [Issue #21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) remains open. Its remaining work is ACM modernization design and separately scoped feature proposals. Security-maintenance work is complete.
- Security-work disposition: remediation Issues #22–#26 are closed. Their former in-progress narrative and CodeQL follow-up history are preserved in [the archived status snapshot](../development/history/PROJECT-STATUS-ARCHIVE-2026-12-28.md). Issue #28 is closed and superseded; CodeQL automation routes open findings through the normal per-file issue workflow.
- Release tracking deviation: no dedicated v0.1.3 release Issue was found during the post-release audit. Create the dedicated Issue at the beginning of the next release preparation, as required by [RELEASING.md](../../RELEASING.md).
- Current task: the preserved RC3 ACM encoder/decoder behavior and its seeking consequences are documented in [LEGACY-ACM-CODEC-FORMAT.md](../development/LEGACY-ACM-CODEC-FORMAT.md). A dedicated [legacy-vorbis-header-regeneration.yml](../../.github/workflows/legacy-vorbis-header-regeneration.yml) workflow now builds and runs the original x86 `vorbis.exe` generator, then compares the Mode 2 and Mode 2+ 88-profile header sets against `dump.inl` without overwriting it. Because the connector lacks a workflow-dispatch operation and `master` remains untouched, a narrow push trigger on `src/vorbisacm/experiments/header-regeneration.trigger` provides a connector-compatible dispatch shim; each run request is a small auditable commit on `development`. Initial run [52475578130](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475578130) failed before compilation because `msbuild` was not on `PATH`; the workflow now locates MSBuild through `vswhere`. Retry [52475737807](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475737807) then reached compilation but failed because the legacy HMC source includes the removed `typeinfo.h`; the workflow now supplies a temporary compatibility shim without editing historical source. Run [52475890582](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475890582) completed successfully: Mode 2 and Mode 2+ each matched 88/88 profiles (176/176 total). The result and setup-generation analysis are documented in [VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md](../development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md). A prior modern-upstream comparison found no exact header matches; a fresh reproducible upstream comparison and any audio-quality comparison remain separate work. The technical note also records a prioritized source-watch list for changes that could affect Setup Header construction or serialization; whether current-upstream templates can reproduce all 88 RC3 setups remains unverified. Existing release-process documentation changes remain development-only and require a reviewed PR before promotion to `master`.

## Canonical references

- [Branch register](BRANCH-REGISTER.md)
- [CI operations](CI-OPERATIONS.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Legacy ACM codec and WAVE format behavior](../development/LEGACY-ACM-CODEC-FORMAT.md)
- [Vorbis setup generation and Mode 3 compatibility](../development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md)
- [Development history archive](../development/history/README.md)

Detailed historical run inventories and superseded status statements belong in docs/development/history/, not in this live hand-off.
