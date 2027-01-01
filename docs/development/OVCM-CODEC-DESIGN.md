# OVCM codec design and implementation reference

Tags: DES, STS, SCP | Owner: `docs/development/OVCM-CODEC-DESIGN.md` | Updated: 2026-12-30

## Purpose and terminology

OVCM is the repository's name for the Ogg Vorbis Codec for MSACM modernization. The audio codec is Vorbis; Ogg is the page/packet transport; the six OVCM WAVE tags and their WAVEFORMATEX metadata define the legacy container-facing compatibility layer.

Do not conflate these layers:

- **Vorbis:** audio transform codec, headers, analysis, synthesis, and PCM reconstruction.
- **Ogg:** logical streams, packets, pages, BOS/EOS flags, lacing, serial numbers, and granule positions.
- **OVCM WAVE wrapper:** proprietary legacy WAVE format tags, profile metadata, WAVEFORMATEX extra data, and PLUS padding stream behavior.
- **Host integration:** original ACM DriverProc versus the modern MFT/CLI, DirectShow, and FFmpeg 9.1 interfaces.

The historical ACM implementation and binary are references, not release products. `experiments/` reproduces and tests their observable behavior. Root `mf-transform/`, `directshow/`, and `ffmpeg/` remain the RC3-based current products. This document describes the shared format/codec contract and identifies which claims are source-verified versus runtime-verified.

## WAVE tag registry

| Logical mode | Non-PLUS tag | PLUS tag | Header strategy | Additional data |
|---|---:|---:|---|---|
| Mode 1 | `0x674f` | `0x676f` | In-band BOS and three Vorbis headers | Eight-byte version metadata |
| Mode 2 | `0x6750` | `0x6770` | In-band BOS and three headers; duplicate pages also in WAVE extra | Eight-byte version prefix + two Ogg header pages |
| Mode 3 | `0x6751` | `0x6771` | In-band BOS and three headers; profile-derived out-of-band setup | Eight-byte version metadata; setup reconstructed from matching Mode 2/2+ profile |

The six tags are not six different audio codecs. They are three header/setup strategies, each with an optional PLUS padding behavior. The Vorbis audio coding path is VBR in all six variants.

## Profile table and index mapping

The legacy ACM table has 88 entries. Each of the eight rate/channel groups contains eleven quality values, 0.0 through 1.0 in 0.1 increments.

| ACM profile index | Sample rate | Channels | Quality indices |
|---:|---:|---:|---|
| 0–10 | 48,000 Hz | 2 | 0.0–1.0 |
| 11–21 | 48,000 Hz | 1 | 0.0–1.0 |
| 22–32 | 44,100 Hz | 2 | 0.0–1.0 |
| 33–43 | 44,100 Hz | 1 | 0.0–1.0 |
| 44–54 | 22,050 Hz | 2 | 0.0–1.0 |
| 55–65 | 22,050 Hz | 1 | 0.0–1.0 |
| 66–76 | 11,025 Hz | 2 | 0.0–1.0 |
| 77–87 | 11,025 Hz | 1 | 0.0–1.0 |

Within each group, the final index corresponds to quality 1.0. Profile lookup is based on sample rate, channels, bit depth, and nominal `nAvgBytesPerSec`; the rate table is not an ABR target. `oggFormatToIndex()` chooses the closest matching table entry, and the selected quality is passed to `vorbis_encode_init_vbr()`.

The source's nominal bitrate table (kb/s; equivalently `nAvgBytesPerSec × 8`) is:

| Rate | Channels | Q0.0 | Q0.1 | Q0.2 | Q0.3 | Q0.4 | Q0.5 | Q0.6 | Q0.7 | Q0.8 | Q0.9 | Q1.0 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 48,000 Hz | Stereo | 64 | 80 | 96 | 112 | 128 | 160 | 192 | 240 | 256 | 350 | 450 |
| 48,000 Hz | Mono | 48 | 64 | 72 | 80 | 88 | 96 | 112 | 128 | 144 | 192 | 256 |
| 44,100 Hz | Stereo | 64 | 80 | 96 | 112 | 128 | 160 | 192 | 240 | 256 | 350 | 450 |
| 44,100 Hz | Mono | 48 | 64 | 72 | 80 | 88 | 96 | 112 | 128 | 144 | 192 | 256 |
| 22,050 Hz | Stereo | 56 | 72 | 80 | 88 | 96 | 112 | 144 | 176 | 192 | 256 | 320 |
| 22,050 Hz | Mono | 36 | 42 | 48 | 52 | 56 | 64 | 80 | 88 | 96 | 128 | 168 |
| 11,025 Hz | Stereo | 36 | 44 | 50 | 52 | 56 | 64 | 80 | 96 | 112 | 144 | 168 |
| 11,025 Hz | Mono | 22 | 26 | 28 | 30 | 32 | 34 | 40 | 48 | 56 | 72 | 88 |

