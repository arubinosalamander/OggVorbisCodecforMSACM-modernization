# Development hand-off

Updated: 2027-01-02  
Active branch: `development`  
Live documentation revision is based on 658f7a59733cfdb969427fa3ee5559b06b399472; the coordinated four-product package/assembly run 53122123104 passed. Later commits added immutable-oracle acceptance evidence for Repair, Mode Converter and FFmpeg.  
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
- Mode 2/2+ decode initializes from WAVEFORMATEX extra data. Mode 3/3+ rebuilds Mode 2/2+ setup from ordinary WAVEFORMATEX fields and the selected legacy profile.
- PLUS is pseudo-CBR padding in a separate logical stream, not audio.

## Immutable decoder observation: do not conflate binaries

- Actual immutable-binary run [53089773110](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53089773110): profile 10 (48-kHz stereo, Q=1.0), Mode 1, one-second input had Ogg EOS granule 48,000; the old ACM returned 45,632 PCM frames (−2,368), while MFT/CLI returned 48,000. The run failed because the test incorrectly required the old ACM output to equal the Ogg granule; the decoder did return PCM.
- Actual immutable-binary run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990): in the 12-second 44.1-kHz stereo corpus, non-PLUS old-ACM decode returned 526,912/529,200 frames; PLUS returned 529,200/529,200.
- Run [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483) used the immutable binary for 528 encodes, but the 1,056 exact-frame decodes used a separately source-built `OVCM_ACM_EOF_DRAIN` variant. Do not cite those decode results as immutable-binary behavior.
- The cause and duration/tag/buffer dependence of the immutable decoder's EOF output remain open. Oracle tests now compare common decoded prefixes and report frame deltas separately; do not silently normalize away the difference.

## Historical product/CI snapshot — 2027-01-01

- **MFT/CLI and Vorbis.acm cross-compatibility:** [oracle run 53120005637](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120005637) passed all 528 Vorbis.acm encode → MFT/CLI decode cases, 528 Vorbis.acm self-decode attempts, and 528 MFT/CLI encode → Vorbis.acm decode attempts. Vorbis.acm returned zero PCM in 10 self-decode cells; it returned zero for 8 MFT/CLI outputs, all within those same 10 baseline cells. The workflow enforces this per-profile/per-tag baseline. Profile 11 / 48-kHz mono / Mode 1 (`0x674f`) encoded successfully; the earlier access violation did not reproduce.
- **DirectShow:** the standalone [run 53121623520](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623520) passed 58 graph tests. The coordinated package run below passed the complete DirectShow package job after the Ninja/Visual Studio executable-path resolver fix.
- **Mode 3 experiment CI:** [run 53121623522](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623522) passed 49/49 graph tests and 12/12 A/V-sync tests for the Mode 2+/3+ fixture extension. [Run 53120761906](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120761906) passed the isolated codec and DirectShow experiment jobs.
- **FFmpeg 9.1:** Linux runtime integration [run 53120761907](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120761907) passed. Windows FATE and the Windows package job both passed in coordinated run 53122123104. The new Windows immutable Vorbis.acm output-acceptance gate is [run 53129391385](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53129391385): process-local probes and fixture validation passed, bridge build and FFmpeg source/configuration steps passed, and the FFmpeg build is currently running. A previous attempt failed before tests because Windows Server 2025 lacked SDK 10.0.22621.0; the job now targets Windows Server 2022.
- **Repair / Mode Converter:** the combined package build and tests passed in coordinated run 53122123104; both executables are staged in the single `ovcm-repair-x64.zip`. Repair's five supported outputs and all six Mode Converter directions passed immutable Vorbis.acm decode/common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). Mode 2 → Mode 1 and Mode 3 → Mode 1 returned 526,912/529,200 frames (−2,288); other directions returned 529,200.
- **Four-product coordinated package validation:** [run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104) completed with conclusion `success`. MFT/CLI, DirectShow, FFmpeg FATE, FFmpeg package, and Repair package jobs all passed. The release-assembly-check downloaded all four ZIPs, verified their SHA-256 digests, and ran `.github/scripts/verify_release_packages.py`; all four packages passed required-content, exact-inventory (where specified), source-commit, version, architecture, manifest, and legal-bundle checks. Artifact IDs: MFT/CLI `18394968284`, DirectShow `18396036323`, FFmpeg `18395668156`, Repair + Mode Converter `18394399780`. The exact package inventories reject unlisted payloads, including the immutable ACM binary and process-local probes.
- **Current documentation validation:** the latest documentation checks passed in [run 53129638773](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53129638773). The product matrix run tested source commit `ccf66c65d03047ae63cc963539ce121283947dbb`; later commits add workflow-based adapter acceptance and update evidence.
- **Still open:** FFmpeg-produced WAVE output acceptance through the actual immutable Vorbis.acm decoder for all six legacy tags. The new gate is running in 53129391385. MFT/CLI's 528-cell oracle and Repair/Mode Converter results are separate evidence; broader all-profile adapter coverage remains future work. Vorbis.acm frame-count differences are reported separately; common-prefix PCM fidelity is not exact frame-count parity.
- No release was published. `master`, tags, and `legacy/vorbis.acm` remain untouched.

## Current product/CI snapshot — 2027-01-02

