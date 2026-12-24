# Project status and handoff

Snapshot: 2026-12-25 02:00 JST  
Working branch: `ffmpeg-integration`  
Branch HEAD at snapshot: `1fd88b08608df3cbaaf939cb0460388260b8fc0a`

Start here for current cross-component work. Verify branch HEAD, issue state and Actions results at the start of each session.

## Objective

Maintain the original ACM codec while developing Windows x64 MFT/CLI, DirectShow and FFmpeg 9.1 integration. See [README](README.md) for entry points.

## Component status

| Component | Status | Evidence / next step |
|---|---|---|
| Original ACM | Preserved | [Original README](readme.txt) |
| MFT / CLI | CI passing at last recorded validation | [MFT documentation](mf-transform/README.md); MFT #465 passed |
| FFmpeg | Six-tag runtime matrix passed in prior Linux/Windows runs; integration not stable | [Technical log](ffmpeg/INTEGRATION-STATUS.md); [Linux #326](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581097672), [Windows #208](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51581105038) |
| DirectShow | Full targeted graph matrix 7/7 passed; full Windows integration pending | [Run 51624316012](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51624316012) passed legacy plus all six tags for active seek, Stop/Run, and five-second segment-stop. Duplicate Mode-1 header chunks are excluded only from the downloaded diagnostic AVI copies; canonical FFmpeg fixture artifacts remain untouched. Stop/Run deltas were 867 frames (legacy), 956 (`0x6750`), 867 (`0x676f`), and 1,024 (`0x6770`/`0x6771`, at the limit); other tags matched exactly. Segment-stop output matched the full-decode PCM prefix byte-for-byte for all seven tests (861,952–882,000 bytes, 4.886–5.000 s). The full Windows workflow passed both packaging and DirectShow jobs in [run 51625854283](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51625854283), including transformation of downloaded DirectShow fixture copies only. The focused `0x674f` test in [run 51628049178](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628049178) validated full-playback timing (38.08 ms end delta within 79.72 ms), but its segment video capture accumulated samples across graph segments. Per-segment capture resets are being verified in [run 51628567050](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51628567050); the six-tag A/V sync matrix is queued in [run 51629781486](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51629781486). [Issue #3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3) |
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

- Live Actions artifact inventory: 105 unexpired artifacts / 663,638,777 bytes (~633.0 MiB) total; `ffmpeg-integration`: 77 / 645,767,544 bytes; `master`: 28 / 17,871,233 bytes. Queried 2026-12-24 16:58 UTC. Historical pre-cleanup inventory was 1,036 artifacts / 9.71 GiB.
- Combined hosted retention audit #7 ([run 51614336845](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51614336845)) enumerated 1,279 branch runs at its snapshot cutoff across 33 date-range queries: 1,278 completed, 1 active, 33 pinned, and 1,143 run-history candidates. Artifact audit: 45 feature-branch artifacts, 20 protected by active/documented runs, 4 candidates (about 0.16 MiB). No runs or artifacts were deleted. Current branch run count is 1,326; current artifact inventory is 105 total.
- Run-history policy: keep newest 20 completed per workflow on `ffmpeg-integration`, preserve active runs and references in all repository Markdown and issues #2/#3. Artifact policy: keep newest 3 per name, preserve artifacts from active or referenced runs, and leave `master` untouched. No history or artifact deletion was performed in this session.
- User has no local checkout. Use GitHub connector or hosted workflows, not local commands. See [AGENTS.md](AGENTS.md).

## Issue inventory

Open tracking issues: [#2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2) and [#3 DirectShow segment-stop](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/3). Detailed historical evidence remains in the technical log and issue history.

## Latest Actions state (2026-12-24 15:24 UTC)

- DirectShow run #18 (51610822346): failed, 5/8 CTests passed.
- Segment-stop-only run 51612455584: failed, 6/7 passed; 674f only failure.
- nBlockAlign-only runs 51612636862 and 51613023823: failed, 1/7 passed (legacy fixture only).
- Canonical nBlockAlign=0 single-tag run 51613508087: failed at graph construction because no OVCM audio output pin was exposed.
- Instrumented byte-clock tag-6771 run 51614029474: failed with a 2,048-frame Stop/Run delta. Logs show NewSegment start 0.48s, last PCM end 0.50068s, and first resumed sample discontinuity. Run #27 (51614896312) preserved the entire decoder but failed with a 507,120-frame mismatch. Run #28 (51615486815) now resets Ogg transport while retaining Vorbis overlap.
- Combined retention audit #7 succeeded: 1,143 run-history candidates and 4 artifact candidates; no deletions. Full candidate IDs are in its run log.

## Update protocol

Update this snapshot after meaningful changes. Put detailed logs in component documents and task-specific evidence in issues. Record exact commit/run and pass/fail/cancelled status; do not treat queued or running as passed. Keep personal data and credentials out of records.
