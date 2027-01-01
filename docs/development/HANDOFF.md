# Development hand-off

Updated: 2027-01-01  
Active branch: `development`  
Snapshot checked against branch head `032949e0b5214489f6f98132101006bb0cc3f164` before this hand-off update. Re-check the live branch HEAD before resuming.  
`master` remains unchanged. No PR merge, tag, or GitHub Release is authorized.

## Normative objective

The immutable `legacy/vorbis.acm` binary and preserved `src/vorbisacm/` source behavior are the compatibility oracle. Modern implementations must be judged against relevant legacy behavior, not their own round trips or assumptions. Never modify, rebuild, patch, install, register, or package the historical ACM. The immutable binary Git blob SHA-1 is `b3cbe91134df92b67f1201000778f98724c098a9`.

The normative contract and acceptance matrix are [LEGACY-ACM-COMPATIBILITY-MATRIX.md](LEGACY-ACM-COMPATIBILITY-MATRIX.md). The matrix owns detailed per-product evidence; this hand-off owns the immediate next actions.

## Four product deliverables

1. **MFT/CLI** — `mf-transform/`
2. **DirectShow** — `directshow/`
3. **FFmpeg 9.1** — `ffmpeg/`
4. **OVCM Repair package** — one `ovcm-repair-x64.zip` containing distinct `ovcm-repair.exe` and `mode-converter.exe`. Repair and Converter have independent acceptance scopes.

`experiments/` is the historical behavior/oracle track, not a product. `upstream/` is the successor codec migration track, not a fifth product.

## Confirmed profile and format rules

- 88 historical profiles. `oggFormatToIndex()` filters sample rate, channels and bits per sample, then selects the smallest absolute difference from nominal `nAvgBytesPerSec`; exact match stops; equal-distance ties keep the first table entry.
- The selected table quality is passed to `vorbis_encode_init_vbr()`. Nominal `nAvgBytesPerSec` is a profile selector, not an ABR target or measured payload byte clock.
- Preserve the selected profile rate in legacy-compatible WAVE metadata. The canonical corpus wrapper uses `fact=529200` for non-PLUS and the legacy `fact=9792` for PLUS (not the actual 12-second count); Ogg EOS granules/source PCM are the duration authorities.
- Normal PCM-to-ACM encoding emits in-band BOS and all three Vorbis headers for all six tags. Mode 2/2+ additionally duplicates two header pages in WAVEFORMATEX extra data.
- Mode 2/2+ decode initializes from WAVEFORMATEX extra data. Mode 3/3+ rebuilds Mode 2/2+ setup from ordinary WAVEFORMATEX fields and the selected legacy profile; old ACM does not read OVM3.
- PLUS is pseudo-CBR padding in a separate logical stream, not audio.

## Immutable decoder observation: do not conflate binaries

- Actual immutable-binary run [53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110): profile 10 (48-kHz stereo, Q=1.0), Mode 1, one-second input had Ogg EOS granule 48,000; the old ACM returned 45,632 PCM frames (−2,368), while MFT/CLI returned 48,000. The run failed because the test incorrectly required the old ACM output to equal the Ogg granule; the decoder did return PCM.
- Actual immutable-binary run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990): in the 12-second 44.1-kHz stereo corpus, non-PLUS old-ACM decode returned 526,912/529,200 frames; PLUS returned 529,200/529,200.
- Run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) used the immutable binary for 528 encodes, but the 1,056 exact-frame decodes used a separately source-built `OVCM_ACM_EOF_DRAIN` variant. Do not cite those decode results as immutable-binary behavior.
- The cause and duration/tag/buffer dependence of the immutable decoder's EOF output remain open. Oracle tests now compare common decoded prefixes and report frame deltas separately; do not silently normalize away the difference.

## Latest product/CI snapshot

- **MFT/CLI:** [run 53089972480](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972480) passed Windows build, CTest, six-tag CLI encode/decode, COM smoke and packaging. It does not close the immutable-ACM EOF difference.
- **DirectShow:** [run 53089972462](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972462) compiled successfully; graph registration/integration was still in progress at last poll.
- **FFmpeg:** [run 53089972503](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089972503) failed at fixture preflight because the validator incorrectly required PLUS `fact=529,200`; the existing `ovcm-676f.wav` correctly carries the legacy PLUS value 9,792. This validator bug has been corrected. FFmpeg runtime tests did not run.
- **Repair:** [run 53093388381](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53093388381) passed all four Windows/Ubuntu build+CTest configurations and the Windows immutable-ACM output-acceptance job. Repair outputs for Mode 1 WAVE, Mode 1+ WAVE, classic AVI, Mode 3 and Mode 3+ were all decoded by the exact old ACM and passed common-prefix PCM fidelity checks. This does not qualify unsupported AVI index variants or Mode Converter outputs.
- **Canonical corpus refresh:** request commit [90b479093618e9e600009da3f591be5cc35a1898](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/90b479093618e9e600009da3f591be5cc35a1898) triggered [product-release run 53090802599](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53090802599). At last poll the FFmpeg authoring package job was still running; the test-data-maintenance job had not yet started. The separate FFmpeg Linux and experiments release validators still fail on the old pre-refresh corpus; that does not mean the refresh job itself failed.
- The committed `test-data/manifest.json` remains schema 2 and does not prove legacy ACM provenance. Do not call the corpus regenerated until schema 3, immutable binary identity, profile metadata, fact counts, AVI stream-copy provenance and all fixture hashes are committed.

