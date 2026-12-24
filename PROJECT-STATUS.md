# Project status and handoff

Snapshot: 2026-12-24  
Working branch: `ffmpeg-integration`  
Start here for current cross-component work. Verify branch HEAD, issue state and Actions results at the start of each session.

## Objective
Maintain the original ACM codec while developing Windows x64 MFT/CLI, DirectShow and FFmpeg 9.1 integration. See [README](README.md) for entry points.

## Component status
| Component | Status | Evidence / next step |
|---|---|---|
| Original ACM | Preserved | [Original README](readme.txt) |
| MFT / CLI | CI passing at last recorded validation | [MFT documentation](mf-transform/README.md); MFT #465 passed |
| FFmpeg | Six-tag runtime matrix passed in prior Linux/Windows runs; integration not stable | [Technical log](ffmpeg/INTEGRATION-STATUS.md); [Linux #326](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672), [Windows #208](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038) |
| DirectShow | Active investigation | Legacy fixture passes; generated fixtures connect and pass seek/Stop-Run with experimental video-bearing AVI, but segment-stop PCM validation remains unresolved. [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) |
| CI / packaging | Consolidated; follow-up cleanup and validation | [CI operations](ffmpeg/CI-OPERATIONS.md) |

## Current technical blocker
Canonical FFmpeg OVCM VBR output preserves nBlockAlign=0; Linux header/runtime checks passed. Windows AVI Splitter behavior differs for generated fixtures. Video-bearing experimental fixtures with nBlockAlign=1 pass seek/Stop-Run but segment-stop remains under test. Do not change canonical output solely to match an experimental fixture.

- [Targeted run 51605634996](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51605634996): 2/8 passed; six generated segment-stop cases produced zero PCM. Experimental byte-clock header inflated duration to ~15,674 s.
- Commit `bea8e2c0b8babd8d8c5d6c8fdbe9953f1d599a27` isolates nBlockAlign=1 while preserving stream timebase, length and sample size. [Run 51607939242](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51607939242) was cancelled on the first and second attempts. A further job rerun was requested; no successful result verified. Check the latest attempt before proceeding.
- [Issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) tracks integration; [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) tracks segment-stop. Detailed experiments: [integration log](ffmpeg/INTEGRATION-STATUS.md).

## Next actions
1. Inspect latest targeted DirectShow rerun and logs for the isolated header experiment; verify graph duration and five-second PCM count against full decode.
2. If passing, compare PCM to baseline, consolidate fixture generation into full Windows workflow and require segment-stop assertions for all six tags. If failing, isolate splitter timing before changing decoder logic.
3. Validate the optimized workflow graph with a full integration run after fixture changes; retain key evidence.
4. Expand malformed/truncated, discontinuity/reconnect, original-codec and FFmpeg regression coverage; verify A/V sync with a moving-picture fixture.
5. Review workflow-run history cleanup separately from artifact cleanup; preserve protected runs and releases.

## Operations
- User reports artifact cleanup completed. Exact post-cleanup count and bytes are not yet independently verified.
- Historical inventory: 1,036 artifacts / 9.71 GiB before cleanup; selection 986 branch artifacts, master untouched. This is not a current count.
- Run-history policy: newest 20 completed per workflow on ffmpeg-integration, active runs, and linked evidence in Markdown and issues #2/#3. Review dry-run and references before any deletion; no workflow history deletion confirmed.
- User has no local checkout. Use connector or hosted workflow, not local commands. See [AGENTS.md](AGENTS.md).

## Issue inventory
- Open issues checked: #2 integration tracker and #3 DirectShow segment-stop only. Both bodies were condensed to scope, evidence and acceptance criteria; older technical history remains in the integration log and issue history.

## Update protocol
Update this snapshot after meaningful changes. Put detailed logs in component documents and task-specific evidence in issues. Record exact commit/run and pass/fail/cancelled status; do not treat queued or running as passed. Keep personal data and credentials out of records.
