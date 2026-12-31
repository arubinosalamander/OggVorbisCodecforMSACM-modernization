# Development hand-off

Updated: 2026-12-31  
Active branch: `development`  
Current implementation commit: `0def1175d9597b677b275360864de972ff5de364`  
`master` remains unchanged. No pull request, merge, tag, or GitHub Release was created by this work.

## Authoritative current status

The canonical current repository status, active blockers, and next actions are maintained in [`docs/project/PROJECT-STATUS.md`](../project/PROJECT-STATUS.md). This file is a navigation hand-off only; do not use older entries below as current implementation guidance.

## OVCM Repair and Mode Converter

- Repair and Mode Converter are distinct executables under `OVCM-repair/`.
- The unified CMake build includes Mode Converter and its tests when both ACM/V1 and upstream V2 profile providers are enabled. There is no separate Converter build switch.
- Repair retains its two supported repair paths. Mode Converter implements all six directed WAVE transformations and does not re-encode compressed audio.
- Canonical profile options are `--input_profile FILE` / `-ip FILE` and `--output_profile DIRECTORY` / `-op DIRECTORY`. The output bundle is `output_profile.vorbis` inside the specified existing directory. Mode Converter and Mode 1 Repair retain their old `--profile-in FILE` / `--profile-out FILE` forms as compatibility aliases where applicable.
- Repair CI [52973210395](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210395) passed all four Windows/Ubuntu core and provider-plus-Converter jobs. The product workflow [52973210386](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210386) built and tested both executables, staged the combined Repair ZIP, and passed release-assembly validation.
- The decoder qualification boundary remains limited to the tested generated upstream V2 profile and checked-in fixtures. This does not prove compatibility with every profile-table entry or arbitrary third-party WAVE/AVI input.

## Relevant documents and issues

- [OVCM Repair overview](../../OVCM-repair/README.md)
- [Mode 1 Repair](../../OVCM-repair/mode1-repair/README.md)
- [Mode 3 Repair](../../OVCM-repair/mode3-repair/README.md)
- [Mode Converter](../../OVCM-repair/mode-converter/README.md)
- [Local build and CLI test commands](../project/LOCAL-TEST-COMMANDS.md)
- [Change memo](CHMEMO.md)
- [Issue #75 — combined Repair package integration](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75)
- [Issue #76 — Mode Converter qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76)

No release publication or tag creation is authorized by these validation results.