- **MFT/CLI:** immutable Vorbis.acm 528-cell oracle [run 53120005637](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53120005637) passed. It includes 528 legacy encode → MFT/CLI decode cases, 528 legacy self-decode baselines and 528 MFT/CLI encode → legacy decode cases. Ten legacy self-decode cells returned zero PCM; all eight MFT/CLI zero-output cells were within those same baseline cells.
- **DirectShow:** [run 53121623520](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623520) passed 58 graph tests; [run 53121623522](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53121623522) passed 49/49 graph and 12/12 A/V-sync tests for the Mode 2+/3+ extension.
- **FFmpeg 9.1:** Linux runtime [run 53136338301](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53136338301) passed. Windows [run 53136338346](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53136338346) built FFmpeg, decoded all six canonical WAVE fixtures, and passed immutable Vorbis.acm acceptance for all six FFmpeg-produced tags. The job failed later because two Windows test loops treated canonical 0x674f AVI as playable; it is deliberately a negative fixture with unindexed BOS/header pages. Commit 7bccdee fixed the first loop; 41a6802 fixed the duplicated clean-PATH loop. Linux retry [53307497990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53307497990) passed. Windows run 53307497834 exposed an additional test mismatch: pre-initialization input-side seek was asserted for 0x674f and 0x676f, unlike the Linux matrix. Commit 2d9f125 corrects the Windows test to use output-side trimming for those tags; the corrected Windows retry is [53308652499](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53308652499). The old decoder returned 527,936 frames for 0x674f and 529,200 for each other tag; common-prefix PCM checks passed.
- **FFmpeg metadata gap:** the WAVE checker validates the legacy average-byte-rate selector. The AVI checker only verifies a positive value, and there is no Wave64 selector checker or explicit stream-copy equality assertion. Do not mark WAVE/Wave64/AVI profile-selector mux/demux preservation complete until tested.
- **Repair / Mode Converter:** [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340) passed immutable ACM acceptance for all five Repair outputs and all six Converter directions on the representative 44.1-kHz stereo/profile-32 corpus. Mode 2 → Mode 1 and Mode 3 → Mode 1 returned 526,912/529,200 frames (−2,288); the other four directions returned 529,200. Repair CI [53299920075](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53299920075) and product/package validation [53299920062](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53299920062) passed after the Mode 3 → Mode 1 fact-chunk fix. Issues #75 and #76 are closed.
- **CodeQL:** [run 53306462697](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53306462697) completed with zero SARIF results in C/C++, Python and Actions. Issues #78–#80 are closed as resolved.
- **Packaging:** four-product assembly [run 53122123104](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53122123104) passed. The release validator enforces exact MFT, DirectShow and Repair inventories plus exact FFmpeg root and constrained nested inventories; unlisted vorbis.acm and process-local probes are rejected.
- **Open tracking:** #77 is the active four-product compatibility umbrella. #38 awaits a maintainer decision on isolated upstream migration; #21 is the deferred ACM modernization design phase, not a current product defect.
- No release, tag operation, PR merge or master change was made.
## Repair behavioral assessment

- Mode 1 WAVE -> Mode 2 preserves in-band header pages and compressed audio pages, adding the exact header bundle to WAVEFORMATEX extra data. Mode 1+ carries auxiliary padding; fact normalization uses the primary audio EOS granule.
- Classic AVI input is deliberately bounded to one `hdrl`, one `movi`, and classic `idx1` with supported offset conventions. OpenDML and multiple `movi` segments are rejected.
- Mode 3/3+ -> Mode 2 uses exact in-band headers when present; otherwise candidate-table recovery is structural evidence only. A successful decode and matching granule do not prove exact original profile identity. The output's ordinary WAVEFORMATEX `nAvgBytesPerSec` must identify the legacy profile.
- Repair's five supported output paths and all six Mode Converter directions passed immutable Vorbis.acm decode and common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). Mode Converter's Mode 2 → Mode 1 and Mode 3 → Mode 1 outputs returned 526,912/529,200 frames (−2,288); the other four directions returned 529,200 frames. This is representative 44.1-kHz stereo / profile-32 evidence, not exhaustive all-profile qualification.
- The Mode Converter six-direction immutable Vorbis.acm acceptance gate is now closed for the tested 44.1-kHz stereo / profile-32 corpus. The CLI remains packet-preserving and does not re-encode.

## Immediate work — execute in this order

1. Finish the current Windows FFmpeg retry [53308652499](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53308652499). Linux runtime retry [53307497990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53307497990) passed. Both the duplicated 0x674f negative-AVI checks and the 0x674f/0x676f pre-initialization seek conditions are now aligned with Linux.
2. Add explicit profile-selector equality checks for AVI and Wave64 stream-copy mux/demux. The WAVE checker validates allowed legacy table values; AVI only checks positivity and Wave64 has no dedicated selector check.
3. Reconcile the compatibility matrix, PROJECT-STATUS, CHMEMO, this hand-off and Issue #77 against final FFmpeg evidence. Keep EOF/frame deltas, unsupported OpenDML, ambiguous Mode 3 profile recovery, arbitrary seek and incomplete real-file coverage explicit.
4. Keep release publication separate. Do not merge, tag, modify master, or alter the immutable legacy/vorbis.acm without separate authorization.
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

`legacy/vorbis.acm` is **not a product dependency and must never be distributed in any of the four product packages**. The only permitted use in product qualification is as a CI-only immutable oracle on an ephemeral Windows runner. `repair-ci.yml` uses isolated process-local probes to generate test inputs and validate Repair output; those probes and the ACM binary are not copied into product staging. `.github/scripts/verify_release_packages.py` enforces exact inventories for MFT, DirectShow and Repair, plus an exact FFmpeg root inventory and constrained nested inventory. The four-package assembly run 53122123104 passed; any unlisted `vorbis.acm`, `acm_encoder_probe.exe` or `acm_manager_probe.exe` is rejected.
