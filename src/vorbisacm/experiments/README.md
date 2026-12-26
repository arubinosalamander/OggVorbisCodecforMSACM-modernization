# Original ACM seek variants (experimental)

This directory contains an opt-in experiment for the preserved legacy ACM source. It is not a supported product, is not part of release CI, and must never overwrite or install `legacy/vorbis.acm`.

## The two builds

- **Baseline**: the original source behavior. `ACM_STREAMCONVERTF_START` is ignored, matching the current historical implementation.
- **Stream-start variant**: defines `OVCM_ACM_ENABLE_STREAM_START_RESET`. On a conversion call carrying `ACM_STREAMCONVERTF_START`, the decoder calls `Create()` again to clear Ogg/Vorbis state and re-enter the header preparation phase.

Build both without installation or registration:

```powershell
.\src\vorbisacm\experiments\build_seek_variants.ps1
```

The script uses the legacy project defaults (VS v140 toolset and Windows 8.1 SDK). A manual-only GitHub Actions workflow (`acm-seek-experiment.yml`) can build and upload both variants without installation. Override the defaults when building with a newer installed toolchain:

```powershell
.\src\vorbisacm\experiments\build_seek_variants.ps1 -PlatformToolset v143 -WindowsTargetPlatformVersion 10.0.22621.0
```

Outputs are copied to `experiments/artifacts/baseline/vorbis.acm` and `experiments/artifacts/stream-start/vorbis-startreset.acm`; the artifact directory is ignored by Git. The project file's `OVCM_ACM_EXPERIMENT=true` property disables its historical post-build driver installation step.

## Why this is not an ACMDM_STREAM_RESET variant

`ACMDM_STREAM_RESET` is the driver message used for asynchronous ACM stream reset. The preserved driver rejects `ACM_STREAMOPENF_ASYNC`, and Microsoft documents that `acmStreamReset` performs no action on synchronous streams. A handler-only change would therefore not exercise the normal synchronous path.

For synchronous conversion, the relevant flag is `ACM_STREAMCONVERTF_START`, which signals the beginning of a conversion sequence and requires the driver to reinitialize its stream instance data. The original `COggVorbisDecode::ConvertCallback` does not inspect this flag. The opt-in variant tests that missing behavior.

## Test matrix before drawing conclusions

1. Decode each canonical tag sequentially with the baseline and variant; compare PCM hashes. The START variant should match baseline output when START is sent at the initial stream position.
2. Decode to EOS, rewind the source to byte zero, and start a new conversion sequence with `ACM_STREAMCONVERTF_START`. Compare the replayed PCM with the original sequential PCM. This isolates decoder-state reset.
3. Reproduce the affected player's exact seek sequence and log file byte offset, `ACM_STREAMCONVERTF_START`, `ACM_STREAMCONVERTF_END`, source/destination buffer lengths, and consumed/produced byte counts.
4. Repeat with the canonical non-plus VBR WAV headers and with temporary duration-normalized copies. The original 56,250-byte/s nominal field makes the WAVE Parser estimate only about three seconds for tags 674f/6750/6751; a decoder reset cannot fix an incorrect source byte offset.
5. For nonzero random seeks, test Mode 1 separately from Modes 2/3. Mode 1 carries headers in-band; Modes 2/3 carry setup in WAVE format metadata. `ACM_STREAMCONVERTF_START` resets decoder state but does not synthesize missing headers or provide Vorbis overlap preroll for an arbitrary page boundary.

Do not claim arbitrary-time seeking is fixed solely because the START variant can replay from byte zero. Do not implement asynchronous ACM support or `ACMDM_STREAM_RESET` as part of this experiment without a separate design and buffer-lifecycle test.