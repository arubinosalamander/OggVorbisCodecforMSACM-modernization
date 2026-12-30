# Mode 1/2 encoder header oracle

Tags: EXP, TST, STS | Owner: `docs/development/MODE12-HEADER-ORACLE-EXPERIMENT.md` | Updated: 2026-12-30

## Question

Does the isolated RC3-based experiment reproduce the original Vorbis.acm header pages for every Mode 1 and Mode 2 profile, and does it place those same bytes in the correct part of the legacy stream/container representation?

## Oracle and provenance

The oracle is the fixed Mode 2/2+ header table extracted from the preserved original `experiments/src/vorbisacm/dump.inl`. The original x86 ACM regeneration workflow independently reproduced the dump's 88 Mode 2 and 88 Mode 2+ entries exactly (176/176); see [run 52475890582](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475890582).

Mode 1 and Mode 2 use the same RC3 encoder setup for a given rate/channel/quality profile. Their storage behavior differs: Mode 1 emits the header pages in-band; Mode 2 stores them in `WAVEFORMATEX` extra data after the eight-byte ACM/libVorbis version prefix.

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
5. Checks that Mode 2 does not emit its out-of-band headers into the compressed audio payload.

## Result

**Implementation status:** added to the experiment CMake/CTest suite. **Execution status: PASS.** Windows x64 codec CI [run 52725926443](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52725926443) built the test and passed all 10 CTest cases, including `mode12_header_oracle` (0.66 seconds). The exact commit tested was `eebf994e019f683dbc4616a0de1b45a2e66d3570`.

## Interpretation and limits

A passing result will establish exact Mode 1/2 header generation and storage behavior for the 176 legacy profiles under the isolated RC3 implementation, using the preserved original ACM dump as the independent byte oracle.

It will not establish:

- byte-identical audio packets for arbitrary PCM inputs;
- complete Mode 1/2 decoder equivalence for every stream lifecycle or malformed input;
- compatibility of every root product host/container path;
- full specification reproduction for ACM DriverProc/ACM Manager behavior.

The existing six-tag encoder/decoder round trips are useful regression coverage, but because encoder and decoder share the RC3 implementation they are not an independent original-ACM audio oracle. Decoder-side PCM fidelity and cross-component acceptance remain separate work.

## Current-product disposition

This is experiment-only evidence. No root product source is changed by this test. If the 176-profile check passes, it confirms the existing RC3 header-generation assumption for Mode 1/2; any product change still requires a separately identified defect and product-level regression evidence.
