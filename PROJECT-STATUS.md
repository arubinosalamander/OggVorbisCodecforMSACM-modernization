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
| DirectShow | Failing experimental matrix | Latest completed full matrix #16 passed 3/8 only. Tags 674f/6750/6751 produced ~2.56 s graph duration; 6770/6771 exceeded the Stop/Run PCM delta bound by 2,048 frames. Latest run #18 is building. [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) |
| CI / packaging | Consolidated; follow-up cleanup and validation | [CI operations](ffmpeg/CI-OPERATIONS.md) |

## Current technical blocker
Canonical FFmpeg OVCM VBR output preserves nBlockAlign=0; Linux header/runtime checks passed. Windows AVI Splitter behavior differs for generated fixtures. Do not claim the latest video-bearing AVI matrix passes: #16 passed only 3/8. The nBlockAlign=1 experiment remains diagnostic, and byte-clock metadata caused per-tag duration/PCM regressions. Do not change canonical output solely to match an experimental fixture.

- [Targeted run 51605634996](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51605634996): 2/8 passed; six generated segment-stop cases produced zero PCM. Experimental byte-clock header inflated duration to ~15,674 s.
- Commit `bea8e2c0b8babd8d8c5d6c8fdbe9953f1d599a27` isolates nBlockAlign=1 while preserving stream timebase, length and sample size. Run 51607939242 was cancelled four times during DirectShow build because newer pushes superseded it; no CTest result exists. Latest targeted run #18 (51610822346) is building at this snapshot.
- [Issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) tracks integration; [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) tracks segment-stop. Detailed experiments: [integration log](ffmpeg/INTEGRATION-STATUS.md).

## Next actions
1. Inspect targeted run #18 (51610822346), then isolate per-tag AVI duration/segment-stop and Stop/Run PCM alignment failures.
2. If passing, compare PCM to baseline, consolidate fixture generation into full Windows workflow and require segment-stop assertions for all six tags. If failing, isolate splitter timing before changing decoder logic.
3. Validate the optimized workflow graph with a full integration run after fixture changes; retain key evidence.
4. Expand malformed/truncated, discontinuity/reconnect, original-codec and FFmpeg regression coverage; verify A/V sync with a moving-picture fixture.
5. Review workflow-run history cleanup separately from artifact cleanup; preserve protected runs and releases.

## Operations
- User-reported artifact cleanup is independently reflected in the live inventory: 67 unexpired artifacts / 486,909,560 bytes (~464.4 MiB) total; ffmpeg-integration: 39 / 469,038,327 bytes; master: 28 / 17,871,233 bytes. Inventory queried 2026-12-24. Historical pre-cleanup inventory was 1,036 artifacts / 9.71 GiB; do not confuse the two.
- Run-history policy: newest 20 completed per workflow on ffmpeg-integration, active runs, and linked evidence in Markdown and issues #2/#3. Review dry-run and references before any deletion; no workflow history deletion confirmed.
- User has no local checkout. Use connector or hosted workflow, not local commands. See [AGENTS.md](AGENTS.md).

## Issue inventory
- Open issues checked: #2 integration tracker and #3 DirectShow segment-stop only. Both bodies were condensed to scope, evidence and acceptance criteria; older technical history remains in the integration log and issue history.

## Latest Actions state (2026-12-24)

- DirectShow targeted run #16 (51609489568) failed 3/8 CTests; details and per-tag findings are in the technical log.
- DirectShow targeted run #18 (51610822346, commit d2a553b60835a537d790f20d0fed65c160b56160) is currently building. It is not a pass until all tests complete.
- The isolated-header run 51607939242 was cancelled at build step by subsequent pushes; cancel-in-progress=true explains the cancellations, not a compiler failure.

## Update protocol
Update this snapshot after meaningful changes. Put detailed logs in component documents and task-specific evidence in issues. Record exact commit/run and pass/fail/cancelled status; do not treat queued or running as passed. Keep personal data and credentials out of records.
