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
| DirectShow | Failing experimental matrix | Latest run #18 passed 5/8. Tag 674f segment-stop under-delivered PCM; tags 6770/6771 exceeded the Stop/Run delta bound by 2,048 frames. Byte-clock segment-stop-only run 51612455584 passed 5/6 generated tags; 674f still under-delivered PCM. nBlockAlign-only run 51612636862 failed all six generated segment-stop cases with zero PCM and inflated durations. Next test video-bearing AVI with canonical nBlockAlign=0. [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) |
| CI / packaging | Consolidated; follow-up cleanup and validation | [CI operations](ffmpeg/CI-OPERATIONS.md) |

## Current technical blocker
Canonical FFmpeg OVCM VBR output preserves nBlockAlign=0; Linux header/runtime checks passed. Windows AVI Splitter behavior differs for generated fixtures. Run #18 restored plausible ~12-second graph duration for all tags, but passed only 5/8: 674f segment-stop delivered 841,984/882,000 PCM bytes; 6770/6771 had 2,048-frame Stop/Run deltas. Do not adopt byte-clock metadata; test nBlockAlign=1 alone next. Do not change canonical output solely to match an experimental fixture.

- [Targeted run 51605634996](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51605634996): 2/8 passed; six generated segment-stop cases produced zero PCM. Experimental byte-clock header inflated duration to ~15,674 s.
- Commit `bea8e2c0b8babd8d8c5d6c8fdbe9953f1d599a27` isolates nBlockAlign=1 while preserving stream timebase, length and sample size. Run 51607939242 was cancelled four times during DirectShow build because newer pushes superseded it; no CTest result exists. Latest targeted run #18 (51610822346) is building at this snapshot.
- [Issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) tracks integration; [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) tracks segment-stop. Detailed experiments: [integration log](ffmpeg/INTEGRATION-STATUS.md).

## Next actions
1. Test video-bearing AVI with unmodified nBlockAlign=0 and canonical stream timing; verify all six segment-stop cases. If segment-stop passes, rerun without OVCM_SEGMENT_ONLY to validate seek and Stop/Run.
2. If passing, compare PCM to baseline, consolidate fixture generation into full Windows workflow and require segment-stop assertions for all six tags. If failing, isolate splitter timing before changing decoder logic.
3. Validate the optimized workflow graph with a full integration run after fixture changes; retain key evidence.
4. Expand malformed/truncated, discontinuity/reconnect, original-codec and FFmpeg regression coverage; verify A/V sync with a moving-picture fixture.
5. Review workflow-run history cleanup separately from artifact cleanup; preserve protected runs and releases.

## Operations
- User-reported artifact cleanup is independently reflected in the live inventory: 68 unexpired artifacts / 486,913,770 bytes (~464.4 MiB) total; ffmpeg-integration: 40 / 469,042,537 bytes; master: 28 / 17,871,233 bytes. Inventory queried 2026-12-24. Historical pre-cleanup inventory was 1,036 artifacts / 9.71 GiB; do not confuse the two.
- Run-history policy: newest 20 completed per workflow on ffmpeg-integration, active runs, and linked evidence in Markdown and issues #2/#3. Review dry-run and references before any deletion; no workflow history deletion confirmed.
- User has no local checkout. Use connector or hosted workflow, not local commands. See [AGENTS.md](AGENTS.md).

## Issue inventory
- Open issues checked: #2 integration tracker and #3 DirectShow segment-stop only. Both bodies were condensed to scope, evidence and acceptance criteria; older technical history remains in the integration log and issue history.

## Latest Actions state (2026-12-24)

- DirectShow targeted run #16 (51609489568) failed 5/8 CTests; see the technical log.
- DirectShow targeted run #18 (51610822346) completed with 5/8 CTests passing. Tag 674f failed segment-stop PCM; tags 6770/6771 failed Stop/Run alignment.
- Segment-stop-only run 51612455584 passed 6/7 (legacy plus five generated tags); only 674f failed.
- nBlockAlign-only run 51612636862 failed all six generated tags with zero PCM and inflated durations; the next experiment preserves canonical nBlockAlign=0 in video-bearing AVI.
- The isolated-header run 51607939242 was cancelled at build step by subsequent pushes; the targeted workflow now uses cancel-in-progress=false to protect active validation.

## Update protocol
Update this snapshot after meaningful changes. Put detailed logs in component documents and task-specific evidence in issues. Record exact commit/run and pass/fail/cancelled status; do not treat queued or running as passed. Keep personal data and credentials out of records.