These values are legacy nominal format metadata, not measured output bitrates or ABR constraints.

The fixed Setup Header dump contains 88 Mode 2 entries and 88 Mode 2+ entries. The corresponding Mode 2 and Mode 2+ setup-header bytes are identical per profile, but profile selection still matters. The table has 82 unique byte sequences in each group; do not treat entries as interchangeable merely because some profiles share bytes.

## Encoding pipeline

The historical encoder's normal data path is PCM `pwfxSrc` to Vorbis `pwfxDst`.

1. `COggVorbisEncode::Create()` initializes Vorbis state and selects the output profile from the destination WAVE format.
2. The quality value is supplied to `vorbis_encode_init_vbr()`. The historical ABR initialization branch is disabled.
3. The encoder initializes a Vorbis comment and adds `ENCODER=vorbis.acm`.
4. It creates an Ogg audio logical stream and a separate padding logical stream.
5. `vorbis_analysis_headerout()` creates Identification, Comment, and Setup header packets. The packets are queued on the audio stream.
6. PCM16 input is converted from interleaved signed samples into Vorbis floating-point analysis buffers.
7. `vorbis_analysis()`, `vorbis_bitrate_addblock()`, and `vorbis_bitrate_flushpacket()` produce compressed Vorbis audio packets.
8. Audio packets enter the Ogg audio stream; `ogg_stream_pageout()` / `ogg_stream_flush()` produce Ogg pages.
9. `WritePage()` copies page headers and bodies to the ACM output buffer, retaining partial-page state across calls.

The Ogg audio stream carries the Vorbis audio packets. Ogg pages can contain several packets or fragments of packets; code must not assume one packet per page. The EOS page's granule position represents the final decoded PCM sample position.

## Historical header-placement behavior

The source contains flags for Mode 1, Mode 2, and Mode 3. The encoder's header-write logic emits pages for Mode 1 and discards the initial header pages for Mode 2/3 when their flags are set.

However, the ordinary ACM encode direction is PCM source to Vorbis destination, and the preserved `COggVorbisEncode::Create()` selects those mode flags from `pwfxSrc->wFormatTag` by default. Since the source is PCM, the mode flags are not set. The suppression branch is therefore dormant in the normal path.

Direct execution of the historical binary and the source-built baseline confirmed the observable result for all six tags in the tested profile: **all six outputs carry in-band BOS and Vorbis headers**. Mode 2/2+ additionally stores two duplicate Ogg header pages in WAVEFORMATEX extra data. Mode 1/1+ and Mode 3/3+ extra data contain the eight-byte version fields. Mode 3/3+ setup is separately reconstructed by the decoder from the profile table.

An opt-in destination-tag diagnostic build reaches the intended suppression branch: Mode 1 remains in-band, Mode 2 relies on the extra-data pages, and Mode 3 relies on profile reconstruction. It decodes correctly in the tested matrix, but it differs from the historical binary and is **not adopted** for compatibility reproduction.

## Mode-specific decode initialization

`COggVorbisDecode::Create()` identifies the source WAVE tag and sets the Mode 1/2/3 and PLUS flags. `PrepareHeader()` then prepares the three Vorbis headers before synthesis:

- **Mode 1:** initializes Ogg sync and reads the first in-band BOS/header pages from the compressed payload.
- **Mode 2:** copies the duplicate Ogg header-page sequence from WAVEFORMATEX extra data into Ogg sync state.
- **Mode 3:** copies the base WAVE format, changes the tag to the corresponding Mode 2 or Mode 2+ tag, calls `oggFormatMakeupExtraByte()`, and feeds the reconstructed header pages through the ordinary Vorbis header parser.

