# Shared canonical test data

This directory is the authoritative, toolchain-independent input corpus for FFmpeg, Media Foundation/CLI, and DirectShow tests. Every component consumes the same committed fixtures; ordinary CI must not synthesize replacement inputs.

## Layout

- `wav/input.wav`: deterministic 12-second stereo signed PCM16 / 44.1 kHz encode source with distinct left/right tones.
- `wav/ovcm-674f.wav` through `wav/ovcm-6771.wav`: six compressed RIFF/WAVE decoder fixtures for tags 674f, 6750, 6751, 676f, 6770, and 6771.
- `avi/ovcm-674f.avi` through `avi/ovcm-6771.avi`: six AVI fixtures, each containing the same changing video track and one OVCM audio tag. The historical `674f` fixture begins at Ogg page sequence 2 without its in-band BOS/header pages, so it is intentionally rejected by the legacy-compatible Mode 1 decoder; the other five AVI fixtures contain usable setup.
- `manifest.json`: media properties, frame/page counts, shared video digest, and SHA-256 values keyed by corpus-relative path.
- `tools/`: deterministic PCM generation and corpus/output validators.

The WAV and AVI files are separated by container type to make fixture ownership and path use explicit. These are synthetic test inputs, not release-package contents.

**Oracle provenance status:** the intended canonical authoring path is the immutable `legacy/vorbis.acm` binary (Git blob SHA `b3cbe91134df92b67f1201000778f98724c098a9`), loaded only by the process-local `acm_encoder_probe`. The probe is not the codec oracle; it only invokes ACM Manager against that exact binary and writes the RIFF wrapper. The PCM source selects ACM format index 32 (44.1-kHz stereo, quality 1.0, nominal `nAvgBytesPerSec=56,250`). The AVI muxer must stream-copy the compressed audio. The currently committed schema-2 manifest predates this provenance contract; do not claim the present fixture bytes are legacy-ACM-authored until the schema-3 refresh has completed and `manifest.json` contains the provenance block. The new validator records binary/probe Git blob identities, PCM SHA-256, selected profile, average byte rate, WAVE extra-data digest, fact sample count, Ogg page/logical-stream inventory, EOS granules, and every fixture SHA-256.

## Test coverage and validation

The PCM source is the input to the immutable legacy ACM encoder during corpus authoring and to modern FFmpeg/MFT/CLI encoder tests. Once schema-3 refresh is complete, the six compressed WAVs are ACM-authored fixtures and test RIFF/WAVE demuxing and decoding independently of AVI. Before that refresh, their existing schema-2 hashes are historical and are not accepted as proof of legacy provenance. The six AVIs test AVI demuxing, video/audio coexistence, indexes, and DirectShow graph behavior. DirectShow's WAVE Parser seek matrix uses temporary duration-normalized copies of the compressed WAVs; the original canonical headers remain unchanged.

The corpus validator checks exact manifest membership and SHA-256, RIFF/WAVE and RIFF/AVI chunk boundaries and declared lengths, WAV format/tag/payload signatures, AVI stream structure and indexes, and every Ogg page boundary, CRC, stream serial, sequence number, granule progression, BOS/EOS flag consistency, and multiplexed logical-stream handling. Legacy payloads may intentionally end without an EOS marker; page truncation and CRC errors still fail validation. AVI audio pages are reassembled across media chunks before Ogg validation. For the canonical Mode-1 0x674f fixture, two duplicate header pages remain in the movi list as unindexed JUNK chunks; the remaining audio pages are indexed. The validator checks the complete logical Ogg byte stream across both chunk classes. AVI stream byte-clock metadata (`dwLength` is the total indexed audio payload bytes and `dwScale`/`dwRate` define the byte cadence) is kept separate from the original WAVEFORMATEX average byte rate so Mode-3 header reconstruction uses the encoder's original configuration. Both FFmpeg Linux and Windows workflows run this integrity gate before codec runtime tests. It validates input fixtures only. Component-generated PCM output is checked separately by `tools/validate_pcm_output.py`, which currently verifies PCM16 stereo/44.1 kHz, duration, and non-silence; it does not establish decoded-audio fidelity. An independent reference-quality gate remains outstanding. Lossy Vorbis output is not expected to match source PCM byte-for-byte.

The former single-file `OVCM.AVI` fixture is not part of the canonical corpus. All current tests should use the six tagged files under `avi/`; references to the old fixture should be treated as historical only.

### VBR WAVE metadata and time-based seeking

