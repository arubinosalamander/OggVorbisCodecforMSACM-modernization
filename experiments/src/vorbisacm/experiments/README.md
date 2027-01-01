# Original ACM seek variants (experimental)

This directory contains opt-in experiments for the preserved legacy ACM source and process-local probes. The modified legacy-driver experiments are not supported products and are not built by product CI. The process-local probes (`acm_encoder_probe` and `acm_manager_probe`) are used by the immutable-binary compatibility and Repair-output CI gates; they load the exact root `legacy/vorbis.acm` (Git blob `b3cbe91134df92b67f1201000778f98724c098a9`) without rebuilding, installing, globally registering, or modifying it. No experimental ACM driver is shipped.

## Immutable-binary product compatibility probes

`build_encoder_oracle.ps1` builds only the x86 process-local encoder/decoder probe executables. It verifies the canonical root `legacy/vorbis.acm` Git blob identity before building; it does not build the historical ACM source or driver. The probes use `ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL` and remove the ACM Manager registration before exit.

The product compatibility workflow `.github/workflows/experiments-acm-encoder-oracle.yml` exercises the 88 profile table × six tags, testing immutable ACM output through the modern MFT/CLI decoder and modern MFT/CLI output through the immutable ACM decoder. The Repair CI uses the same probes to generate temporary legacy-authored Mode 1/1+ and Mode 3/3+ inputs, run Repair, and ask the immutable ACM to decode each Mode 2 output. These are product qualification tests of the immutable historical binary; they do not turn the experimental source or probes into products.

## The two builds

- **Baseline**: the original source behavior. `ACM_STREAMCONVERTF_START` is ignored, matching the current historical implementation.
- **Stream-start variant**: defines `OVCM_ACM_ENABLE_STREAM_START_RESET`. On a conversion call carrying `ACM_STREAMCONVERTF_START`, the decoder calls `Create()` again to clear Ogg/Vorbis state and re-enter the header preparation phase.

Build both without installation or registration:

```powershell
.\src\vorbisacm\experiments\build_seek_variants.ps1
```

The script defaults to Visual C++ v143 and Windows SDK 10.0.22621.0, and builds the legacy x86 DLLs plus the separate x86 `acm_seek_probe.exe` and `acm_manager_probe.exe`. The GitHub Actions workflow (`acm-seek-experiment.yml`), which runs on relevant `development` pushes and can also be dispatched manually, builds both variants, then runs the probe against all six canonical compressed-WAVE fixtures without installation or ACM registration. If only the older v140 toolset is installed, override the defaults:

```powershell
.\src\vorbisacm\experiments\build_seek_variants.ps1 -PlatformToolset v140 -WindowsTargetPlatformVersion 8.1
```

Outputs are copied to `experiments/artifacts/baseline/vorbis.acm`, `experiments/artifacts/stream-start/vorbis-startreset.acm`, `experiments/artifacts/acm_seek_probe.exe`, and `experiments/artifacts/acm_manager_probe.exe`; the artifact directory is ignored by Git. The project file's `OVCM_ACM_EXPERIMENT=true` property disables its historical post-build driver installation step.

## Reproducing the original RC3 header dump

The dedicated GitHub Actions workflow `.github/workflows/legacy-vorbis-header-regeneration.yml` has both `workflow_dispatch` and a narrow `push` trigger on `src/vorbisacm/experiments/header-regeneration.trigger`. Because routine work is restricted to `development` and the workflow is not on the default `master` branch, the ChatGPT GitHub connection cannot use the GitHub UI/API workflow-dispatch route. Instead, it can start a run through its existing file-update operation: update the trigger file with a new request token on `development`. That creates a small auditable commit and starts the workflow. In the GitHub UI, the workflow can also be dispatched manually after it is promoted to the default branch. The workflow builds the original x86 `vorbis.exe`, runs its process-local ACM callback without installing a driver, regenerates a temporary `dump.inl`, and compares the Mode 2 (`0x6750`) and Mode 2+ (`0x6770`) 88-profile header sets against the checked-in `src/vorbisacm/dump.inl`.

The comparison helper is `compare_dump_headers.py`. It checks both the Ogg header-page bytes (excluding the two ACM version DWORDs preceding them in `OGGWAVEFORMAT`) and the complete `WAVEFORMATEX` words for each profile. It fails unless each tag has exactly 88 profiles and all 88 match. The generated dump and JSON report are uploaded as a 14-day artifact. The checked-in `dump.inl` is never overwritten.

