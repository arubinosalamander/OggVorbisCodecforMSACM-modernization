# Deferred player-level WAV/AVI seek diagnostics

## Status

This entire player-level investigation is deferred and is not part of PR #19's acceptance criteria. Do not ask the operator to perform WMP/MPC-HC manual tests or capture player traces while finishing the three-product integration promotion. Resume only as a separately scoped later task.

## Purpose (future investigation)

Separate three independent behaviors that can look like the same seek failure:

1. **Source-parser positioning:** the WAVE/AVI parser estimates duration and maps a requested time to a compressed-source byte offset.
2. **ACM decoder restart:** the host signals a new conversion sequence, including START/END flags and bounded source/destination buffers.
3. **Vorbis seek preroll:** the decoder receives the headers and enough preceding audio data to reconstruct overlap state and trim output to the requested sample.

The ACM bounded-output regression is verified by [run 51928466787](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928466787), but that test starts at byte zero and replays from byte zero. It does not establish arbitrary nonzero seeking.

## Test inputs and paths

Use only the unchanged canonical files:

- WAV: `test-data/wav/ovcm-674f.wav`, `ovcm-6750.wav`, `ovcm-6751.wav`, `ovcm-676f.wav`, `ovcm-6770.wav`, `ovcm-6771.wav`.
- AVI: the matching files under `test-data/avi/`.

Do not use `wav-seek-parser-only-copies` for audio-fidelity judgments. Adjusting `nAvgBytesPerSec` changes more than the parser's displayed duration and can produce invalid PCM comparisons.

## Player matrix

| Host | Path under test | What it can establish |
|---|---|---|
| MPC-HC using the DirectShow filter | DirectShow graph/parser/filter seek | DirectShow graph seek behavior; it does not exercise the system ACM driver. |
| Windows Media Player using the ACM codec | WAVE Parser + ACM Manager + legacy codec | The real ACM conversion call sequence and player-side source positioning. |
| Headless DirectShow graph harness | Stock WAVE Parser + DirectShow graph | Reproducible parser duration and graph-seek behavior without renderer/UI effects. |
| Process-local ACM Manager harness | ACM Manager API with the local function driver | Synchronous ACM open/convert/START/END and buffer handling; not a player's parser or UI. |

## Procedure

1. Confirm sequential playback from byte zero for each canonical WAV and its AVI counterpart.
2. Test seeks to approximately 25%, 50%, 75%, and near the end of the file. Repeat each target at least three times.
3. Record whether the player reports the correct duration, whether the playhead reaches the requested target, whether audio starts immediately, whether silence occurs, and whether playback recovers without another seek.
4. For WMP/ACM, capture the parser's compressed-source byte offset and each conversion call's START/END flags, source length, destination length, consumed source bytes, and produced PCM bytes. Preserve the call order across the seek.
5. For MPC-HC/DirectShow, record the graph's reported duration, seek HRESULT, segment start/stop, and whether the filter emits PCM after the seek.
6. Repeat with the matching AVI to separate AVI demuxer/index behavior from the WAVE Parser path.
7. Compare any captured post-seek PCM against a reference decode at the requested sample position, accounting for Vorbis preroll and granule trimming. Do not infer fidelity from playback resuming alone.

## Deferred reference: canonical WMP WAV matrix

Status: deferred and excluded from PR #19 acceptance. This is a future diagnostic reference only; do not request or schedule this manual test while completing the three-product integration promotion. Resume it only if WMP-specific compatibility work is explicitly prioritized in a later phase.

### Objective (future work only)

If WMP-specific compatibility work is resumed later, determine whether WMP reports/traverses the expected 12-second duration and seeks consistently across the six unchanged canonical WAV fixtures. This observational baseline does not prove which ACM module WMP loaded or qualify a development driver.

### Exact targets

Download and test these six files directly, without conversion:

- `test-data/wav/ovcm-674f.wav`
- `test-data/wav/ovcm-6750.wav`
- `test-data/wav/ovcm-6751.wav`
- `test-data/wav/ovcm-676f.wav`
- `test-data/wav/ovcm-6770.wav`
- `test-data/wav/ovcm-6771.wav`

Use the same Windows Media Player 32-bit installation (reported version 12.0.26100.10248). Open each file directly in WMP. Do not use MPC-HC for this batch, do not use AVI or normalized diagnostic copies, and do not change codec registration, install drivers, or modify files.

### Steps for each file

1. Open the exact file in WMP and start playback from the beginning. Record whether audio starts and the total duration WMP displays.
2. Attempt seeks to **3 s, 6 s, 9 s, and 11 s**, in that order. After each attempt, record whether the playhead reaches the requested time and whether audio resumes normally, is silent, is noisy/corrupt, or playback stops. If WMP's displayed duration makes a target unavailable, record `unavailable (duration clamp)`; do not substitute another target.
3. For any failed or abnormal target, repeat that same seek once and record whether the result repeats. No need to repeat successful targets.
4. Close the file before opening the next one. Keep the six original files unchanged.

### One-time report format

Return one completed row per fixture. Use `OK`, `silent`, `noise/corrupt`, `stopped`, or `unavailable (duration clamp)` for seek results; include a short note only when needed.

| Fixture | Starts from 0 s | WMP duration | 3 s seek | 6 s seek | 9 s seek | 11 s seek | Repeat result / notes |
|---|---|---:|---|---|---|---|---|
| ovcm-674f.wav | | | | | | | |
| ovcm-6750.wav | | | | | | | |
| ovcm-6751.wav | | | | | | | |
| ovcm-676f.wav | | | | | | | |
| ovcm-6770.wav | | | | | | | |
| ovcm-6771.wav | | | | | | | |

