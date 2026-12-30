# Mode 1/2 encoder header oracle

Tags: EXP, TST, STS | Owner: `docs/development/MODE12-HEADER-ORACLE-EXPERIMENT.md` | Updated: 2026-12-30

## Question

Does the isolated RC3-based experiment reproduce the original Vorbis.acm header pages for every Mode 1 and Mode 2 profile, and does it place those same bytes in the correct part of the legacy stream/container representation?

## Oracle and provenance

The oracle is the fixed Mode 2/2+ header table extracted from the preserved original `experiments/src/vorbisacm/dump.inl`. The original x86 ACM regeneration workflow independently reproduced the dump's 88 Mode 2 and 88 Mode 2+ entries exactly (176/176); see [run 52475890582](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475890582).

Mode 1 and Mode 2 use the same RC3 encoder setup for a given rate/channel/quality profile. **Both normal PCM-to-Vorbis encode paths emit the three Vorbis header packets in-band.** Mode 2 additionally stores the two Ogg header pages in WAVEFORMATEX extra data after the eight-byte ACM/libVorbis version prefix. The extra copy supports out-of-band setup when starting or seeking away from the beginning; it does not replace the in-band pages.

## Method

The `mode12_header_oracle` CTest iterates:

- 4 sample rates: 48,000, 44,100, 22,050, and 11,025 Hz;
- 2 channel layouts: mono and stereo;
- 11 quality/profile entries per rate/channel;
- Mode 1/2 and Mode 1+/2+ pairs.

For each of the 176 profiles it:

1. Retrieves the corresponding original fixed header pages from the Mode 2/2+ dump table.
2. Generates headers with the isolated RC3 Mode 1 and Mode 2 encoder configurations and requires exact byte equality with the oracle.
3. Calls the Mode 1 encoder with empty input and checks that it emits exactly the expected header pages once, not again on a subsequent empty call.
4. Builds Mode 2 `WAVEFORMATEX` extra data and checks that the bytes after the eight-byte version prefix exactly match the oracle, allowing only the single zero byte required for WORD alignment.
5. Calls the Mode 2 encoder with empty input and checks that it emits the same in-band header pages exactly once; the extra-data copy is checked independently against the preserved oracle.

## Result

**Profile/header test:** the corrected `mode12_header_oracle` checks both Mode 1 and Mode 2 in-band output, plus the Mode 2 extra-data copy, across all 176 profiles. Windows x64 experiment codec CI [run 52734633502](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633502) passed all 10 CTest cases.

**Original ACM runtime oracle:** Windows x86 run [52735164102](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735164102) built the preserved `DriverProc` baseline and an opt-in `OVCM_ACM_EOF_DRAIN` variant without installing or registering either driver. All six baseline encoder outputs had an in-band BOS page and Vorbis identification header and ended at granule 529,200 for the 12-second PCM source. Mode 2/2+ WAVEFORMATEX extra data contained two Ogg header pages; Mode 1/1+ and Mode 3/3+ extra data contained only the eight-byte version fields.

With 137-byte source chunks and a 4,096-byte destination buffer, the baseline decoder returned 526,912 frames for non-plus Mode 1/2/3 (tags `0x674f`, `0x6750`, `0x6751`); the plus tags returned all 529,200 frames. The opt-in EOF-drain variant returned all 529,200 frames for all six tags across eight tested source/destination buffer pairs. The preserved historical binary was then compared directly in [run 52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990): its in-band headers, Mode 2 extra pages, EOS granules, and observed small-chunk decoder results matched the source-built baseline for all six tags. The follow-up destination-tag control in [run 52736547762](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52736547762) proved that reading the mode from `pwfxDst` reaches the Mode 2/3 header-suppression branch: Mode 1 stays in-band, Mode 2 uses only its two extra-data pages, and Mode 3 uses only profile reconstruction. All 48 corrected-variant decodes returned 529,200 frames across eight buffer pairs. This is a diagnostic control, not an adopted compatibility behavior, because the historical binary emits in-band headers for all six tags.

## Interpretation and limits

The combined historical-binary oracle and 176-profile tests establish the in-band header behavior and Mode 2 duplicate extra-data behavior for the tested profile set. The EOF-drain variant demonstrates a targeted correction for the observed small-chunk truncation, but does not prove full reproduction of every DriverProc/ACM Manager edge case or byte-identical audio packets for arbitrary PCM inputs.

It will not establish:

- byte-identical audio packets for arbitrary PCM inputs;
- complete Mode 1/2 decoder equivalence for every stream lifecycle or malformed input;
- compatibility of every root product host/container path;
- full specification reproduction for ACM DriverProc/ACM Manager behavior.

The existing six-tag encoder/decoder round trips are useful regression coverage, but because encoder and decoder share the RC3 implementation they are not an independent original-ACM audio oracle. Decoder-side PCM fidelity and cross-component acceptance remain separate work.

## Current-product disposition

**Adopted.** The root product `Encoder` now emits the original in-band header pages for all six tags. The destination-tag diagnostic variant is explicitly not adopted because it diverges from the historical binary. Mode 2/2+ retains the duplicate header pages in WAVEFORMATEX extra data; Mode 3/3+ retains profile-derived out-of-band setup for seek/restart. Product MFT/CLI validation [run 52733938840](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938840) passed all 8 CTest cases, including the six-tag round trip and 176-profile Mode 3 product comparison. Product/experiment FFmpeg Linux validation [run 52734633482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633482) passed the updated in-band streams against FFmpeg 9.1's native decoder. The coordinated Windows product validation remains a separate release gate.


## Expanded historical ACM runtime profile matrix

The original ACM runtime probe has been extended to select any of the 88 ACM format indices rather than hardcoding profile 32 (44.1 kHz stereo / quality 1.0). The index mapping is documented in [OVCM codec design](OVCM-CODEC-DESIGN.md). A deterministic one-second PCM16 fixture generator creates the correct rate/channel input for each index.

The expanded Windows workflow now exercises the preserved historical binary across all 88 profiles and all six WAVE tags. For each encoded WAVE, the opt-in EOF-drain decoder is checked with 137/4,096 and 4,096/4,096 source/destination buffer sizes, and decoded PCM is compared against the generated source with exact-frame enforcement. This yields 528 historical encodes and 1,056 decode/fidelity checks. The expanded Windows runtime matrix passed in [run 52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483): 528 historical-binary encodes (88 profiles × six tags) and 1,056 EOF-drain decodes (two buffer pairs per encoded file) all returned exact frame counts. The matrix covers 48/44.1/22.05/11.025 kHz, mono/stereo, and quality 0.0–1.0. PCM fidelity metrics are diagnostic; the hard gate is exact frame count, valid Ogg EOS/granule, and successful decode. This establishes runtime profile coverage for deterministic one-second fixtures, not arbitrary PCM payload equivalence or malformed-stream behavior. The 176-profile header-table oracle remains a separate exact-byte check and does not substitute for this runtime matrix.

## Truncated-stream EOF handling

The same Windows oracle now generates valid RIFF/WAVE files truncated at the first audio page whose granule reaches 80% of the full stream. For profile index 32 (44.1 kHz stereo / quality 1.0), the EOF-drain variant returned non-empty partial PCM of 0.77932 seconds for all six tags at both 137/4,096 and 4,096/4,096 source/destination buffer sizes; replay after EOS remained empty. This passed in [run 52742215001](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52742215001). This is representative truncation coverage, not a complete malformed-page/CRC or all-profile truncation matrix.
