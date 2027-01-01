# Vorbis encoder setup generation and Mode 3 compatibility

Tags: DES, SCP, STS | Owner: `docs/development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md` | Updated: 2026-12-30

## Purpose and current decision state

This note explains how an encoder arrives at the Vorbis headers, how the preserved RC3 implementation differs from the current upstream implementation, and why that matters to the ACM Mode 3 format.

It records source-level findings, the selected product/experiment separation, and the evidence required before changing the product's Mode 3 setup strategy.

## The key distinction: setup first, headers second

Vorbis does not choose a pre-existing complete header blob by looking up a sample-rate/quality tuple. The encoder first constructs a codec setup in its internal `vorbis_info` / codec-setup state. The setup includes short and long block sizes; Floor configurations and their codebook references; psychoacoustic and noise-normalization parameters; residue configurations; channel mapping and stereo coupling; mode configuration; and the codebooks needed by the setup.

The setup is then serialized into the Vorbis Setup Header. The header is the serialized description of the encoder's selected codec configuration; it is not the source from which the encoder's quality settings are selected.

The standard header sequence consists of:

1. **Identification Header** — stream version, channel count, sample rate, bitrate hints, block sizes, and framing.
2. **Comment Header** — vendor string and user comments.
3. **Setup Header** — codebooks and the Floor, Residue, Mapping, and Mode configuration needed to decode the audio packets.

The decoder parses these headers before decoding audio. The audio packets are encoded against that setup. A decoder cannot generally substitute a different Setup Header merely because the replacement is also valid Vorbis.

## RC3: quality input is expanded into setup parameters

The preserved RC3 implementation is in `src/libvorbis/lib/vorbisenc.c`.

The ACM encoder in `src/vorbisacm/encode.cpp`:

1. Resolves the requested WAVE format to one of the 88 ACM profiles using `oggFormatToIndex()`.
2. Reads the selected profile's channel count, sample rate, nominal `nAvgBytesPerSec`, and `flQuality`.
3. Calls `vorbis_encode_init_vbr(&vi, channels, sample_rate, quality)`.
4. Initializes analysis state and calls `vorbis_analysis_headerout()` to obtain the three Vorbis header packets.
5. Queues those packets into the Ogg stream. The normal PCM-to-Vorbis path retains the BOS/header pages in-band for all six modes. Mode 2/2+ separately stores two header pages in WAVEFORMATEX extra data; Mode 3/3+ stores only version fields there and reconstructs the matching setup from the legacy profile for out-of-band initialization/seek.

The 88 entries are ACM format profiles, not 88 independently stored complete Vorbis headers in the encoder.

### RC3 quality mapping

In RC3, `vorbis_encode_setup_vbr()` first applies a small positive epsilon to quality, clamps it to the supported range, and calculates `iq` (the integer quality interval based on quality multiplied by ten) and `dq` (the fractional position within that interval).

The implementation uses these values to interpolate some quality-indexed arrays. For example, ATH floating/absolute thresholds and low-pass settings are interpolated between adjacent entries. Other values, such as the stereo point dB index, are selected by the integer interval. The function also initializes high-level settings for block types and records channel/rate information through `vorbis_encode_toplevel_setup()`.

Then `vorbis_encode_setup_init()` turns those high-level settings into the detailed codec setup. It calls setup helpers using RC3's compiled-in data, including:

- `_floor_44_128_books` and `_floor_44_128`;
- `_floor_44_1024_books` and `_floor_44_1024`;
- `_psy_global_44`;
- tone-mask, tone-peak, compand, noise-suppress, noise-bias, and ATH tables;
- `_residue_template_44_stereo` or `_residue_template_44_uncoupled`.

The helper functions translate/interpolate these source tables and high-level quality values into concrete Floor, Residue, and psychoacoustic setup structures. Channel count also affects setup: for two-channel input with coupling enabled, RC3 takes the stereo residue/coupling path; otherwise it takes the uncoupled path.

Therefore, the RC3 setup is not simply “quality index N selects header N.” It is a sequence: profile selection -> quality input -> quality mapping/interpolation -> setup helper calls and static setup data -> finalized codec setup -> serialized headers.

The source uses many names containing `44`, and the nearby bitrate approximation helper is explicitly tuned for 44.1 kHz. Do not infer from the profile list alone that every internal tuning table is a separate per-sample-rate table.

