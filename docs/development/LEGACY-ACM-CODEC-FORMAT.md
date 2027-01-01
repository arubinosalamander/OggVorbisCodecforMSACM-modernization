# Legacy Vorbis ACM codec and WAVE format behavior

Tags: DES, STS, SCP, EXP | Owner: `docs/development/LEGACY-ACM-CODEC-FORMAT.md` | Updated: 2026-12-30

This document records the behavior found in the preserved RC3-era implementation under `src/vorbisacm/`. It is a compatibility and design reference, not a proposal to restore the original ACM driver as a product. The source and `legacy/vorbis.acm` remain historical/reference material. For the consolidated user and developer explanations, see the [OVCM codec reference](../OVCM-CODEC-REFERENCE.md) and [OVCM codec design](OVCM-CODEC-DESIGN.md).

## Encoder profile selection

The legacy driver exposes 88 standard profiles:

- Sample rates: 48,000, 44,100, 22,050, and 11,025 Hz.
- Channel counts: mono and stereo.
- Quality values: 0.0 through 1.0 in 0.1 increments.
- The source profile table also fixes the nominal `nAvgBytesPerSec` value for each sample-rate/channel/quality combination.

`oggFormatToIndex()` selects a profile using the WAVE format tuple, including sample rate, channel count, bit depth, and `nAvgBytesPerSec`. The selected profile's quality value is passed to `vorbis_encode_init_vbr()`.

The normal encoder path is therefore VBR. `nAvgBytesPerSec` is not an ABR target: the old ABR initialization path is disabled in the source. The value is still semantically important because it selects the profile and, for Mode 3, the decoder setup reconstruction.

The encoder initializes the Vorbis identification, comment, and setup headers. The comment includes `ENCODER=vorbis.acm`. Audio is written to one Ogg logical stream. The pseudo-CBR (“plus”) modes use a second logical stream for padding; padding pages are not audio and must not be submitted to Vorbis synthesis.

## Header storage by mode

| Mode | WAVE tags | In-band stream | WAVEFORMATEX extra / decoder setup |
|---|---|---|---|
| Mode 1 | `0x674f`, `0x676f` | BOS page and all three Vorbis headers are emitted at the beginning of the compressed stream. | Eight-byte version fields; no header pages in extra data. |
| Mode 2 | `0x6750`, `0x6770` | The same BOS/header pages remain at the beginning of the compressed stream. | Eight-byte version prefix plus two duplicate Ogg header pages for out-of-band initialization/seek. |
| Mode 3 | `0x6751`, `0x6771` | BOS page and all three Vorbis headers remain in the compressed stream. | Eight-byte version fields; the decoder reconstructs the matching Mode 2/2+ setup from the legacy profile for out-of-band initialization/seek. |

The source-level reason for the duplicate Mode 2/3 headers is now known. The normal ACM encode direction is PCM `pwfxSrc` to Vorbis `pwfxDst`, but the preserved `COggVorbisEncode::Create()` tests `pwfxSrc->wFormatTag` when setting the Mode 1/2/3 flags. Those mode flags are consequently unset on the normal encode path, so the encoder's Mode 2/3 in-band-header suppression branch is not reached. The historical binary was exercised directly and matches this behavior. An opt-in destination-tag control did reach the suppression branch and decoded correctly, but it changes the historical output layout; it is not adopted for compatibility.

The “plus” forms add pseudo-CBR padding; they do not change the audio encoder into ABR/CBR. For new WAVE output, the project recommends Mode 2+ (`0x6770`) as the default: it retains the in-band headers, carries the duplicate header pages in WAVEFORMATEX extra data, and its padding improves nominal byte-clock alignment in the tested legacy WAVE fixtures. Mode 2 (`0x6750`) is the non-PLUS alternative. This is a project recommendation, not a historical claim that the original codec declared Mode 2+ the only normative tag.

## RIFF fact metadata is separate from the codec profile

The RIFF `fact` chunk is container-wrapper metadata; it is not an input to the legacy 88-profile lookup. The canonical 12-second corpus has a legacy `fact` value of 529,200 for non-PLUS tags and 9,792 for PLUS tags. The PLUS value is not the decoded PCM frame count or the stream duration. Use the Ogg EOS granule and the source PCM frame count for duration/fidelity checks. Preserve the observed PLUS fact value when regenerating the canonical legacy fixture corpus; do not "correct" it to 529,200 as part of an ACM compatibility refresh.

