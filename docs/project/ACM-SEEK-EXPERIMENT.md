# ACM stream reset and WAV seek experiment

## Purpose and scope

This is a non-release investigation of the preserved original ACM driver. It must not change the historical `legacy/vorbis.acm` binary, become a supported product, or add ACM tests to the release qualification matrix.

Keep two independently buildable source variants when the experiment is implemented:

- **Baseline**: original synchronous ACM behavior, with no `ACMDM_STREAM_RESET` implementation. Preserve the current source and behavior as the control.
- **Reset experiment**: opt-in build that implements the reset message and, only if required to make the message reachable through the public ACM API, a separately identified asynchronous-stream experiment. Do not overwrite the baseline binary; use distinct output names and build directories.

## Important API constraint

The original driver explicitly rejects `ACM_STREAMOPENF_ASYNC` in `dmStreamOpen`. It is therefore a synchronous-only codec.

Microsoft documents that `acmStreamReset` is needed only for asynchronous ACM streams. Calling it for a synchronous stream succeeds but performs no action. In asynchronous mode, reset stops outstanding conversions and returns pending buffers; it is not a time-seek operation and does not promise to rewind a compressed bitstream.

Consequently, merely adding an `ACMDM_STREAM_RESET` handler to this synchronous driver is not a credible fix for the reported WAV seek problem. The handler would not be called by the normal synchronous `acmStreamReset` path. First capture the actual API/message sequence used by the affected player.

References:

- [Microsoft: acmStreamReset](https://learn.microsoft.com/en-us/windows/win32/api/msacm/nf-msacm-acmstreamreset)
- [Microsoft: Driver messages](https://learn.microsoft.com/en-us/windows/win32/multimedia/driver-messages)
- [Microsoft: ACM API overview](https://learn.microsoft.com/en-us/windows/win32/api/msacm/)

## Confirmed baseline behavior

- `dmStreamOpen` rejects asynchronous streams and accepts only conversions with identical sample rate, channel count, and bit depth on source and destination.
- `dmStreamConvert` dispatches to a long-lived `COggVorbisDecode` instance. The decoder retains Ogg sync/page/packet state and Vorbis DSP/block overlap across conversion calls.
- `ACMDM_STREAM_RESET` falls through the base driver's default handler and returns `MMSYSERR_NOTSUPPORTED`.
- The decode callback handles `ACM_STREAMCONVERTF_END` to mark end-of-input, but does not implement a seek restart from `ACM_STREAMCONVERTF_START`.
- Mode 1 carries Vorbis headers in the compressed WAVE data; Modes 2/3 reconstruct headers from format metadata or the built-in table. A nonzero seek cannot assume that Mode 1 headers will be present at the new file position.
- Vorbis overlap state means an arbitrary Ogg page boundary is not automatically a valid decode restart point. A real random-access implementation needs an appropriate earlier page/preroll strategy and must trim PCM to the requested sample position.

## Comparison protocol

Do not compare only whether a reset call returns success. Record the exact stream-open flags, ACM calls, driver messages, source file offsets, and decoded PCM.

1. **Sequential baseline**: decode each of the six canonical compressed WAVE files without seeking; record consumed source bytes, produced PCM bytes, and a SHA-256 of the PCM.
2. **Synchronous reset control**: open with the existing synchronous flags, call `acmStreamReset`, then continue conversion. Confirm the documented no-op behavior and compare the PCM with the sequential baseline.
3. **Asynchronous reset experiment** (only in the opt-in variant): open an asynchronous stream, prepare/queue buffers, reset while conversions are pending, and verify buffer completion, ownership, and stream reuse. This tests cancellation/reset semantics, not compressed random seeking.
4. **Actual random seek**: reproduce the affected application's exact file seek and ACM call sequence. Test positions at 1, 5, and 9 seconds where the fixture duration permits. Compare the output against the matching interval in sequential PCM, allowing only a documented Vorbis preroll trim.
5. Repeat across tags `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`, including plus/pseudo-CBR variants. Record Mode 1/2/3 separately.

## Other differences from the original ACM

- The modernization products are separate interfaces: MFT/CLI, DirectShow, and FFmpeg integration. They do not register as or replace the legacy ACM driver.
- The legacy driver is a synchronous ACM codec and performs no sample-rate/channel/bit-depth conversion. The modern CLI/MFT has its own format contract; see `mf-transform/README.md`.
- DirectShow implements an explicit `IMediaSeeking`/`NewSegment` recovery path with Ogg resynchronization, Vorbis synthesis preroll, granule-position PCM mapping, and discontinuity signaling. This behavior does not exist in the original ACM decoder.
- FFmpeg's adapter uses FFmpeg's demuxer/decoder seek model and persistent-context regression tests; it is not an ACM stream wrapper.
- The legacy implementation includes the original ACM format enumeration, encoder, driver UI/installer integration, and Mode 1/2/3 format handling. The modern deliverables do not reproduce the ACM registration/UI surface.
- Both code lines use the repository's RC3-era Ogg/Vorbis codec sources; do not assume a newer libVorbis bitstream implementation without checking the exact vendored source revision.

## Current status

- Baseline findings are confirmed by source inspection.
- No reset variant has been implemented or built yet.
- The next useful step is an instrumented Windows ACM harness that logs `acmStreamOpen` flags, `acmStreamReset`, `acmStreamConvert`, buffer flags/offsets, and the corresponding driver messages for the exact player or a minimal reproducer.
- Keep this work outside the release CI and do not change the preserved original binary.