## Current upstream: template selection followed by setup construction

The current source snapshot under `upstream/libvorbis/lib/vorbisenc.c` follows a different architecture.

Its `vorbis_encode_setup_vbr()` bounds the requested quality, stores it as the requested quality, calls `get_setup_template(channels, rate, quality, ...)`, receives a matching `ve_setup_data_template` and a fractional `base_setting` within that template, and initializes high-level setup settings from the selected template.

`get_setup_template()` walks the setup-template list and checks channel-coupling restrictions, sample-rate restrictions, and the requested quality range. It then maps the requested quality between adjacent entries in the template's quality mapping to produce a fractional setup position.

`vorbis_encode_setup_init()` uses the selected template and that setup position to construct block-size, Floor, psychoacoustic, stereo, noise-normalization, tone-mask, compand, peak, noise-bias, ATH, mapping, and residue setup. This is still a generated setup; it is not a lookup of a finished header byte string.

### RC3 versus upstream

The two implementations share the Vorbis header format and public header-generation API, but their setup-generation algorithms and tuning data differ.

Consequently, the same numeric quality value does not guarantee the same internal setup; the same sample rate and channel count do not guarantee identical setup parameters; valid headers generated by the two encoders need not be byte-identical; and a header generated by the newer encoder describes the newer encoder's setup, not the setup used for an older RC3 audio payload.

A byte-for-byte header mismatch is not by itself a Vorbis format incompatibility. It becomes a Mode 3 compatibility problem when the decoder reconstructs a setup that does not match the setup used to encode the payload.

## Header packet generation versus Ogg page serialization

The distinction between codec packets and Ogg pages matters to the ACM implementation:

- `vorbis_analysis_headerout()` creates the three Vorbis header **packets** from the initialized encoder state.
- `ogg_stream_packetin()` queues those packets in an Ogg logical stream.
- `ogg_stream_flush()` emits Ogg **pages** containing queued packets. It is a container/framing operation; it does not decide the Vorbis setup.

In `oggFormatMakeupExtraByte()`, the fallback path creates a `COggVorbisEncode` instance. Its `Create()` method performs the encoder setup and queues the header packets. The fallback then repeatedly calls `ogg_stream_flush()` and copies the resulting Ogg page bytes into the `WAVEFORMATEX` extra data.

Thus the fallback is not a separate header-generation algorithm: it reuses the active libVorbis encoder setup path and serializes its header pages into the ACM format metadata.

## Mode 3: why the setup must be reproducible

Mode 3 does **not** omit the in-band header pages from the compressed payload. The original encoder still writes the BOS page and three Vorbis headers at the start of the Ogg stream. The Mode 3 WAVEFORMATEX extra contains only version fields; at decode time, `COggVorbisDecode::PrepareHeader()` converts the Mode 3 format to the corresponding Mode 2/2+ profile, calls `oggFormatMakeupExtraByte()`, and feeds the reconstructed setup through the ordinary Vorbis header parser for out-of-band initialization and seek. The decoder then skips the duplicate in-band header packets when they are encountered in the stream.

In the normal original ACM project configurations, `_HAVE_DUMPEDFORMATDETAILS` is enabled. In that build, `oggFormatMakeupExtraByte()` searches `dump.inl` for the matching format profile and copies the saved format details. If the define is absent, it uses the fallback described above and generates headers with the libVorbis code linked into that build.

The checked-in dump is a snapshot of the old driver's generated per-profile format metadata. It is not a normative Vorbis table and is not intrinsically required by the Vorbis specification. It provides deterministic compatibility with the legacy profile-to-setup mapping.

### What the version fields do not establish

The Mode 3 WAVE metadata contains `dwVorbisACMVersion` and `dwLibVorbisVersion`. In the inspected reconstruction path these fields are initialized and, in the dump-copy path, compared by debug assertions. The path does not dispatch to a historical libVorbis implementation based on those values.

A version number stored in the format is not, by itself, a mechanism for restoring an old encoder's setup algorithm or tuning tables. Any claim that these fields select or load a historical implementation would require a separate code path; none was identified in the inspected `oggFormatMakeupExtraByte()` implementation.

## Empirical evidence already collected

### Original ACM encode/decode behavior