## Mode 3 header reconstruction and the fixed dump

During decode, `PrepareHeader()` makes the setup available before audio synthesis:

1. Mode 1 parses the in-band headers from the compressed stream.
2. Mode 2 loads the duplicate header pages from WAVEFORMATEX extra data.
3. Mode 3 maps its tag to the corresponding Mode 2/2+ profile and calls `oggFormatMakeupExtraByte()` to reconstruct the same setup out-of-band.

Modes 2/3 still carry the original in-band BOS/header pages in their compressed payloads. When the decoder has already initialized from WAVE metadata, it skips the duplicate in-band header packets rather than submitting them as audio.

For Mode 3, `oggFormatToIndex()` uses the input WAVE format parameters to select the profile. In the normal original ACM project configurations, `_HAVE_DUMPEDFORMATDETAILS` is defined, so the decoder uses the pre-dumped format details in `dump.inl`. If that define is absent, the fallback creates a `COggVorbisEncode` instance with the selected profile and flushes its Ogg header pages to reconstruct the extra data.

The dump is not one universal Vorbis header. It contains per-profile WAVE format details: 88 Mode 2 entries and 88 Mode 2+ entries. The investigation found 82 unique header byte sequences in each group; corresponding Mode 2 and Mode 2+ header bytes are identical. Profile selection still matters: the entries are not interchangeable.

The original generator is `src/vorbisacm/dump.cpp`. It registers the local `DriverProc` with the ACM Manager, enumerates the driver's standard formats, and prints their `WAVEFORMATEX` details. It does not independently invent a generic header. The build recipe in `src/vorbisacm/dump.mak` runs `vorbis.exe > dump.inl`; `vorbis.exe` is built from the legacy source with the dumped-details define absent, exercising the generated-header fallback.

For a safe regeneration check, build the x86 `vorbisexe` project, copy its executable to a temporary directory, and run it there with stdout redirected to a temporary file. Do not overwrite the checked-in `dump.inl` until the regenerated 88-profile output has been compared and reviewed.

For the detailed explanation of how RC3 and current upstream libVorbis select codec setups, serialize the three Vorbis headers, and interact with Mode 3 reconstruction, see [VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md](VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md).

## Decode and container consequences

- The compressed audio payload is an Ogg stream, not a raw sequence of independent Vorbis frames.
- Ogg pages provide transport/framing boundaries; Vorbis packets may span pages. Page granule positions provide sample-position landmarks.
- All six tags retain the in-band Ogg BOS page and three Vorbis header packets at the start of the compressed data.
- Mode 2/2+ additionally duplicates its two header pages in WAVEFORMATEX extra data. Mode 3/3+ does not store those pages in extra data; it reconstructs the matching setup from the selected legacy profile for out-of-band start/seek.
- The decoder must skip duplicate in-band header packets when it has already initialized from Mode 2/3 out-of-band setup.
- Mode 3 setup reconstruction depends on the selected legacy profile. Changing `nAvgBytesPerSec` can select a different setup, not merely alter a duration estimate.
- Plus-mode padding is a separate logical stream. A demuxer/decoder must distinguish it from the audio logical stream and must not feed padding packets to Vorbis synthesis.
- The nominal `nAvgBytesPerSec` value is a format/profile selector and nominal clock value; it is not a promise that the VBR audio payload has that sustained rate.

### Original ACM binary and decoder-buffer oracle

The original ACM runtime workflow [run 52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990) exercised both the source-built baseline and the preserved historical binary `legacy/vorbis.acm` without installing either driver. For all six tags, the historical binary matched the source-built baseline's observed in-band BOS/header layout, Mode 2/2+ extra-page count, and EOS granule 529,200.

With 137-byte source chunks and 4,096-byte output buffers, both baseline implementations returned 526,912 frames for non-plus Mode 1/2/3 and all 529,200 frames for the plus tags. With 4,096/4,096 buffers, the historical binary returned 526,912 frames for Mode 1 non-plus but full duration for Mode 2/3 and all plus tags. The opt-in `OVCM_ACM_EOF_DRAIN` variant returned all 529,200 frames for all six tags across eight buffer combinations in [run 52735164102](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization).