The compressed WAVE fixtures intentionally preserve the legacy codec's nominal `WAVEFORMATEX.nAvgBytesPerSec` value (56,250 bytes/sec for the 44.1 kHz stereo / 450 kb/s profile). For non-pseudo-CBR VBR tags 674f/6750/6751, the actual data chunks are only about 166–169 kB and the `fact` chunk reports 529,200 samples (12 seconds). Dividing the data size by the nominal byte rate makes the Windows WAVE Parser estimate only about 2.95–3.01 seconds. Time-based seeks can therefore map to incorrect byte offsets or be clamped before the true end of the stream. The pseudo-CBR plus variants contain padding and their payload byte clock is about 12 seconds at the nominal rate; their legacy `fact` value is 9,792, not 529,200, and must not be interpreted as the actual stream duration.

This is a legacy metadata limitation, not a decoder-state reset issue. `ACMDM_STREAM_RESET` cannot correct the WAVE Parser's time-to-byte mapping. Keep the canonical fixtures unchanged to preserve compatibility coverage. DirectShow's WAVE Parser seek diagnostics create temporary copies in the build directory with only `nAvgBytesPerSec` recalculated from the 12-second PCM reference; this isolates decoder seek behavior from the legacy header value. It is not a corpus repair and must not be packaged or committed as a replacement fixture.
### Experimental tone-content check

`python test-data/tools/check_tone_fidelity.py decoded.wav` checks the expected left-channel 440/997 Hz and right-channel 523.25/1201 Hz content in several one-second windows. It also measures cross-channel tone energy. This phase-independent check is intended to detect channel swaps, gross corruption, and wrong content in the deterministic fixture, not to establish perceptual quality or sample-accurate alignment. The existing PCM format/duration/non-silence validator remains necessary.

The thresholds remain provisional. Real FFmpeg-decoded output from all six tags passed the check across eight one-second windows: minimum expected-tone fraction was 0.999739 and maximum cross-channel fraction was below 0.0000067 (thresholds are 0.75 and 0.15). A real channel-swap negative control and silence control are rejected by `test_tone_fidelity_real.py`; the FFmpeg runtime workflow passed this calibration as experimental and non-gating in [run 51929968111](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51929968111). The source generator defines the expected frequencies, and the FFmpeg output is not an independent codec reference. Obtain reference PCM from a separate decoder and calibrate against additional damaged-output controls before considering a release gate.

## Decode fidelity diagnostics

The Linux FFmpeg runtime workflow runs two non-gating diagnostics on full sequential decodes:

- `check_tone_fidelity.py` checks the known left/right tone content and cross-channel leakage.
- `compare_pcm_fidelity.py` accepts mono or stereo PCM16 WAVE inputs and reports MAE, RMSE, correlation, RMS levels, and frame-count differences. The shared canonical source is stereo; the original ACM all-profile experiment generates separate mono/stereo profile fixtures.
- `test_tone_fidelity_real.py` checks all six real FFmpeg-decoded outputs and verifies that channel-swapped and silent negative controls fail the experimental thresholds.
- `compare_independent_ogg_reference.py` reconstructs the Ogg logical stream for each of the six OVCM tags and compares its native FFmpeg Vorbis decode with the corresponding OVCM integration output. Mode 1 uses in-band headers; Mode 2 uses the Ogg header pages carried in WAVEFORMATEX extra bytes; Mode 3 uses the matching Mode 2 format's generated header pages. The script filters the auxiliary padding logical stream and decodes the primary serial-0 stream with FFmpeg's native `vorbis` decoder, not the OVCM bridge.

The independent reference comparison passed all six tags in [FFmpeg runtime run 51933457512](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51933457512): 529,200 frames per tag, MAE 0.666058, RMSE 0.816124, maximum absolute difference 1 LSB, and correlation 0.999999996527. This comparison is now a required FFmpeg runtime CI check. It has passed with both system FFmpeg 7.1.5 and the pinned FFmpeg 9.1 native decoder. The separate tone-content calibration remains non-gating.

These reports do not replace independent listening tests and are not release gates. DirectShow's duration-normalized WAVE copies are only parser/seek-mechanics fixtures: changing `nAvgBytesPerSec` can also change decoder behavior (observed for 674f and 6751). Do not use those copies for audio-fidelity conclusions; unchanged canonical WAVs are separately decoded and compared with the source PCM. The ACM experiment uses `raw_pcm16_to_wav.py` to wrap raw DriverProc output before running the same PCM comparison. Keep these diagnostics separate from random-access seek correctness.

## Regenerating the corpus

Only use the explicit maintenance operation when intentionally replacing canonical inputs:

1. Generate PCM: `python test-data/tools/generate_test_data.py test-data/wav/input.wav`.
2. Generate the video-only source AVI: `python directshow/tests/make_moving_video_avi.py moving-video.avi`.
3. Build only the process-local `acm_encoder_probe` (do not build `src/vorbisacm`), then use the immutable `legacy/vorbis.acm` binary to encode each tag from `wav/input.wav`. For the canonical 44.1 kHz stereo Q=1.0 profile, use ACM format index 32. Require the probe's mode-layout, EOS, and final-granule checks to pass for all six tags.
4. Create six video+audio AVIs in `test-data/avi/` by stream-copy muxing each ACM-generated compressed WAV with the video-only source. Do not re-encode the audio. After each mux, run `python directshow/tests/avi_blockalign_experiment.py test-data/avi/ovcm-<tag>.avi` to prepare only the AVI byte clock and account for redundant Mode-1 setup chunks.
5. Run `python test-data/tools/validate_test_data.py test-data --write-manifest`, then run it again without `--write-manifest`.
6. Run the FFmpeg, MF/CLI, and DirectShow consumers against the committed files. Review changed tags, durations, frame counts, and checksums before accepting the corpus.

The supported maintenance path is `.github/workflows/product-release.yml` on `development`. Dispatch it with `refresh_test_data=true`, or update `test-data/legacy-acm-refresh.trigger` to request the same refresh through the push path. The workflow builds the probe only, uses the exact committed `legacy/vorbis.acm`, generates all six compressed WAVs, stream-copy muxes their audio into the AVI fixtures, validates them, writes the manifest, commits the corpus, and starts consumer validation. It must never rebuild, install, register globally, or modify the historical ACM driver.

## Validation boundaries

Run `python test-data/tools/validate_test_data.py test-data` when `test-data/**` changes or during explicit refresh. Ordinary component tests consume immutable committed inputs and validate their own outputs separately. Never modify checked-in fixtures during ordinary tests or delete a previous corpus until its replacement passes validation.


### AVI header and byte-clock invariants

Mode 1 (674f/676f) identification, comment, and setup pages must arrive in-band before audio packets. The decoder does not reconstruct Mode 1 setup from WAVEFORMATEX. In the canonical 674f AVI, the first two Ogg header pages are concatenated inside one unindexed `JUNK` chunk, so the AVI Splitter does not deliver them; the first indexed audio page is sequence 2. The derived-fixture utility `test-data/tools/restore_mode1_avi_headers.py` creates a separate test AVI by validating and indexing those exact BOS/header pages without changing the canonical corpus. Mode 3 (6751/6771) rebuilds Vorbis setup headers from `WAVEFORMATEX.nAvgBytesPerSec`, so that field must retain the canonical compressed-WAV codec configuration. The AVI `strh.dwLength` counts indexed audio payload bytes and `dwScale`/`dwRate` define their byte cadence; these must not overwrite the codec's average byte rate. The repair utility `tools/repair_avi_corpus.py` applies these invariants to the committed corpus; the authoring utility `directshow/tests/avi_blockalign_experiment.py` preserves them for future regeneration.

The AVI byte clock is validated independently from the WAVEFORMATEX codec byte rate: `strh.dwLength` must equal the indexed audio payload-byte total, and `dwScale`/`dwRate` must produce the AVI duration. The committed AVI fixtures are validated against this rule.


The FFmpeg runtime gate performs a full decode, checks PCM duration/non-silence, and compares each AVI decode against its corresponding compressed-WAV decode. Random-access, segment-stop, and A/V synchronization behavior is exercised by the DirectShow graph matrix for all six AVI fixtures. WAVE Parser random-access is separately checked against temporary duration-normalized WAV copies. FFmpeg's AVI demuxer is not used as the authority for VBR AVI seeking.

The canonical corpus retains the full Mode-1 logical Ogg stream in the movi list, with the two duplicate 0x674f header pages stored as unindexed JUNK chunks; the actual audio pages are indexed. It preserves the source WAVEFORMATEX average byte rate for Mode 3 and stores the AVI stream's VBR byte clock separately (`dwLength` equals the indexed audio payload-byte total; `dwScale`/`dwRate` describe bytes per second). The structural validator enforces these corpus-specific invariants. A freshly encoded AVI produced directly by FFmpeg may use a packet/sample timebase and keep all header pages indexed; the FFmpeg package header checker accepts that valid encoder-output layout. Do not confuse the encoder-output check with canonical corpus preparation.

The 674f fixture's two duplicate Vorbis header pages remain in the `movi` list as unindexed `JUNK` chunks. The validator checks their Ogg signatures and verifies every indexed `idx1` offset/size against the actual audio `movi` chunks.