After the header packets are accepted, the decoder initializes Vorbis synthesis and block state. It reads compressed bytes into `ogg_sync_state`, extracts pages, submits them to `ogg_stream_state`, extracts packets, calls `vorbis_synthesis()` and `vorbis_synthesis_blockin()`, then drains samples with `vorbis_synthesis_pcmout()` and `vorbis_synthesis_read()`. Float samples are converted to signed 16-bit PCM.

For Mode 2/3, the decoder has already initialized from WAVE metadata before encountering the in-band headers. It must skip those duplicate header packets rather than submitting them as audio. For PLUS, the padding logical stream is not audio and must never be sent to Vorbis synthesis.

## PLUS / pseudo-CBR mechanism

PLUS is controlled by the output WAVE tag. It does not change the Vorbis encoder from VBR to ABR/CBR: `vorbis_encode_init_vbr()` is used for both PLUS and non-PLUS paths.

The encoder maintains a second Ogg logical stream for padding. The audio stream uses serial number 0; the padding stream is initialized with serial number -1 (the unsigned Ogg serial value `0xffffffff`). When the output byte count falls short of the nominal estimate derived from PCM input bytes and the destination format's nominal byte rate, it inserts an empty padding packet and flushes a padding page. The padding stream is therefore conditional: a PLUS file need not contain pseudo-CBR padding pages when its audio pages already meet or exceed the target. Separately, the encoder has a stream-liveness fallback that can emit one empty padding page even for a non-PLUS tag when source bytes were consumed but no audio page was available for that ACM call. That fallback is not rate matching. The exact PLUS insertion decision includes a margin and buffer-capacity checks; it is not a fixed-size packet schedule.

Consequences:

- The audio logical stream remains VBR.
- Padding is a distinct Ogg logical stream, not silent PCM and not Vorbis audio.
- A demuxer must identify logical streams and exclude padding from audio synthesis.
- PLUS can increase output size by adding padding pages and makes the aggregate byte clock track the nominal WAVE byte rate more closely when the audio payload falls below that estimate; it does not guarantee constant instantaneous bitrate.
- Mode 2+ and Mode 3+ use the corresponding PLUS profile's WAVE metadata; their reconstructed setup header bytes match the corresponding non-PLUS profile entries.

## Recommended normative profile policy

The historical format supports all six tags. The project should keep all six tags valid for decoding and compatibility output. For new WAVE output, **Mode 2+ (`0x6770`) is the recommended default profile**, with Mode 2 (`0x6750`) as the non-PLUS alternative.

Rationale:

1. Mode 2 includes explicit duplicate header pages in WAVEFORMATEX extra data, making setup available without relying solely on a stream beginning at the first Ogg page.
2. Historical output still includes the in-band headers, so ordinary sequential Ogg parsing remains possible.
3. PLUS padding improves the nominal byte-rate/duration relationship in the canonical legacy WAVE fixtures. This matters to WAVE consumers that estimate duration or seek offsets from `nAvgBytesPerSec`.
4. Mode 2+ avoids Mode 3's dependence on a correctly identified profile and regenerated/fixed setup table for out-of-band initialization.

This recommendation is a project policy, not a claim that the original author declared Mode 2+ the sole normative standard. The `vorbis.exe` CLI implements it: omitted `-m` selects Mode 2+; explicit mode arguments take precedence. This default does not remove Mode 1/2/3 decode support, rewrite historical files, or alter decoder tag detection. The CLI's default and explicit-override behavior are covered by dedicated CTest cases; product CI must pass before this change is considered validated. This is intentionally a CLI default: MFT output media-type negotiation and FFmpeg's codec/tag selection remain explicit host/API decisions, so this change does not silently change those interfaces.

## Known runtime defect and experimental correction

The original decoder can accept EOS while packets remain queued in `ogg_stream_state`. Under tested small ACM Manager buffer partitions, the historical binary loses 2,288 output frames for non-PLUS Mode 1/2/3. The opt-in `OVCM_ACM_EOF_DRAIN` experiment drains queued packets, then processes complete pages already buffered in `ogg_sync_state`, and declares EOS only when both queues are empty and EOF has been reached. It restored the expected 529,200 frames for the tested 44.1 kHz stereo / quality-1 fixture across six tags and eight buffer combinations.

