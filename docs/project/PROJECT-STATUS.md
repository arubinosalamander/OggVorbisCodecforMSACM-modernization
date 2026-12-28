# Project status and hand-off

Tags: HND, STS, SCP | Owner: docs/project/PROJECT-STATUS.md | Updated: 2026-12-28

## Current hand-off

- Repository: routine work is on `development`; the v0.1.3 release candidate was merged to `master` at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5` by PR #37.
- Branch inventory: see [BRANCH-REGISTER.md](BRANCH-REGISTER.md). The live register records the v0.1.3 post-merge backup `ffmpeg-v0.1.3-20261228` at the exact post-merge `master` SHA.
- Release candidate: tag `v0.1.3` points to the approved `master` source. Tag-run [52284110116](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52284110116) completed successfully, including source verification, all three Windows x64 package jobs, FFmpeg FATE, release assembly, and the Draft Release creation/asset attachment step.
- Draft contents: the workflow's `publish-release` job succeeded and uploaded the three expected ZIP assets. The workflow uses `draft: true`; final human publication is a separate action. The live Published/Draft state and final Release body must be checked on GitHub before treating v0.1.3 as the new CHMEMO baseline.
- Release procedure correction: the next release must select its version and approve both the versioned CHANGELOG entry and completed `.github/RELEASE_TEMPLATE.md` body before the promotion PR. The tag-triggered Action creates/updates the Draft automatically; no manual Draft creation is part of the process.
- Completed product scope: PR #19 established MFT/CLI, DirectShow (baseline and ASC_S), and FFmpeg 9.1 integration. The legacy ACM driver is not a released product. Manual playback is confirmed on Windows Media Player via ACM, MPC-HC via the installed DirectShow filter, and MPC-BE x64 1.9.3 via DirectShow with its internal WAV/Wave64/RF64 filters disabled; see [DirectShow player compatibility](../../directshow/README.md#actual-player-playback-compatibility). Manual player seeking comparisons remain deferred and non-blocking.
- Active phase tracker: [Issue #21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) remains open. Its remaining work is ACM modernization design and separately scoped feature proposals. Security-maintenance work is complete.
- Security-work disposition: remediation Issues #22–#26 are closed. Their former in-progress narrative and CodeQL follow-up history are preserved in [the archived status snapshot](../development/history/PROJECT-STATUS-ARCHIVE-2026-12-28.md). Issue #28 is closed and superseded; CodeQL automation routes open findings through the normal per-file issue workflow.
- Release tracking deviation: no dedicated v0.1.3 release Issue was found during the post-release audit. Create the dedicated Issue at the beginning of the next release preparation, as required by [RELEASING.md](../../RELEASING.md).

## Canonical references

- [Branch register](BRANCH-REGISTER.md)
- [CI operations](CI-OPERATIONS.md)
- [Release design](RELEASE-DESIGN.md)
- [Release procedure](../../RELEASING.md)
- [FFmpeg integration status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Development history archive](../development/history/README.md)

Detailed historical run inventories and superseded status statements belong in docs/development/history/, not in this live hand-off.