The workflow is intentionally separate from `acm-seek-experiment.yml` and is not a release gate. Each trigger-file update is a normal commit on `development`; do not use it as a substitute for the dedicated workflow-dispatch API operation, which the connected ChatGPT GitHub interface does not expose.

## Behavioral comparison

Two independent probes are built. `acm_seek_probe.exe` loads each DLL and calls its exported `DriverProc` directly with the normal synchronous driver messages; it never registers the driver. `acm_manager_probe.exe` adds the callback through `acmDriverAdd(ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL)`, then uses `acmDriverOpen`, `acmStreamOpen`, one stable prepared `ACMSTREAMHEADER`, and synchronous `acmStreamConvert`. The ACM Manager registration is process-local and is removed before exit; it does not create a registry entry or install a system driver. The Manager probe keeps prepared source/destination pointers stable and stages input chunks into the same buffer.

For each of the six WAVE tags, the workflow:

1. Runs the direct-DriverProc probe across 1,024 / 4,096 / 16,384-byte source chunks and 4 / 8 / 16 KiB destination buffers. The baseline and START-variant sequential PCM must match byte-for-byte across the complete matrix.
2. Runs the process-local ACM Manager probe across the same three source-chunk sizes with a 4 KiB destination buffer, keeping the prepared source/destination pointers stable.
3. Sends a second conversion sequence from byte zero to the same still-open stream instance with START and END.
4. Requires the baseline to remain at EOS (zero replay bytes) and the START variant to reproduce the initial PCM exactly.

The complete bounded-output regression matrix passed in [run 51928466787](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928466787) and the subsequent rerun [51929099832](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51929099832).

The direct-DriverProc probe isolates driver-level state. The ACM Manager probe verifies the public synchronous `acmStream*` call path for the tested sequential and byte-zero replay sequences. Neither test exercises an affected player's source parser, arbitrary nonzero seeking, or Vorbis preroll from an arbitrary Ogg page. Those require separate tests.

## Why this is not an ACMDM_STREAM_RESET variant

`ACMDM_STREAM_RESET` is the driver message used for asynchronous ACM stream reset. The preserved driver rejects `ACM_STREAMOPENF_ASYNC`, and Microsoft documents that `acmStreamReset` performs no action on synchronous streams. A handler-only change would therefore not exercise the normal synchronous path.

For synchronous conversion, the relevant flag is `ACM_STREAMCONVERTF_START`, which signals the beginning of a conversion sequence and requires the driver to reinitialize its stream instance data. The original `COggVorbisDecode::ConvertCallback` does not inspect this flag. The opt-in variant tests that missing behavior.

## Test matrix before drawing conclusions

1. Decode each canonical tag sequentially with the baseline and variant; compare PCM hashes. The START variant should match baseline output when START is sent at the initial stream position.
2. Decode to EOS, rewind the source to byte zero, and start a new conversion sequence with `ACM_STREAMCONVERTF_START`. Compare the replayed PCM with the original sequential PCM. This isolates decoder-state reset.
3. Reproduce the affected player's exact seek sequence and log file byte offset, `ACM_STREAMCONVERTF_START`, `ACM_STREAMCONVERTF_END`, source/destination buffer lengths, and consumed/produced byte counts.
4. Use the unchanged canonical WAVs for fidelity and player tests. Temporary copies with adjusted `nAvgBytesPerSec` are parser/seek-mechanics diagnostics only: changing that field can alter decoder setup reconstruction and produce incorrect PCM. Never use duration-normalized copies to judge audio fidelity. The original 56,250-byte/s nominal field makes the stock WAVE Parser estimate only about three seconds for tags 674f/6750/6751; a decoder reset cannot fix an incorrect source byte offset.
5. For nonzero random seeks, test Mode 1 separately from Modes 2/3. Mode 1 carries headers in-band; Modes 2/3 carry setup in WAVE format metadata. `ACM_STREAMCONVERTF_START` resets decoder state but does not synthesize missing headers or provide Vorbis overlap preroll for an arbitrary page boundary.

Do not claim arbitrary-time seeking is fixed solely because the START variant can replay from byte zero. Do not implement asynchronous ACM support or `ACMDM_STREAM_RESET` as part of this experiment without a separate design and buffer-lifecycle test.