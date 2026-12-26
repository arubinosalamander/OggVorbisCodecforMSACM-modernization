# Player-level WAV/AVI seek test plan

## Purpose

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
