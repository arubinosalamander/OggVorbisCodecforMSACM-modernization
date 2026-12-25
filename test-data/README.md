# Shared canonical test data

This directory is the authoritative, toolchain-independent input corpus for
FFmpeg, Media Foundation/CLI, and DirectShow tests. A single canonical set is checked in and reused by every component. All three components use
the same committed files; ordinary CI must not synthesize replacement inputs. The six AVI variants deliberately share identical video and source-audio timing so container and codec differences can be isolated.

## Corpus

- `input.wav`: deterministic 12-second, stereo, signed PCM16, 44.1 kHz source
  with distinct left/right tones. The MFT host test consumes a fixed slice;
  the CLI and FFmpeg matrices use the full recording.
- `ovcm-674f.avi`, `ovcm-6750.avi`, `ovcm-6751.avi`,
  `ovcm-676f.avi`, `ovcm-6770.avi`, `ovcm-6771.avi`: six AVIs containing
  the same changing video track and one of the six supported OVCM audio tags. The validator requires identical video payloads, audio format, and aligned duration across all six files.
- `manifest.json`: media properties, audio-page/video-frame counts, a shared video-frame digest proving all six AVIs contain identical moving-picture content, and SHA-256 checksums for every canonical file.

The files are synthetic and contain no third-party voice library or copyrighted
recording. They are test inputs, not release-package contents.

## Normal test execution

Component tests consume the committed WAV/AVI files directly. FFmpeg, MF/CLI,
and DirectShow test outputs are validated separately from the source corpus.
A defect in one component's output therefore cannot silently alter or prevent
the other components from receiving their test inputs.

## Create or replace the corpus

Only run this procedure when intentionally creating/replacing canonical data:

1. Generate the deterministic WAV:
   `python test-data/tools/generate_test_data.py test-data/input.wav`
2. Generate the video-only AVI source:
   `python directshow/tests/make_moving_video_avi.py moving-video.avi`
3. With the repository's pinned FFmpeg 9.1 build, encode the six AVIs using the
   OVCM encoder and tags `674f`, `6750`, `6751`, `676f`, `6770`, `6771`.
   After encoding each AVI, run `python directshow/tests/avi_blockalign_experiment.py test-data/ovcm-<tag>.avi`. This prepares the shared AVI byte clock and handles the two redundant Mode-1 setup chunks in a way that the DirectShow AVI Splitter can time correctly; the same prepared files are then consumed unchanged by FFmpeg and the other tests. The exact PowerShell commands are documented in the generation workflow.
4. Validate media structure and write the manifest:
   `python test-data/tools/validate_test_data.py test-data --write-manifest`
5. Independently read all six AVIs and the WAV through FFmpeg, MF/CLI, and
   DirectShow; review stream tags, duration, frame/page counts, and checksum
   changes.
6. Run the validator again without `--write-manifest` and commit all media
   files and the manifest together.

The supported automated maintenance path is the release workflow's
`workflow_dispatch` input `refresh_test_data=true`. It builds the pinned
FFmpeg tool, regenerates the WAV/AVIs, validates them, updates the manifest,
commits the corpus to `development`, and starts a fresh component-validation
run against the committed data.

## Validation boundaries

The corpus validator (`test-data/tools/validate_test_data.py`) checks only
canonical inputs: RIFF/WAVE format, AVI stream structure, six audio tags,
variable-size AVI headers, duration, audio/video index counts, and SHA-256.
It runs only when `test-data/**` changes or when the maintenance operation is
explicitly invoked.

FFmpeg, MF/CLI, and DirectShow output checks remain in their own component
jobs. Ordinary source-only builds skip the corpus validator. This keeps source
test-data validation independent from validation of files produced by the
components under test.
