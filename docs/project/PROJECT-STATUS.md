# Project status and hand-off

Tags: HND, STS, SCP | Owner: docs/project/PROJECT-STATUS.md | Updated: 2026-12-28

## Current hand-off

- Repository: routine work is on `development`; current `master` tip is `546520cea38d7783bfbfe2bfc7aa5de25d7ee14e`. v0.1.3 release preparation is underway on `development`.
- Branch inventory: the live branch list matches [BRANCH-REGISTER.md](BRANCH-REGISTER.md): `development`, `master`, and eight retained archive/snapshot branches, including the v0.1.2 post-merge backup.
- Release baseline: [v0.1.2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.2) is the latest published prerelease on `master`, with all three product ZIP assets. The v0.1.3 CHANGELOG entry is prepared on `development`; promotion checks remain pending.
- Completed product scope: PR #19 promoted MFT/CLI, DirectShow (baseline and ASC_S), and FFmpeg 9.1 integration. The legacy ACM driver is not a released product. Manual playback is confirmed on Windows Media Player via ACM, MPC-HC via the installed DirectShow filter, and MPC-BE x64 1.9.3 via DirectShow with its internal WAV/Wave64/RF64 filters disabled; see [DirectShow player compatibility](../../directshow/README.md#actual-player-playback-compatibility). Manual player seeking comparisons remain deferred and non-blocking.
- Active phase tracker: [Issue #21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) remains open. Its remaining work is ACM modernization design and separately scoped feature proposals. The security-maintenance workstream is complete; it is not a current project task.
- Security-work disposition: remediation Issues #22–#26 are closed. Their former in-progress narrative and CodeQL follow-up history are preserved in [the archived status snapshot](../development/history/PROJECT-STATUS-ARCHIVE-2026-12-28.md); do not treat those entries as active work. Issue #28 is closed and superseded; CodeQL automation now routes all open findings through the same per-file issue workflow, without a separate exclusion list.
- Current task: [PR #37](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/37) is open from `development` to `master` for v0.1.3 promotion. Current PR head: `a2c6675917e17e7c256595c5f82f1dccc930df66`. The pre-merge master tree differs from the latest post-merge backup only by the subsequent CodeQL workflow update; [BRANCH-REGISTER.md](BRANCH-REGISTER.md) records the required proposed backup `archive/master-20261228` at exact `master` SHA `546520cea38d7783bfbfe2bfc7aa5de25d7ee14e`. It has not been created; explicit operator GO is required. Do not merge, tag, or publish as part of this hand-off.
- Validation boundary: PR checks are running on the current head: coordinated Windows release workflow [52268748082](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52268748082), FFmpeg runtime [52268748042](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52268748042), CodeQL [52268748019](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52268748019), libvorbis security regression [52268747998](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52268747998), and documentation check [52268748056](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52268748056). These results are pending; the earlier successful runs cited in PR #37 are not substitutes for this candidate's checks.

## Current release evidence

- [PR #19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) promoted the initial three-product set to `master`; [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1) remains published as a prerelease.
- [PR #34](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/34) promoted the v0.1.2 candidate to `master` at `f84ae3c920b79d928769d02c43efba63f64ddb03`. Post-merge backup: `ffmpeg-v0.1.2-20261228` at the same SHA.
- [v0.1.2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.2) is published as a prerelease with all three product ZIP assets. Tag run [52239525428](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52239525428) passed source verification, FFmpeg FATE, MFT/CLI, DirectShow, FFmpeg package, release assembly, and Draft Release asset publication.

## Canonical references

- [Branch register](BRANCH-REGISTER.md)
- [CI operations](CI-OPERATIONS.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Development history archive](../development/history/README.md)

Detailed historical run inventories and superseded status statements belong in docs/development/history/, not in this live hand-off.