The preserved historical binary `legacy/vorbis.acm` was exercised without installation in [run 52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990). All six tags emitted in-band BOS/header pages and complete streams ending at granule 529,200. Mode 2/2+ extra data held two header pages; Mode 1/1+ and Mode 3/3+ extra data held only the eight-byte version fields. The historical binary matched the source-built baseline on the tested layout and small-chunk decode observations. The opt-in `OVCM_ACM_EOF_DRAIN` variant restored all frames for all six tags across eight buffer pairs. The source-level cause is that the baseline encoder's Mode 1/2/3 flags are selected from the PCM source WAVE tag instead of the destination Vorbis tag, leaving the Mode 2/3 in-band suppression branch inactive. A destination-tag control variant reached that branch and decoded correctly, but was rejected as a compatibility behavior change because the historical binary retains in-band headers.

The current product encoder retains the in-band headers for all six modes. Product MFT/CLI tests [run 52733938840](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938840) passed 8/8; the product/experiment Linux FFmpeg runtime matrix [run 52734633482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633482) passed against FFmpeg 9.1's native decoder.

### RC3 dump regeneration

The dedicated Windows x86 workflow rebuilt and ran the preserved RC3 generator. The generated Mode 2 and Mode 2+ profile details were compared with the checked-in `dump.inl`:

- Mode 2 (`0x6750`): 88/88 exact matches.
- Mode 2+ (`0x6770`): 88/88 exact matches.
- Total: 176/176 exact matches; no mismatches.

The comparison covered the Ogg header-page bytes and the complete WAVEFORMATEX fields. The workflow did not overwrite the checked-in dump. See [workflow run 52475890582](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52475890582).

This establishes that the existing RC3 generator path can reproduce the checked-in snapshots exactly in the tested environment. It does not establish that a modern upstream libVorbis build can reproduce them.

### Modern upstream comparison

A previous investigation reported no exact header-byte matches across the 88 profiles when using the modern `upstream/libvorbis` source. This is consistent with the different setup-generation architecture described above. Treat that as prior comparison evidence, not as a new run performed while writing this note.

No conclusion about relative audio quality follows from header size or byte differences. A quality comparison requires encoding the same PCM corpus with controlled settings and comparing output quality at comparable bitrate (or comparing bitrate at comparable quality).

## Current implementation boundary: product versus experiment

The Mode 3 implementation has three distinct table paths; do not conflate them:

- **Current RC3-based products (`mf-transform/`, `directshow/`, and the standalone FFmpeg bridge):** all six encoders retain the original in-band BOS/header pages. Mode 2/2+ also writes duplicate header pages to WAVEFORMATEX extra data. Mode 3/3+ reconstructs out-of-band setup from the fixed RC3-derived table by default. The actual CMake option is `OVCM_MODE3_USE_DYNAMIC_HEADERS`, which defaults to `OFF`; setting it to `ON` opts into setup generation by the linked RC3 encoder for comparison. The table is generated at configure time from the preserved `src/vorbisacm/dump.inl` by `mf-transform/cmake/mode3_fixed_headers.cmake` and `experiments/mf-transform/tools/generate_mode3_header_table.py`. DirectShow includes the same table-generation module; the FFmpeg bridge receives the same compile-time selection.
- **Isolated experiments (`experiments/`):** independently generate and test the preserved 88 Mode 2 and 88 Mode 2+ table entries. The experiment compares the fixed entries with RC3-generated headers and decoded PCM, without making the experiment build output a runtime dependency of root products.
- **Upstream successor (`upstream/`):** maintains a separate current-libvorbis-generated table as its default generation and a separately selectable RC3 compatibility table. It is intended to replace the current RC3 products after qualification; compatibility findings and applicable fixes must be propagated to both tracks.

The root product's `mode3_product_profile_compare` test checks fixed-table entries against the preserved original ACM dump and compares fixed and dynamic RC3 header bytes and decoded PCM across all 176 Mode 3/3+ profiles. The configured-default decode probes separately exercise Mode 3 and Mode 3+ fixtures. This is stronger than a table-only check, but it remains bounded to the tested profiles, deterministic PCM and fixtures; it is not a universal stream-compatibility proof.

**Important implementation limit:** the current RC3 product still assumes the legacy RC3 generation for Mode 3/3+ files. The agreed generation-identifier contract and automatic decode-time classification by identifier plus file data are not yet implemented end-to-end. The eight-byte version fields in legacy WAVEFORMATEX extra data are not a generation selector. Do not claim that the current product can distinguish RC3, current-upstream, and future table generations automatically.

