# Development hand-off

Updated: 2027-01-01  
Active branch: `development`  
Current branch head at hand-off: `60a617def63f253ea6605baca1864efaee11be23`  
`master` remains unchanged. No PR merge, tag, or GitHub Release is authorized.

## Normative objective

The immutable `legacy/vorbis.acm` binary and preserved source behavior are the compatibility oracle. Modern implementation behavior is not the reference. Do not modify, rebuild, install, register, or package the historical ACM.

The exact compatibility contract and per-product test matrix are in [LEGACY-ACM-COMPATIBILITY-MATRIX.md](LEGACY-ACM-COMPATIBILITY-MATRIX.md). This matrix is normative for current scope.

## Four product deliverables

1. **MFT/CLI** — `mf-transform/`
2. **DirectShow** — `directshow/`
3. **FFmpeg 9.1** — `ffmpeg/`
4. **OVCM Repair package** — separate `ovcm-repair.exe` and `mode-converter.exe` executables in one `ovcm-repair-x64.zip`. Track Repair and Converter qualification separately.

`experiments/` is the historical behavior/oracle track, not a product. `upstream/` is the successor codec migration track, not a fifth product.

## Confirmed legacy rules

- 88 historical profiles. Selection filters sample rate, channels and bit depth, then chooses the nearest absolute `nAvgBytesPerSec`; exact match stops; equal-distance ties keep the first table entry.
- The selected profile quality feeds `vorbis_encode_init_vbr()`; nominal byte rate is not an ABR target or measured payload rate.
- Normal PCM-to-ACM encode emits in-band headers for all six tags.
- Mode 2/2+ decode seeds Ogg sync from WAVEFORMATEX extra bytes.
- Mode 3/3+ decode regenerates Mode 2/2+ setup from ordinary WAVEFORMATEX fields; old ACM does not parse OVM3.
- PLUS is a separate pseudo-CBR padding logical stream, not audio.

## Repair assessment

- Mode 1 WAVE/classic AVI -> Mode 2 WAVE preserves the header bundle and compressed data pages; Mode 1+ normalizes fact count to primary EOS granule.
- Classic AVI parsing is limited to a single `hdrl`, one `movi`, classic `idx1` and supported offset conventions. OpenDML and multiple `movi` segments are rejected.
- Mode 3/3+ -> Mode 2 selects a candidate header bundle and writes its profile byte rate. Successful third-party decode plus terminal-granule agreement is structural consistency, not proof of exact original profile identity.
- Repair currently lacks proof that its output is accepted and decoded correctly by the actual immutable ACM binary. Add a process-local ACM decoder oracle before claiming Repair is compatible.
- Mode Converter is packet-preserving across six WAVE directions; representative modern-decoder tests do not prove old-ACM acceptance.

## Immediate work

1. Poll latest CI and fixture-refresh workflow; do not assume `test-data` regeneration has completed.
2. Record exact fixture provenance and hashes. Canonical compressed WAVs must be encoded by immutable `legacy/vorbis.acm`; AVI audio must be stream-copy muxed.
3. Add/enable process-local decoder oracle tests for Repair Mode 1->2 and Mode 3->2 outputs.
4. Validate all four product columns against the same legacy corpus; retain product-specific limitations.
5. Update PROJECT-STATUS, CHMEMO, the compatibility reference, and Issues #75–#77 with actual run IDs and test results.
6. Keep unverified claims marked pending. Do not release, merge, tag, or modify `master`.

## Tracking

- [Four-product compatibility matrix](LEGACY-ACM-COMPATIBILITY-MATRIX.md)
- [Issue #77 — legacy ACM oracle and four-product qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77)
- [Issue #75 — Repair package integration](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75)
- [Issue #76 — Mode Converter qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76)
- [OVCM Repair overview](../../OVCM-repair/README.md)
- [Mode 1 Repair](../../OVCM-repair/mode1-repair/README.md)
- [Mode 3 Repair](../../OVCM-repair/mode3-repair/README.md)
- [Mode Converter](../../OVCM-repair/mode-converter/README.md)
- [Local test commands](../project/LOCAL-TEST-COMMANDS.md)