This confirms the source-built baseline reproduces the historical binary for these tested encode/decode cases. It does not prove complete binary/source equivalence. The EOF-drain variant remains a separate repair experiment; the current product decoder already drains queued packets after each Ogg page and passes its six-tag round-trip tests.

## Implications for seeking design

A seek implementation must keep container time-to-byte mapping separate from codec restart and Vorbis synthesis recovery.

1. First establish the correct compressed byte offset from the source container. A wrong WAVE duration/byte-rate estimate cannot be repaired by resetting the decoder.
2. Identify the mode and make its header/setup available. Mode 1 requires the in-band headers to have been parsed or retained; Mode 2 requires the exact WAVE extra data; Mode 3 requires the exact legacy profile selection and matching reconstructed setup.
3. Resume from a valid Ogg page/packet boundary, not an arbitrary byte or an assumed one-packet-per-page boundary.
4. Decode sufficient Vorbis preroll to rebuild overlap/synthesis history, then trim decoded PCM to the requested sample position using valid granule/sample-position information.
5. For plus modes, ignore the padding logical stream when producing audio, while preserving any container/timing behavior that depends on it.

Consequently, `ACM_STREAMCONVERTF_START` or a generic decoder reset is not by itself an arbitrary-time seek solution. It can reset state for a new conversion sequence, but it does not locate a valid compressed packet, recreate missing mode-specific setup unless that path explicitly does so, or supply Vorbis overlap preroll.

The shared seeking contract is maintained in [SEEKING-DESIGN.md](SEEKING-DESIGN.md).

### Independent six-tag decoder cross-check

The isolated FFmpeg bridge was tested against FFmpeg 9.1's native Vorbis decoder, which is a separate implementation and does not call the OVCM bridge.

Linux runtime run [52727658206](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52727658206) performed two comparisons:

- **Original compressed-WAVE fixtures:** the experiment bridge decoded all six Mode 1/2/3 and plus-mode fixtures. Native FFmpeg decoded the corresponding Ogg logical streams reconstructed from the original WAVE payload and mode-specific header source. All six comparisons passed: 529,200 frames each, RMSE 0.816124, maximum absolute difference 1 LSB, correlation 0.999999996527.
- **Experiment-generated streams:** the experiment bridge encoded the canonical PCM source into all six modes, decoded those generated streams, and compared that PCM with native FFmpeg decoding of the generated Ogg streams. All six comparisons passed: 529,200 frames each, RMSE 0.816134, maximum absolute difference 1 LSB, correlation 0.999999996527.

The same run also passed the experiment fixture-matrix CTest and the complete Linux FFmpeg runtime matrix, including WAV/Wave64/AVI, seek, and pipe checks. The bridge fixture matrix deliberately fragments decoder input into 137-byte pieces and verifies contiguous granule-derived PCM positions.

This is independent **decode** agreement for the tested original fixtures and experiment-generated streams. It does not establish that the experiment encoder is byte-for-byte identical to the original ACM encoder, nor does it cover every sample-rate/channel/quality profile. The original 176-profile header oracle and all-profile internal round-trip tests cover separate parts of that space.
 
## Validation status and open work

**Source-verified:** the 88-profile table, VBR quality selection, mode-specific header paths, pseudo-CBR padding stream, fixed-dump use, and fallback header-generation path described above were inspected in the preserved RC3 source.

**Empirically verified:** the original x86 `vorbis.exe` generator was executed by the dedicated workflow. Mode 2 (`0x6750`) matched 88/88 profiles and Mode 2+ (`0x6770`) matched 88/88 profiles; all 176 comparisons matched exactly. The checked-in `dump.inl` was not overwritten. See [workflow run 52475890582](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475890582) and the detailed [setup/Mode 3 analysis](VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md).

**Previous upstream comparison:** an earlier investigation reported zero exact header matches across the 88 profiles when using the modern `upstream/libvorbis` source. This is evidence that current upstream setup generation is not a drop-in replacement for the RC3 snapshots; it does not replace a reproducible same-harness comparison report.