The fixed RC3 table is therefore a real normal-path product dependency today, not merely an experiment reference. Its 176-profile coverage supports compatibility with the preserved RC3/Vorbis.acm 0.0.3.6 profile setup mapping tested here. It does not establish compatibility with arbitrary future setup generations; upstream must retain an explicit RC3 compatibility route while its own generation is selected and identified separately.

## Source files to monitor for changes to the Setup Header conclusion

The following scope identifies upstream source changes that could alter the conclusion about whether the current upstream encoder can construct the same setup as RC3 without using RC3 source or fixed RC3 tables. This is a dependency-based watch list, not an assertion that every listed change necessarily changes emitted bytes.

### Tier 1 — setup selection and construction (highest priority)

- `upstream/libvorbis/lib/vorbisenc.c`
  - `setup_list[]` and `get_setup_template()`: template availability and selection by channel count, sample rate, coupling, and quality.
  - `vorbis_encode_setup_vbr()` and `vorbis_encode_setup_init()`: quality mapping and construction of the finalized setup.
  - Floor, Residue, Mapping, and Mode setup helpers, including `vorbis_encode_floor_setup()`, `vorbis_encode_residue_setup()`, and `vorbis_encode_map_n_res_setup()`.
  - `_mode_template` and related setup initialization.
- `upstream/libvorbis/lib/modes/setup_*.h`
  - Monitor the complete template family, not only `setup_44.h`: `setup_44u.h`, `setup_44p51.h`, `setup_32.h`, `setup_22.h`, `setup_16.h`, `setup_11.h`, `setup_8.h`, `setup_X.h`, and any added or renamed setup headers.
  - These files define which rate/channel/quality regions and setup profiles are available.

### Tier 2 — Floor, Residue, and codebook data

- `upstream/libvorbis/lib/modes/floor_all.h`
- `upstream/libvorbis/lib/modes/residue_*.h` (including rate/channel variants such as `residue_44.h`, `residue_44u.h`, and `residue_44p51.h`)
- `upstream/libvorbis/lib/books/floor/floor_books.h`
- `upstream/libvorbis/lib/books/coupled/res_books_stereo.h`
- `upstream/libvorbis/lib/books/uncoupled/res_books_uncoupled.h`
- `upstream/libvorbis/lib/books/coupled/res_books_51.h`

Changes here can add, remove, or alter the Floor/Residue configurations and codebooks that the setup builder can select. They are central to testing whether the RC3 setup space is represented in current upstream data.

### Tier 3 — Setup Header serialization

- `upstream/libvorbis/lib/info.c` — especially `_vorbis_pack_books()`.
- `upstream/libvorbis/lib/codebook.c` — especially `vorbis_staticbook_pack()`.
- `upstream/libvorbis/lib/floor1.c` — especially `floor1_pack()`.
- `upstream/libvorbis/lib/res0.c` — Residue packing.
- `upstream/libvorbis/lib/mapping0.c` — Mapping packing.
- `upstream/libvorbis/lib/registry.c` — backend pack-function registration.

These files serialize the already-constructed setup. A change can alter Setup Header bytes even if the selected setup parameters remain unchanged.

### Lower-priority files outside the direct Setup Header decision

The current Setup Header serialization path does not directly pack the psychoacoustic analysis implementation or transform implementation. Therefore, files such as `modes/psych_*.h`, `psy.c`, `analysis.c`, `block.c`, and `mdct.c` are not primary watch targets for the narrow question of whether the same setup can be constructed and serialized. They can still affect encoded audio behavior and output packets. Treat them as a separate audio-behavior compatibility scope, not as irrelevant to overall encoder compatibility.

Likewise, libogg page generation affects container framing, not the Vorbis Setup Header's codec configuration. Reassess these exclusions if changes to `vorbisenc.c`, `info.c`, or backend registration make them part of setup construction or serialization.

### Monitoring priority

For a compact automated change detector, start with:

1. `upstream/libvorbis/lib/vorbisenc.c`
2. `upstream/libvorbis/lib/modes/setup_*.h`
3. `upstream/libvorbis/lib/modes/floor_all.h`
4. `upstream/libvorbis/lib/modes/residue_*.h`

