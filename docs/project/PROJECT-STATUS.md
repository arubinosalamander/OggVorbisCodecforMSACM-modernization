# Project status and hand-off

Tags: HND, STS, SCP | Owner: docs/project/PROJECT-STATUS.md | Updated: 2026-12-28

## Current hand-off

- Repository: routine work is on development. Current HEAD immediately before this status update: 00cb033e25c5999f39325a607a08aeb76d64e92a. master remains e1b10744e0ab13abf5f33e1e699bc6ac687882a6.
- Branch inventory: the live branch list matches [BRANCH-REGISTER.md](BRANCH-REGISTER.md): development, master, and seven retained archive/snapshot branches.
- Release baseline: v0.1.1 is the published prerelease on master, with three product ZIP assets. No release, tag, asset, or branch operation is part of this hand-off.
- Completed product scope: PR #19 promoted MFT/CLI, DirectShow (baseline and ASC_S), and FFmpeg 9.1 integration. The legacy ACM driver is not a released product. Manual playback is confirmed on Windows Media Player via ACM, MPC-HC via the installed DirectShow filter, and MPC-BE x64 1.9.3 via DirectShow with its internal WAV/Wave64/RF64 filters disabled; see [DirectShow player compatibility](../../directshow/README.md#actual-player-playback-compatibility). Manual player seeking comparisons remain deferred and non-blocking.
- Active phase tracker: [Issue #21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) remains open. Its remaining work is ACM modernization design and separately scoped feature proposals. The security-maintenance workstream is complete; it is not a current project task.
- Security-work disposition: remediation Issues #22–#26 are closed. Their former in-progress narrative and CodeQL follow-up history are preserved in [the archived status snapshot](../development/history/PROJECT-STATUS-ARCHIVE-2026-12-28.md); do not treat those entries as active work. The former accepted/deferred-findings register (#28) is superseded: CodeQL automation now routes all open findings through the same per-file issue workflow, without a separate exclusion list.
- Next task: prepare the standalone ACM modernization design. Use [SEEKING-DESIGN.md](../development/SEEKING-DESIGN.md) and [ACM-SEEK-EXPERIMENT.md](../development/ACM-SEEK-EXPERIMENT.md). Cover DriverProc/ACM Manager API and messages, lifecycle/state ownership, seek feasibility and limits, compatibility risks, test strategy, and a go/no-go recommendation. No implementation, installation, registration, or packaging is authorized by the design task.
- Validation boundary: this is a documentation-only status update and does not qualify product binaries. The latest returned development product workflow run is [52119158181](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52119158181), targeting 2cb76f9b7b5f7b38d6521be182d129c5fa6cff94; it predates this documentation update and is not evidence for the current documentation HEAD.

## Current release evidence

- [PR #19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) was merged into master at e1b10744e0ab13abf5f33e1e699bc6ac687882a6.
- [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) is published as a prerelease with vorbis-mf-transform-x64.zip, vorbis-directshow-x64.zip, and vorbis-ffmpeg-x64.zip.
- Tag qualification run [52052764127](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52052764127) passed source verification, FFmpeg FATE, all three package jobs, and release assembly. Release-validator and publish jobs were skipped; GitHub shows the prerelease and three assets.
- Master push run [52045006808](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52045006808) passed source verification, test-data validation, MFT/CLI, DirectShow, FFmpeg package, and release assembly. FFmpeg FATE was skipped on the normal branch push.

## Canonical references

- [Branch register](BRANCH-REGISTER.md)
- [CI operations](CI-OPERATIONS.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Development history archive](../development/history/README.md)

Detailed historical run inventories and superseded status statements belong in docs/development/history/, not in this live hand-off.
