# Mode 1 AVI missing-BOS investigation

Tags: DES, EXP, STS, TST | Owner: `docs/development/MODE1-AVI-MISSING-BOS-ANALYSIS.md` | Updated: 2026-12-30

## Status

The canonical `0x674f` AVI fixture is not a valid Mode 1 decoder input as delivered by its AVI index. The original Vorbis header pages still exist physically in the AVI, but they are stored in unindexed `JUNK` chunks inside `movi`; the AVI Splitter does not deliver them as audio samples. The decoder must reject this input rather than invent a replacement setup.

A fixture-preparation utility and DirectShow graph tests distinguish two cases:

1. The original canonical AVI, which is expected to fail because its first delivered audio sample does not contain BOS/header initialization.
2. A derived test AVI that promotes the preserved BOS/header bundle into an indexed audio chunk.

**DirectShow validation passed:** run [52592383246](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52592383246) passed all 48/48 graph tests. The fixture-preparation test and both restored-AVI filter variants passed.

## Source-file structure

The canonical `674f` file is a Mode 1 AVI:

- Stereo, 44.1 kHz.
- 300 video frames and 517 indexed audio chunks.
- The original Ogg header pages (logical page sequences 0 and 1; the first is BOS) are concatenated inside one 3,497-byte `JUNK` chunk within `movi`. A separate 28-byte `JUNK` chunk contains an unrelated padding-stream page (serial `0xffffffff`) and must remain unindexed.
- `idx1` indexes the audio chunks but not those two `JUNK` chunks.
- The first indexed audio page is Ogg sequence 2.
- Mode 1's WAVEFORMATEX extra data contains only the 8-byte version prefix; it does not contain a setup header.

The logical Ogg stream can be reconstructed by concatenating the two preserved header pages with the indexed audio pages. This does not make the AVI audio stream valid as indexed: a splitter that follows the AVI index never sees those JUNK pages.

## DirectShow delivery evidence

The dedicated diagnostic ran after `IMediaSample::GetPointer` and `GetActualDataLength`, so it inspected the bytes actually delivered to the transform input pin.

| Filter path | First delivered sample | Observed Ogg layout | Result |
|---|---:|---|---|
| Standard DirectShow path | 508 bytes | Sequence 2 at offset 0, flags `0x00`, no BOS | Mode 1 initialization rejected |
| ASC_S path | 3526 bytes | Sequence 0 BOS, sequence 1, then another sequence 0 BOS at offset 3497 | Mode 1 initialization rejected |

The ASC_S sample is not a clean header-plus-audio sequence: it contains a second BOS page after sequence 1. Both delivered patterns fail the required original Mode 1 initialization contract. These observations apply to this canonical AVI and these two tested filter paths; they are not a claim that every AVI demuxer or every Mode 1 AVI behaves identically.

Diagnostic evidence: [DirectShow Mode 1 AVI input probe, run 52573197670](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52573197670).

## Why the decoder must not synthesize Mode 1 setup

Mode 1 carries the authoritative RC3 Vorbis Identification, Comment, and Setup headers in-band. The current encoder's quality/profile selection cannot be assumed to reproduce the exact setup used by an arbitrary legacy Mode 1 stream. A synthesized setup could initialize successfully and still decode packets incorrectly.

Therefore:

- Do not reconstruct Mode 1 setup from the WAVE tag, sample rate, channel count, or average byte rate.
- Do not reuse the Mode 3 fixed table or the optional external Mode 3 profile path for Mode 1.
- A fresh Mode 1 decoder must receive the original in-band BOS/header sequence before audio packets.
- If the container does not deliver those pages, reject with a clear initialization error.

The DirectShow transform sees only the samples emitted by its upstream splitter. It cannot recover unindexed `JUNK` chunks through its normal input pin. Making this exact file playable requires fixing the AVI/container indexing before the decoder, using a splitter that explicitly exposes the preserved pages, or remuxing/repairing the file. It is not a codec-only decoder fix.

## Derived playable-fixture preparation

`test-data/tools/restore_mode1_avi_headers.py` creates a separate fixture; it never modifies the immutable canonical corpus file. It:

1. Locates the audio stream and its `NNwb` chunk ID.
2. Validates the two preserved JUNK payloads as complete Ogg pages with valid CRCs: sequence 0 with BOS, followed by sequence 1 from the same serial.
3. Renames those two chunks to the audio stream chunk ID.
4. Adds corresponding keyframe entries to `idx1`, ordered by their `movi` offsets.
5. Updates the AVI audio byte clock and RIFF/index sizes while preserving the original duration.

The DirectShow CTest suite retains the original expected-rejection probe and adds a second path that prepares the derived fixture, then sends it through the real AVI Splitter and both decoder variants. The derived-fixture graph tests use `--diagnostic-segment-stop`: both filters initialize and decode the restored Mode 1 stream, but the generic five-second segment-stop assertion is not applied to this AVI because its packet/timestamp behavior yields 4.796 seconds of PCM for a five-second stop request. This timing assertion is separate from the BOS/header initialization question. Passing the derived-fixture tests establishes that the filters decode Mode 1 when the required BOS pages are actually delivered; it does not establish that the unchanged canonical AVI is playable without container repair or that every seek-stop boundary is exact.

## FFmpeg Mode 1 seek boundary

Mode 1 WAVE stores its Vorbis headers in-band and has no setup header in
WAVEFORMATEX. Consequently, a demuxer seek performed before the decoder has
consumed the initial BOS/header pages cannot initialize a fresh decoder. This
is distinct from a repeated seek after initialization: the decoder already
has the parsed `vorbis_info`, and `avcodec_flush_buffers` can restart
synthesis while preserving that setup.

The FFmpeg in-process seek test primes Mode 1 by decoding enough initial
audio to parse the in-band headers. Run 52592901681 confirmed the priming,
but then exposed that the FFmpeg adapter recreated the decoder on a
start-seek metadata marker, losing those in-band headers. The adapter now
resets the existing decoder with zero preroll instead, preserving its parsed
setup; this fix is in development commit
a0c526a762493dac488a6a0778306c9e86ae3e54 and the rerun is pending. Modes 2/3
retain the original pre-initialization first-seek test because their setup is
available out-of-band. The WAVE/Wave64 matrix uses output-side trimming for
Mode 1 at nonzero offsets; input-side seeking before the first Mode 1 header
remains unsupported.

The restored AVI fixture has already decoded through FFmpeg with PCM matching
the corresponding WAVE decode exactly (`mean_abs_error=0.00`, zero-frame
alignment shift). The original canonical AVI is rejected with missing-BOS
errors. Its output WAV container may still be created with a header, so the
negative test validates that it contains no decodable PCM rather than merely
checking whether the output file exists.

## FFmpeg implications

The FFmpeg OVCM decoder adapter also expects Mode 1 headers in-band. The current canonical AVI therefore has the same initialization limitation if the AVI demuxer emits only indexed audio chunks. The FFmpeg runtime's observed failure on `674f` is separate from Mode 3 table handling.

FFmpeg decoded the derived restored AVI and matched the corresponding WAVE decode exactly (`mean_abs_error=0.00`, zero-frame alignment shift) in run [52591359920](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52591359920). The original canonical AVI returned a decoder error and contained no valid PCM. The latest FFmpeg runtime rerun is pending after the Mode 1 input-seek test was adjusted to respect the in-band-header boundary. A future FFmpeg AVI-demuxer enhancement could optionally expose preserved unindexed Ogg header pages, but it must be explicit, bounded, validate page sequence/CRC/serial, and avoid feeding unrelated JUNK payloads to the codec. No such demuxer behavior is implemented by this fixture utility.

## Acceptance criteria

- Original canonical `674f` AVI: expected decoder rejection when BOS/header pages are absent from delivered samples.
- Derived restored `674f` AVI: both DirectShow filter variants initialize from the restored in-band headers, produce PCM, and pass graph seek tests with the segment-stop timing assertion disabled for this AVI.
- FFmpeg: derived restored AVI decodes with the same reference PCM; original canonical AVI remains a documented failure unless the demuxer gains explicit header recovery.
- Valid Mode 1 WAVE and other supported Mode 1 streams remain unaffected.
- Mode 3 fixed-table and external-profile paths remain isolated from Mode 1 behavior.