Then include the codebook files and serialization/backend files above for complete coverage. A changed file is a reason to rerun the relevant comparison, not proof that the compatibility conclusion has changed.

### Current limitations of the evidence

The RC3 Floor data previously inspected includes short-floor configurations with 128-point variants using 7, 9, and 19 posts, and a 1024-point long-floor variant using 31 posts. The inspected current-upstream `floor_all.h` showed a different set of configurations (including 128-point variants with 7, 11, and 17 posts and 1024/2048-point variants with 27 posts). This is evidence of a concrete difference in the inspected files, but it is not yet an exhaustive proof that equivalent RC3 data does not occur anywhere else in the current-upstream source tree.

The current-upstream template family has not yet been exhaustively tested to determine whether all 88 RC3 profile setups can be reproduced. That remains an empirical question. The watch list above defines which source changes should trigger a renewed assessment; it does not resolve the template-containment question.

## Source references

- [RC3 encoder setup and header initialization](../../src/libvorbis/lib/vorbisenc.c)
- [Current upstream encoder setup](../../upstream/libvorbis/lib/vorbisenc.c)
- [ACM encoder profile selection and header packets](../../src/vorbisacm/encode.cpp)
- [Mode 3 header reconstruction](../../src/vorbisacm/decode.cpp)
- [WAVE extra-data construction and dump fallback](../../src/vorbisacm/codec.cpp)
- [Legacy ACM format and mode behavior](LEGACY-ACM-CODEC-FORMAT.md)


## Issue #38 migration-validation outcome — 2026-12-30

The isolated upstream workspace now contains ordinary tracked source trees for
libogg `xiph/ogg` main at
`06a5e0262cdc28aa4ae6797627a783b5010440f0` and libvorbis `xiph/vorbis`
main at `1b75110b5a2754ba1931d82dd83cb822b266a21d`. The original import
was checked by relative path and Git blob SHA (125/125 libogg files and
421/421 libvorbis files); the later local Issue #46 safety patch in
`upstream/libvorbis/lib/psy.c` is an intentional divergence from that
upstream snapshot.

The OVCM adapter validation against the vendored workspace completed:
- Upstream compatibility workflow
  [52451598138](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598138):
  core CTest 8/8, DirectShow graph 49/49, DirectShow A/V sync 12/12.
- Coordinated product workflow
  [52451598141](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598141):
  MFT/CLI 8/8, DirectShow 63/63, FFmpeg bridge 3/3, and independent PCM
  fidelity passed for all six legacy WAVE tags in packaged MFT and FFmpeg
  decoders. All cases produced 529,200 frames; MFT RMSE 0.816117 and FFmpeg
  RMSE 0.816134, with max absolute error 1 in both.

This validates the tested adapter and fixture matrix. It does **not** prove
that every RC3 setup can be reproduced byte-for-byte by the upstream encoder,
nor that unmodified standalone players can directly demux OVCM WAVE files.
The product keeps its RC3 production baseline separate; the upstream
workspace remains an isolated compatibility and migration-test environment.

## Legacy ACM profile lookup is the compatibility contract

The historical ACM does not identify a Mode 3 setup from a modern extension. In `src/vorbisacm/decode.cpp`, the Mode 3 path copies the ordinary WAVEFORMATEX fields, changes the format tag to Mode 2/2+, invokes `oggFormatMakeupExtraByte()`, then seeds the Ogg sync state from the generated extra bytes. The preserved decoder does not inspect `OVM3`.

The source's `oggFormatToIndex()` scans the 88-entry table in declaration order, filters exact sample rate/channel/bit-depth, and chooses the minimum absolute difference from `nAvgBytesPerSec`. Exact match terminates immediately; equal-distance ties retain the first entry. The selected `flQuality` is passed to VBR initialization. It is not an ABR target.

This rule is normative for legacy compatibility. A new implementation may use a sidecar or extension internally, but it must still preserve or reconstruct the ordinary legacy selector expected by the old ACM when writing legacy-compatible WAVE. Do not normalize `nAvgBytesPerSec` to compressed-payload duration unless the container contract explicitly carries a separate selector and the old consumer is not expected to read that file. The old ACM does not understand the OVM3 private extension.

See [LEGACY-ACM-COMPATIBILITY-MATRIX.md](LEGACY-ACM-COMPATIBILITY-MATRIX.md) for the immutable binary identity, Repair assessment and four-product acceptance gates.