This is a bounded historical ACM decoder finding. The opt-in variant is separate from the preserved baseline. It is not evidence of a defect in the root MFT/CLI, DirectShow, or FFmpeg decoders, which have independent implementations and tests.

## Seeking and stream lifecycle

The historical ACM driver rejects asynchronous stream open. It is a synchronous conversion interface. Its decoder handles `ACM_STREAMCONVERTF_END` but does not implement the synchronous `ACM_STREAMCONVERTF_START` restart behavior in the baseline. `ACMDM_STREAM_RESET` is not the synchronous seek mechanism. Neither header availability nor decoder reset solves arbitrary-time seek.

A valid random seek requires:

1. Correct container time-to-byte mapping.
2. A valid Ogg page and packet restart point.
3. Mode-specific setup/header availability.
4. Vorbis overlap/preroll decoding.
5. Granule/sample-position mapping and PCM trimming to the requested target.

The original driver does not implement this complete sequence. Modern DirectShow and FFmpeg adapters implement their own host-specific seek paths; those are not capabilities inherited from the historical ACM driver.

## Evidence and remaining coverage

Verified source behavior:

- 88 profile definitions and the rate/channel/quality index mapping.
- VBR quality initialization and disabled ABR branch.
- Six tag values and the three header/setup strategies.
- PLUS padding logical stream and its nominal-rate insertion heuristic.
- Mode 3 reconstruction from the Mode 2/2+ profile dump.

Empirically verified:

- The preserved historical binary and source-built baseline agree on all-six-tag header layout, Mode 2 extra pages, EOS granule, and tested small-buffer decode observations for 44.1 kHz stereo / quality 1.0.
- The EOF-drain experiment returns exact full-frame output for the original 44.1 kHz stereo / quality-1 fixture across the tested six-tag/eight-buffer matrix.
- Windows run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) completed 528 encodes with the immutable historical binary across 88 profiles × six tags and 1,056 exact-frame decodes with the separate source-built EOF-drain variant. It does not establish exact-frame decode behavior for the immutable binary. The immutable decoder has separate observed EOF differences: 526,912/529,200 frames for non-PLUS tags in the 12-second corpus (run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990)); and 45,632/48,000 frames for profile 10, Mode 1, one-second 48-kHz stereo (run [53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110)). These call-sequence-dependent differences are not to be overwritten by the EOF-drain experiment.
- That matrix exposed a second EOF boundary: a single input buffer can leave complete pages in `ogg_sync_state` after the final source byte is consumed. The EOF-drain variant now drains queued packets, then complete buffered pages, and only then accepts EOF. The all-profile run passed with this ordering.
- The RC3 setup dump generator reproduces all 176 Mode 2/2+ profile entries exactly.
- A truncated-stream test removed the audio page at the 80% granule boundary from a one-second profile-32 file. The EOF-drain decoder returned non-empty partial PCM (0.77932 seconds) for all six tags at both 137/4,096 and 4,096/4,096 buffer pairs, with no restart replay; Windows run [52742215001](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52742215001).

Still unverified:

- Exact historical binary/source equivalence for audio packet payloads across arbitrary PCM content; the all-profile runtime matrix establishes frame/layout behavior, not bit-for-bit packet equivalence.
- Corrupt-page/CRC recovery and truncated-stream behavior across the full tag/profile matrix; only the representative profile-32 partial-stream case is covered so far.
- Arbitrary-time seeking through actual ACM Manager/player call sequences.

The 88-profile/six-tag runtime matrix is complete for deterministic one-second fixtures, and representative truncated EOF behavior is covered for all six tags. Do not generalize this to arbitrary PCM content, corrupt-page recovery, full-profile truncation, seek correctness, or complete line-by-line ACM API specification coverage.

## Related documents

- [User-facing OVCM codec reference](../OVCM-CODEC-REFERENCE.md)
- [Legacy ACM codec and WAVE format behavior](LEGACY-ACM-CODEC-FORMAT.md)
- [Mode 1/2 header oracle experiment](MODE12-HEADER-ORACLE-EXPERIMENT.md)
- [Vorbis setup and Mode 3 compatibility](VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md)
- [ACM seek experiment](ACM-SEEK-EXPERIMENT.md)