## Repair behavioral assessment

- Mode 1 WAVE -> Mode 2 preserves in-band header pages and compressed audio pages, adding the exact header bundle to WAVEFORMATEX extra data. Mode 1+ carries auxiliary padding; fact normalization uses the primary audio EOS granule.
- Classic AVI input is deliberately bounded to one `hdrl`, one `movi`, and classic `idx1` with supported offset conventions. OpenDML and multiple `movi` segments are rejected.
- Mode 3/3+ -> Mode 2 uses exact in-band headers when present; otherwise candidate-table recovery is structural evidence only. A successful decode and matching granule do not prove exact original profile identity. The output's ordinary WAVEFORMATEX `nAvgBytesPerSec` must identify the legacy profile.
- The old-ACM Repair interop workflow passed five output paths in run 53093388381. It generates temporary ACM-authored inputs on the CI runner; the product does not bundle or depend on the ACM. Mode Converter old-ACM output acceptance remains open.
- Mode Converter's six directed WAVE transformations have CLI/CTest and representative upstream-decoder coverage. That does not prove immutable old-ACM acceptance.

## Immediate work — execute in this order

1. Poll [product-release run 53090802599](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53090802599). Confirm the FFmpeg authoring package and test-data-maintenance job complete.
2. Verify the committed schema-3 manifest and every fixture hash. Confirm each of six compressed WAVs was encoded by the exact immutable binary at profile index 32 and each AVI audio stream was stream-copy muxed from its matching WAV. If maintenance fails, fix the authoring/validator mismatch and rerun the explicit refresh path.
3. After the new corpus commit, poll all four product gates and the immutable ACM oracle. Treat each failure by its actual failing step; do not conflate stale-corpus preflight failures with product runtime failures.
4. Complete actual old-ACM decode checks for Repair Mode 1 WAVE, Mode 1+ WAVE, classic AVI, Mode 3 and Mode 3+. Compare common-prefix PCM, record output frames and granule delta, and retain the diagnostics artifact.
5. Complete old-ACM acceptance for Mode Converter's supported output paths separately from Repair.
6. Update [PROJECT-STATUS.md](../project/PROJECT-STATUS.md), [CHMEMO.md](CHMEMO.md), the compatibility matrix, [CI-OPERATIONS.md](../project/CI-OPERATIONS.md), product references, and Issues [#75](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75), [#76](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76), [#77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77) with actual commit hashes, run IDs and verified outcomes.
7. Keep all unverified items pending. Do not release, merge, tag, modify `master`, or alter the immutable ACM.

## Tracking and references

- [Four-product compatibility matrix](LEGACY-ACM-COMPATIBILITY-MATRIX.md)
- [Issue #77 — legacy ACM oracle and four-product qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77)
- [Issue #75 — Repair package integration](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/75)
- [Issue #76 — Mode Converter qualification](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/76)
- [Legacy ACM codec/WAVE behavior](LEGACY-ACM-CODEC-FORMAT.md)
- [OVCM codec design](OVCM-CODEC-DESIGN.md)
- [OVCM user-facing codec reference](../OVCM-CODEC-REFERENCE.md)
- [Japanese codec reference](../OVCM-CODEC-REFERENCE.ja.md)
- [OVCM Repair overview](../../OVCM-repair/README.md)
- [Mode 1 Repair](../../OVCM-repair/mode1-repair/README.md)
- [Mode 3 Repair](../../OVCM-repair/mode3-repair/README.md)
- [Mode Converter](../../OVCM-repair/mode-converter/README.md)
- [Local test commands](../project/LOCAL-TEST-COMMANDS.md)

### Product packaging boundary — legacy ACM

`legacy/vorbis.acm` is **not a product dependency and must never be distributed in any of the four product packages**. The only permitted use in product qualification is as a CI-only immutable oracle on an ephemeral Windows runner. `repair-ci.yml` uses isolated process-local probes to generate test inputs and validate Repair output; those probes and the ACM binary are not copied into product staging. The Repair package workflow now inspects `ovcm-repair-x64.zip` and fails if it contains `vorbis.acm`, `acm_encoder_probe.exe`, or `acm_manager_probe.exe`. Keep this exclusion invariant in every packaging workflow and verify each product archive independently.