Also include WMP version/bitness once at the top. If any file cannot be opened, record the exact error and continue with the remaining files. No screenshots or tracing tools are required for this first matrix.

### Future interpretation (not a current merge gate)

- Non-plus tags 674f/6750/6751 reporting about 3 seconds while plus tags report about 12 seconds supports the known WAVE Parser byte-rate/duration diagnosis.
- All six reporting 12 seconds but only some failing after a seek points away from duration estimation and toward seek/restart/preroll or a player-specific path.
- 6770 failing in the same session means the earlier successful result was not reproducible and must be treated as variable.
- This matrix alone does not prove ACM selection. Only if results leave a decoder-call question unresolved will a separate, fully specified trace task be issued.

## Capturing the actual WMP call sequence

The goal is to observe the existing player/codec path without replacing, installing, or registering any driver. Use the unchanged canonical WAV as the input; do not use a normalized diagnostic copy for PCM judgments.

1. **Identify the process and codec.** Record the exact player executable, process bitness, Windows version, input path, and fixture tag. In Process Explorer, inspect the player's loaded modules and record the full path and bitness of the loaded ACM codec module, if present. A missing ACM module or missing ACM API activity means this run has not established that WMP used the ACM path; do not infer codec selection from the file extension.
2. **Trace ACM API calls.** With an API tracing tool that supports the player's bitness, capture entry and return data for `acmStreamOpen`, `acmStreamConvert`, and `acmStreamReset`. For each `acmStreamConvert`, record timestamp, stream handle, `fdwConvert`, source/destination pointers, `cbSrcLength`, `cbSrcLengthUsed`, `cbDstLength`, and `cbDstLengthUsed`. Capture the header both before and after the call so the used lengths are not mistaken for input capacities. Record `acmStreamOpen` source/destination formats and open flags. Record `acmStreamReset` if it occurs, but do not treat its success as proof of a synchronous seek reset.
3. **Trace file positioning independently.** In Process Monitor, filter to the exact player process and canonical WAV path. Capture `CreateFile`, `ReadFile`, and relevant file-information events; retain timestamps and event details. For every `ReadFile`, record the file offset and requested/resulting length from the event properties. If the tracing tool can observe `mmioSeek`/`mmioRead` or `SetFilePointerEx`, capture those calls too. Include call stacks where practical to distinguish the WAVE Parser from unrelated reads.
4. **Correlate, but do not assume one-to-one reads.** Align the ACM conversion timestamps with file-read/seek events. The parser may read ahead or buffer data, so one ACM call need not correspond to one file read. Report the parser/file offsets as a separate sequence from ACM source-buffer lengths and consumed-byte counts. A discontinuous file offset followed by a new conversion sequence is stronger evidence of a real source seek than a playhead movement alone.
5. **Repeat controlled seeks.** Start with sequential playback, then seek to 25%, 50%, 75%, and near-end positions, repeating each target three times. For non-plus tags, explicitly record the duration shown by WMP and whether it clamps the seek near the parser's approximately three-second estimate. Repeat with the matching AVI as a separate container control.
6. **Preserve the trace.** Save the API trace and Process Monitor capture together with a completed [PLAYER-SEEK-TRACE-MANIFEST.md](PLAYER-SEEK-TRACE-MANIFEST.md). It records player/process bitness, Windows build, codec module path, fixture SHA-256, target times, ACM call arguments, file offsets, and observed results. Remove personal paths/usernames before sharing. Do not include audio buffers or unrelated process activity unless needed to explain a finding.

Interpretation:
- No `acmStreamConvert` calls: the tested playback path did not establish ACM use; identify the actual decoder before changing ACM code.
- Correct file seek offset but no `ACM_STREAMCONVERTF_START`: investigate the player's synchronous ACM conversion sequence and compare with the documented START experiment.
- Incorrect/clamped file offset or duration before conversion: prioritize WAVE Parser time-to-byte mapping; decoder restart cannot repair it.
- Plausible file offset and START, but invalid/silent PCM: investigate Mode 1 header availability, Mode 2/3 setup, Ogg page boundaries, Vorbis overlap preroll, and granule/sample trimming.
- A call to `acmStreamReset` alone is not evidence of a synchronous decoder reset.

This capture is observational only. Do not install the experimental baseline/START DLL, change system codec registration, or alter `legacy/vorbis.acm` to obtain the trace.

## Interpretation

- If the host reports a roughly 3-second duration for non-plus tags 674f/6750/6751, but plus tags report 12 seconds, investigate the stock WAVE Parser's use of nominal average byte rate before changing the ACM decoder.
- If the parser byte offset is wrong, decoder START cannot repair it.
- If the parser offset is plausible but the ACM call omits START or does not provide the expected source bytes, investigate the host's ACM call sequence.
- If the ACM Manager harness passes but WMP still fails, the remaining defect is likely in the player/parser interaction or in the player's exact call pattern, not the tested sequential decoder path.
- If MPC-HC fails while the headless DirectShow graph harness passes, isolate player graph construction, renderer, and filter selection; do not attribute it to the ACM codec.
- If decoding begins at a nonzero Ogg page without Mode-1 in-band headers or Vorbis overlap preroll, silence/corruption is expected until the host supplies the required setup and preroll data.

## Safety and scope

- Do not overwrite or modify `legacy/vorbis.acm`.
- CI must not install or register the ACM driver. The process-local ACM Manager probe uses `ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL`.
- Keep all manual driver installation/registration confined to a disposable test environment and restore the previous driver afterward.
- These tests are development diagnostics, not release qualification.
