# Shared canonical test data

This directory is the authoritative, toolchain-independent input corpus for FFmpeg, Media Foundation/CLI, and DirectShow tests. Every component consumes the same committed fixtures; ordinary CI must not synthesize replacement inputs.

## Layout

- `wav/input.wav`: deterministic 12-second stereo signed PCM16 / 44.1 kHz encode source with distinct left/right tones.
- `wav/ovcm-674f.wav` through `wav/ovcm-6771.wav`: six compressed RIFF/WAVE decoder fixtures for tags 674f, 6750, 6751, 676f, 6770, and 6771.
- `avi/ovcm-674f.avi` through `avi/ovcm-6771.avi`: six AVI fixtures, each containing the same changing video track and one supported OVCM audio tag.
- `manifest.json`: media properties, frame/page counts, shared video digest, and SHA-256 values keyed by corpus-relative path.
- `tools/`: deterministic PCM generation and corpus/output validators.

The WAV and AVI files are separated by container type to make fixture ownership and path use explicit. These are synthetic test inputs, not release-package contents.

## Test coverage and validation

The PCM source is the encoder input for FFmpeg and MFT/CLI. The six compressed WAVs test RIFF/WAVE demuxing and decoding independently of AVI. The six AVIs test AVI demuxing, video/audio coexistence, indexes, seeking, and DirectShow graph behavior.

The corpus validator checks exact manifest membership and SHA-256, RIFF/WAVE and RIFF/AVI chunk boundaries and declared lengths, WAV format/tag/payload signatures, AVI stream structure and indexes, and every Ogg page boundary, CRC, stream serial, sequence number, granule progression, BOS/EOS flag consistency, and multiplexed logical-stream handling. Legacy payloads may intentionally end without an EOS marker; page truncation and CRC errors still fail validation. AVI audio pages are reassembled across media chunks before Ogg validation, with all Mode-1 Vorbis header pages retained as indexed audio chunks. AVI stream byte-clock metadata (`dwLength` is the total indexed audio payload bytes and `dwScale`/`dwRate` define the byte cadence) is kept separate from the original WAVEFORMATEX average byte rate so Mode-3 header reconstruction uses the encoder's original configuration. Both FFmpeg Linux and Windows workflows run this integrity gate before codec runtime tests. It validates input fixtures only. Component-generated PCM output is checked separately by `tools/validate_pcm_output.py`, which currently verifies PCM16 stereo/44.1 kHz, duration, and non-silence; it does not establish decoded-audio fidelity. An independent reference-quality gate remains outstanding. Lossy Vorbis output is not expected to match source PCM byte-for-byte.

The former single-file `OVCM.AVI` fixture is not part of the canonical corpus. All current tests should use the six tagged files under `avi/`; references to the old fixture should be treated as historical only.

## Regenerating the corpus

Only use the explicit maintenance operation when intentionally replacing canonical inputs:

1. Generate PCM: `python test-data/tools/generate_test_data.py test-data/wav/input.wav`.
2. Generate the video-only source AVI: `python directshow/tests/make_moving_video_avi.py moving-video.avi`.
3. Use the pinned FFmpeg 9.1 authoring build to create six compressed WAVs in `test-data/wav/`.
4. Create six video+audio AVIs in `test-data/avi/`. After each AVI encode, run `python directshow/tests/avi_blockalign_experiment.py test-data/avi/ovcm-<tag>.avi`; this prepares the AVI byte clock and accounts for redundant Mode-1 setup chunks.
5. Run `python test-data/tools/validate_test_data.py test-data --write-manifest`, then run it again without `--write-manifest`.
6. Run the FFmpeg, MF/CLI, and DirectShow consumers against the committed files. Review changed tags, durations, frame counts, and checksums before committing the corpus.

The supported maintenance path is the release workflow's `workflow_dispatch` input `refresh_test_data=true` (or a development-branch commit whose subject contains `[refresh-test-data]`). It builds pinned FFmpeg as an authoring tool, generates both fixture groups, validates them, writes the manifest, commits the complete corpus, and starts a fresh consumer-validation run.

## Validation boundaries

Run `python test-data/tools/validate_test_data.py test-data` when `test-data/**` changes or during explicit refresh. Ordinary component tests consume immutable committed inputs and validate their own outputs separately. Never modify checked-in fixtures during ordinary tests or delete a previous corpus until its replacement passes validation.


### AVI header and byte-clock invariants

Mode 1 (674f/676f) identification, comment, and setup pages must stay in the indexed `##wb` audio stream; moving them to `JUNK` makes the legacy ACM decoder unable to initialize. For the two 674f header pages, the `idx1` entries use `AVIIF_NO_TIME` (`0x100`): the splitter delivers the pages to the decoder but assigns them zero duration. Mode 3 (6751/6771) rebuilds Vorbis setup headers from `WAVEFORMATEX.nAvgBytesPerSec`, so that field must retain the canonical compressed-WAV codec configuration. The AVI `strh.dwLength` counts indexed audio payload bytes and `dwScale`/`dwRate` define their byte cadence; these must not overwrite the codec's average byte rate. The repair utility `tools/repair_avi_corpus.py` applies these invariants to the committed corpus; the authoring utility `directshow/tests/avi_blockalign_experiment.py` preserves them for future regeneration.

The AVI byte clock is validated independently from the WAVEFORMATEX codec byte rate: `strh.dwLength` must equal the indexed timed audio payload-byte total (excluding the two 674f no-time headers), and `dwScale`/`dwRate` must produce the AVI duration. The committed AVI fixtures are validated against this rule.


The FFmpeg runtime gate performs a full decode, checks PCM duration/non-silence, and compares each AVI decode against its corresponding compressed-WAV decode. Random-access, segment-stop, and A/V synchronization behavior is exercised by the DirectShow graph matrix for all six AVI fixtures; FFmpeg's AVI demuxer is not used as the authority for VBR AVI seeking.

The canonical corpus now retains all Mode-1 Ogg header pages in indexed audio chunks, preserves the source WAVEFORMATEX average byte rate for Mode 3, and stores the AVI stream's VBR byte clock separately (`dwLength` equals timed audio payload bytes (excluding `AVIIF_NO_TIME` headers); `dwScale`/`dwRate` describe bytes per second). The structural validator enforces all three conditions.

The 674f fixture's two in-band Vorbis header pages are indexed with `AVIIF_NO_TIME` (`0x100`). They are delivered to the decoder but excluded from the VBR byte-clock duration, so they do not delay PCM start or shorten segment-stop playback. The corpus validator checks their index flags and verifies every `idx1` offset/size against the actual `movi` chunks.
