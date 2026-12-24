# Project status and handoff

Snapshot: 2026-12-24 15:24 UTC  
Working branch: `ffmpeg-integration`  
Branch HEAD at snapshot: `f0504653439a307a3b1a7bb5b1e9444f5e7265a9`

Start here for current cross-component work. Verify branch HEAD, issue state and Actions results at the start of each session.

## Objective

Maintain the original ACM codec while developing Windows x64 MFT/CLI, DirectShow and FFmpeg 9.1 integration. See [README](README.md) for entry points.

## Component status

| Component | Status | Evidence / next step |
|---|---|---|
| Original ACM | Preserved | [Original README](readme.txt) |
| MFT / CLI | CI passing at last recorded validation | [MFT documentation](mf-transform/README.md); MFT #465 passed |
| FFmpeg | Six-tag runtime matrix passed in prior Linux/Windows runs; integration not stable | [Technical log](ffmpeg/INTEGRATION-STATUS.md); [Linux #326](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672), [Windows #208](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038) |
| DirectShow | Active investigation; no current full-matrix pass | Run #18 passed 5/8. Byte-clock segment-stop-only run 51612455584 passed 5/6 generated tags; 674f remains short. nBlockAlign-only runs 51612636862 and 51613023823 produced zero PCM. Canonical nBlockAlign=0 video-bearing AVI passed header validation but the AVI Splitter exposed no OVCM audio pin in run 51613508087. Instrumented byte-clock tag-6771 trace 51614029474 is queued. [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) |
| CI / packaging | Consolidated; retention audit is hosted and read-only | [CI operations](ffmpeg/CI-OPERATIONS.md) |

## Current technical blocker

Canonical FFmpeg OVCM VBR output preserves nBlockAlign=0. The video-aware AVI header checker confirms all six video-bearing fixtures are structurally valid (audio page counts match the audio stream length, video index entries are present, and durations are about 12 seconds). However, Windows AVI Splitter exposes only video outputs and no OVCM audio pin for nBlockAlign=0.

Changing only nBlockAlign to 1 is also invalid: with the original AVI stream timebase, the splitter treats compressed bytes as clock units, producing zero PCM and graph durations of roughly 3,300–15,700 seconds. The diagnostic byte-clock mutation makes the audio pin visible and restores plausible overall duration, but local VBR timing still has two defects: tag 674f under-delivers segment-stop PCM by about 0.227 seconds, and tags 6770/6771 exceed the Stop/Run alignment bound by 2,048 frames.

Do not change canonical FFmpeg output or relax the 1,024-frame alignment bound to hide these fixture/splitter issues.

- [Run #18 / 51610822346](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51610822346): 5/8 full CTests passed. 674f segment-stop returned 841,984/882,000 PCM bytes; 6770/6771 Stop/Run deltas were 2,048 frames.
- [Run 51612455584](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612455584): segment-stop-only matrix passed 6/7 (legacy plus five generated tags); only 674f failed.
- [Runs 51612636862 and 51613023823](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612636862): nBlockAlign-only experiment failed all six generated tags with zero PCM and inflated graph duration.
- [Run 51613508087](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51613508087): canonical nBlockAlign=0 video-bearing fixtures passed header checks, but DirectShow exposed no OVCM audio pin; graph construction failed before PCM testing.
- [Run 51614029474](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51614029474): next instrumented single-tag 6771 Stop/Run trace. It verifies canonical headers, then applies the diagnostic byte clock and emits sample-boundary/discontinuity evidence.

Detailed experiments: [integration log](ffmpeg/INTEGRATION-STATUS.md). Persistent acceptance criteria: [issue #2](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) and [issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3).

## Next actions

1. Complete run 51614029474 and inspect Stop/Run PCM offsets, discontinuities, and the 2,048-frame delta for tag 6771.
2. If the instrumented trace identifies the boundary issue, make the smallest targeted correction and rerun tag 6771.
3. Re-run all six tags with segment-stop assertions; fix the remaining 674f under-delivery without weakening PCM comparisons.
4. Run the complete seek/Stop-Run matrix for all six tags; retain the 1,024-frame bound.
5. Consolidate validated video-bearing fixture generation into the full Windows workflow only after the targeted matrix passes.
6. Expand malformed/truncated, discontinuity/reconnect, original-codec and FFmpeg regression coverage; verify A/V sync with a moving-picture fixture.

## Operations

- Live Actions artifact inventory: 72 unexpired artifacts / 486,923,262 bytes (~464.4 MiB) total; `ffmpeg-integration`: 44 / 469,052,029 bytes; `master`: 28 / 17,871,233 bytes. Queried 2026-12-24 15:23 UTC. Historical pre-cleanup inventory was 1,036 artifacts / 9.71 GiB.
- Hosted retention audit #5 ([run 51612980536](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51612980536)) enumerated 1,274 branch runs across 33 date-range queries: 1,271 completed, 3 active, 29 pinned run IDs, and 1,141 run-history candidates. No runs were deleted. A combined read-only run/artifact audit is now available at [actions-history-audit.yml](.github/workflows/actions-history-audit.yml); its latest execution should be checked before any retention action.
- Run-history policy: keep newest 20 completed per workflow on `ffmpeg-integration`, preserve active runs and references in all repository Markdown and issues #2/#3. Artifact policy: keep newest 3 per name, preserve artifacts from active or referenced runs, and leave `master` untouched. No history or artifact deletion was performed in this session.
- User has no local checkout. Use GitHub connector or hosted workflows, not local commands. See [AGENTS.md](AGENTS.md).

## Issue inventory

Open tracking issues: [#2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) and [#3 DirectShow segment-stop](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3). Detailed historical evidence remains in the technical log and issue history.

## Latest Actions state (2026-12-24 15:24 UTC)

- DirectShow run #18 (51610822346): failed, 5/8 CTests passed.
- Segment-stop-only run 51612455584: failed, 6/7 passed; 674f only failure.
- nBlockAlign-only runs 51612636862 and 51613023823: failed, 1/7 passed (legacy fixture only).
- Canonical nBlockAlign=0 single-tag run 51613508087: failed at graph construction because no OVCM audio output pin was exposed.
- Instrumented byte-clock tag-6771 run 51614029474: queued at this snapshot; not a pass.
- Workflow history audit #5 succeeded with 1,141 candidates; no deletions. The combined artifact/history audit run is in progress/queued; check its conclusion and logs.

## Update protocol

Update this snapshot after meaningful changes. Put detailed logs in component documents and task-specific evidence in issues. Record exact commit/run and pass/fail/cancelled status; do not treat queued or running as passed. Keep personal data and credentials out of records.
