# Experimental Mode converter

Tags: DES, SCP, TST | Owner: `OCVM-repair/experimental/mode-converter/README.md` | Updated: 2026-12-30

**Status: design only; implementation not started.** This module is deliberately independent of the normative Repair core.

## Purpose

Provide opt-in directed conversion among Mode 1, Mode 2, and Mode 3 WAVE representations. The six directed pairs are Mode 1→2, Mode 1→3, Mode 2→1, Mode 2→3, Mode 3→1, and Mode 3→2.

This is an experimental convenience feature. It must not become a dependency of Mode 1 Repair or Mode 3 Repair, and its absence must not change either repair workflow.

## Isolation requirements

- Own source directory, command dispatch, tests, and build target.
- CMake option: `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER`, default `OFF`.
- When disabled, no converter source, target, command, or converter-specific dependency is required.
- Repair core CI must configure, build, and pass with the option OFF.
- The converter may use stable low-level common facilities only: bounded RIFF access, Ogg/Vorbis packet validation, canonical profile-bundle serialization, and atomic output.
- It must not invoke Repair command handlers or depend on Repair workflow implementation.
- A converter failure must not change repair output, error handling, or process state.

## Conversion rules

- Prefer container/header transformation while preserving every compressed audio packet byte-for-byte and in order.
- If the target mode requires a different setup/profile and the original packets cannot be represented by it, reject the conversion. Do not silently re-encode.
- Any future decode/re-encode capability must be a separately named explicit operation, never an implicit fallback.
- Use the canonical raw three-header Ogg-page profile bundle shared with `vorbis.exe --profile-out` and FFmpeg `-profile_out`. Mode 2 WAVE embeds that bundle after its 8-byte legacy version prefix; external sidecars do not include the prefix.
- Initial output scope is WAVE. Mode 1 AVI may be read by the Repair path, but AVI writing is deferred from this experimental converter.
- Never overwrite the source. Use temporary output, reopen/validate, then atomic replacement where supported.

## Provisional command

```text
ovcm-repair experimental-convert INPUT.wav OUTPUT.wav --to mode1|mode2|mode3
```

The command is unavailable unless the experimental build option is explicitly enabled. It is not an alias for `mode1` or `mode3` repair commands.

## Independent qualification

Test each directed pair independently, including packet-byte preservation, decode validation, round trips where mathematically valid, malformed RIFF/Ogg input, ambiguous profile identity, output fault injection, and source immutability. A successful conversion must not be inferred merely from successful parsing or decoder initialization.

The converter is excluded from normal product packaging until implementation, independent Windows x64 qualification, and explicit approval are complete. Its work must not block delivery of Mode 1 and Mode 3 Repair.