The actual RC3 regeneration check requires a Windows x86 runtime because the generator uses the Windows ACM Manager and the legacy `DriverProc`. A dedicated workflow now exists at `.github/workflows/legacy-vorbis-header-regeneration.yml`. It supports `workflow_dispatch` and a narrow `push` trigger on `src/vorbisacm/experiments/header-regeneration.trigger`. Since `development` is not the default branch and `master` is intentionally untouched, the ChatGPT GitHub connection starts it by updating that trigger file through its existing file-update operation; each run request is therefore an auditable commit on `development`. The dedicated workflow-dispatch API operation itself is not exposed by the connector. The workflow writes only to a temporary artifact directory and retains the generated dump plus a per-profile JSON comparison report. The successful 176/176 result is recorded above; future regeneration runs must likewise have their reports inspected before any result is claimed.

## Full legacy ACM profile runtime coverage

The Windows run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) exercised all 88 profile tuples and six tags: 528 encodes were performed with the checked-in historical binary, while the 1,056 exact-frame decode checks used the separately source-built opt-in `OVCM_ACM_EOF_DRAIN` variant. Those decode results are **not** evidence that the immutable binary itself returns every frame. The actual immutable-binary decode observations are separate: run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990) recorded 526,912 frames from 529,200 for non-PLUS tags in the 12-second 44.1-kHz stereo corpus, while PLUS outputs returned the full count. A newer one-second probe at 48-kHz stereo, quality 1.0 (profile 10), Mode 1 (`0x674f`), recorded 45,632 frames from an Ogg EOS granule of 48,000 (−2,368 frames) in [run 53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110). The product MFT/CLI decoder returned 48,000 frames for that same legacy-encoded stream. This is a real observed decoder-output difference; do not hide it behind a modern decoder's full-granule expectation or claim complete behavioral equivalence. The cause and buffer/duration/tag dependence remain under investigation. The exact-frame EOF-drain variant remains a separate experiment, not the immutable compatibility oracle.

## Exact legacy profile-selection rule — 2027-01-01 correction

The source-level selection rule is more specific than "use nAvgBytesPerSec":

1. `oggFormatToIndex()` iterates the 88 entries in `aOggFormatIndexToDetail` in their declared order.
2. It filters by exact sample rate, channel count, and bits per sample.
3. It computes the signed difference between input `nAvgBytesPerSec` and the table entry, then compares absolute differences.
4. An exact match terminates the scan immediately.
5. Otherwise the smallest absolute difference wins. Equal-distance ties do not replace the current entry, so the first matching table entry wins.
6. The selected table entry's `flQuality` is passed to `vorbis_encode_init_vbr()`. The nominal byte rate is a profile selector, not an ABR target and not a measurement of the encoded payload.

The original decoder's Mode 3/3+ path does not read an `OVM3` private extension. It copies the ordinary legacy WAVEFORMATEX fields, rewrites the tag to Mode 2/2+, calls `oggFormatMakeupExtraByte()`, and seeds Ogg sync with the generated header pages. Therefore the ordinary `nAvgBytesPerSec` value is the input to the old profile reconstruction path. A duration-normalized value can select a different setup.

The immutable reference binary is `legacy/vorbis.acm` (Git blob SHA `b3cbe91134df92b67f1201000778f98724c098a9`, 1,359,872 bytes). The binary and `src/vorbisacm/` source are read-only. A process-local probe may load the binary for observation; it must not rebuild, install, register, or modify the ACM.

The consolidated acceptance matrix, product scope and Repair limitations are in [LEGACY-ACM-COMPATIBILITY-MATRIX.md](LEGACY-ACM-COMPATIBILITY-MATRIX.md).


## Immutable ACM decode-output observation — 2027-01-01

The immutable `legacy/vorbis.acm` must be distinguished from the source-built EOF-drain experiment. In run [53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110), the actual checked-in binary was loaded through process-local ACM Manager registration. For profile index 10 (48 kHz, stereo, Q=1.0), tag `0x674f`, the encoder emitted an Ogg EOS granule of 48,000 frames, but the original decoder returned 45,632 frames with 4,096-byte source and destination buffers. The MFT/CLI decoder returned 48,000 frames. This is a confirmed difference in the tested call sequence, not proof of a universal 4.9% truncation rule. The older 12-second corpus observation (526,912/529,200 for non-PLUS; 529,200/529,200 for PLUS) shows the result is not a single fixed ratio. Future oracle tests must record the exact tag, profile, input duration, source/destination buffer sizes, returned PCM frames, and Ogg granule. Compare PCM over the common decoded prefix and report frame deltas separately. Do not use the source-built EOF-drain variant as a substitute for immutable-binary behavior.
