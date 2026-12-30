# Project status and hand-off

Updated: 2026-12-30  
Active branch: `development`  
Code head represented by this hand-off: `98c62f212feafce8eb306501ef423df09739709e` (experimental ACM EOF-drain ordering fix; root product sources unchanged)  
Release/entry-point branch: `master` at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5` (unchanged)

## Highest-level objective

The repository's highest-level engineering objective is **faithful reproduction of the original Vorbis.acm specification and observable behavior**, followed by evidence-based maintenance and improvement of compatible playback implementations. This is a codec/format behavior objective; it does not authorize replacing, installing, or shipping the historical ACM driver.

The work is divided into three distinct tracks. Their canonical definitions and hand-off rules are in [docs/development/README.md](../development/README.md#project-objective-and-development-tracks).

| Track | Objective | Current state |
|---|---|---|
| **Specification reproduction — `experiments/`** | Reproduce and regression-test original Vorbis.acm behavior using isolated RC3-based source copies and preserved ACM references. | Historical binary and source-built ACM oracle confirm in-band headers for all six tags, Mode 2/2+ extra-data duplicates, complete EOS granules, and a non-plus small-chunk EOF defect. An opt-in EOF-drain variant corrects the defect across the tested buffer matrix. Full specification coverage remains partial. |
| **Current product — root source trees** | Maintain playback-compatible modern components based on RC3, adopting reviewed findings where product-level evidence supports them. | MFT/CLI and FFmpeg encoders now emit the original in-band headers for all six tags; Mode 2/2+ extra pages remain and Mode 3/3+ profile setup remains. MFT/CLI, DirectShow, and FFmpeg Linux tests pass at the recorded commits. Coordinated Windows package validation is still running. |
| **Upstream codec migration — `upstream/`** | Upgrade libogg/libvorbis while resolving RC3 compatibility gaps, especially Mode 3/3+ setup behavior. | Vendored upstream snapshots and compatibility adapters/tests are present. The upstream workspace does not replace the root RC3 baseline. Issue [#38](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/38) remains open for maintainer review; no production migration is implied. |

`OVCM-repair/` is a separate unshipped repair utility, not a fourth track. The pinned FFmpeg 9.1 source checkout is distinct from the repository-level `upstream/` workspace.

## Specification-reproduction evidence

The isolated experiment tree has meaningful tests, but the evidence is deliberately bounded:

- The configure-time generator extracts 88 Mode 2 and 88 Mode 2+ Setup Header page sequences from the preserved `src/vorbisacm/dump.inl`, validating Ogg page boundaries, lengths, and CRCs.
- `mode3_header_table_compare` compares fixed and RC3-generated Setup Header bytes across all 176 Mode 3/3+ profiles and compares decoded PCM for a representative synthetic Mode 3+ stream.
- Four fixed/generated fixture decode tests cover `0x6751` and `0x6771` and compare against canonical PCM.
- The codec round-trip suite covers the six legacy WAVE modes, supported rates/channels/quality profiles; separate tests cover the FFmpeg bridge, MFT host activation, and CLI smoke behavior.
- Windows x64 experiment workflow [52491817302](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52491817302) passed all 9 CTest cases.

- The corrected `mode12_header_oracle` compares Mode 1/2 headers against all 176 preserved original Mode 2/2+ profile entries. Both modes emit headers in-band; Mode 2 also duplicates the two pages in WAVEFORMATEX extra data. Experiment Windows x64 run [52734633502](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633502) passed 10/10 CTest cases. See [Mode 1/2 header oracle experiment](../development/MODE12-HEADER-ORACLE-EXPERIMENT.md).
- The experiment FFmpeg bridge matrix now checks the corrected in-band output against FFmpeg 9.1's native decoder. Linux run [52734633482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633482) passed the updated six-tag stream matrix and WAV/Wave64/AVI/seek/pipe runtime checks. This is evidence for the tested 44.1 kHz stereo / quality-10 profile, not all 88 encoder profiles.
- The original ACM x86 oracle encoded all six tags with in-band BOS/header pages and the expected EOS granule. The preserved historical binary matched the source-built baseline's tested header layout and decode behavior ([run 52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990)). At 137/4,096 bytes, baseline non-PLUS Mode 1/2/3 loses 2,288 frames; PLUS modes remain full length. The opt-in EOF-drain variant restored the full output for the original 44.1 kHz stereo / quality-10 fixture ([run 52735164102](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735164102)). The expanded historical-binary runtime oracle then passed all 88 profiles × six tags: 528 encodes and 1,056 exact-frame decodes at 137/4,096 and 4,096/4,096 buffer pairs ([run 52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483)). That matrix exposed a second EOF edge where complete pages remained in `ogg_sync_state`; the experimental decoder now drains packets, then complete pages, then accepts EOF. The destination-tag mode-correction variant remains diagnostic only and was rejected because it diverges from historical in-band Mode 2/3 output ([run 52736547762](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52736547762)). See [ACM bounded-output experiment](../development/ACM-SEEK-EXPERIMENT.md) and [OVCM codec design](../development/OVCM-CODEC-DESIGN.md).
- The checked-in historical `legacy/vorbis.acm` binary was run directly through process-local ACM Manager probes and matched the source-built baseline for all six in-band header layouts, Mode 2/2+ extra pages, EOS granules, and the tested small-chunk decode results (run [52735739990](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52735739990)). Source inspection found that `COggVorbisEncode::Create()` reads the Mode tag from PCM `pwfxSrc`, leaving the Mode 2/3 in-band suppression branch inactive. The destination-tag diagnostic variant exercised the intended suppression layout and passed 48 exact-frame decodes across eight buffer pairs, but was rejected as a compatibility behavior change because it diverges from the historical binary (run [52736547762](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52736547762)). See [Mode 1/2 header oracle](../development/MODE12-HEADER-ORACLE-EXPERIMENT.md).

- The new [user-facing OVCM codec reference](../OVCM-CODEC-REFERENCE.md) and [developer design reference](../development/OVCM-CODEC-DESIGN.md) document the wrapper, encode/decode pipelines, all six tags, 88 profile tuples, nominal bitrate table, Mode 1/2/3 behavior, and PLUS pseudo-CBR behavior. Project policy recommends the Mode 2 family as the canonical WAVE output family, with Mode 2+ (`0x6770`) as the preferred new-output profile and Mode 2 (`0x6750`) as the non-PLUS alternative. This is a project recommendation, not a historical claim that the original codec formally mandated Mode 2+; all six tags remain decode-compatible.

The experiment also contains a Mode 1 AVI header reconstruction test. That result must not be generalized to claim that the root DirectShow/FFmpeg products accept the original unindexed AVI layout. See [Mode 1 AVI analysis](../development/MODE1-AVI-MISSING-BOS-ANALYSIS.md).

**Remaining coverage gap:** deterministic runtime coverage now spans all 88 profiles and six tags, but there is still no complete, line-by-line specification coverage matrix for every original Vorbis.acm API path, stream lifecycle, timing rule, malformed/truncated input, arbitrary PCM content, or arbitrary-time seek. Keep those behaviors marked unverified. Detailed technical conclusions belong in [legacy codec format behavior](../development/LEGACY-ACM-CODEC-FORMAT.md), [Vorbis setup and Mode 3 compatibility](../development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md), and their linked experiment records—not in this hand-off.

## Current product state

- The root MFT/CLI, DirectShow, and FFmpeg 9.1 source trees remain the RC3-based current product.
- The root encoder now emits the original in-band BOS/header pages for all six Mode 1/2/3 tags. Mode 2/2+ retains its duplicate two header pages in WAVEFORMATEX extra; Mode 3/3+ retains profile-derived out-of-band setup for seek.
- Product MFT/CLI validation [run 52733938840](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938840) passed 8/8 CTest cases, including six-tag round trips and the 176-profile Mode 3 product comparison. DirectShow integration validation [run 52733938858](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938858) passed. FFmpeg Linux runtime validation [run 52734633482](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633482) passed with the corrected root product encoder.
- The coordinated Windows x64 product/package workflow [run 52733938852](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52733938852) completed its MFT/CLI, DirectShow, and FFmpeg package builds/tests plus release-assembly asset check. Test-data validation, release-validator, FFmpeg FATE, and publish-release were skipped; this was package staging, not release qualification.
- The default Mode 3/3+ setup path continues to use the RC3 profile logic. The upstream-generated profile table remains isolated under `upstream/`.
- The optional external profile sidecar is implemented in `vorbis.exe` and the FFmpeg 9.1 adapter: it exports/imports the exact complete three-header Ogg-page bundle and bypasses table lookup only when explicitly selected. The sidecar is bounded to 1 MiB and has no table fallback. DirectShow and MFT do not expose this option.
- RC3 coupling arithmetic preserves legacy float behavior for normal finite sums and uses double recomputation only for zero, subnormal, or overflowing float sums. Packet/PCM comparison and numerical regression evidence is summarized in [CHMEMO](../development/CHMEMO.md) and this document's linked CI history.
- The next-release user-visible changes are maintained in [CHMEMO](../development/CHMEMO.md) and [CHANGELOG.md](../../CHANGELOG.md#unreleased). Documentation taxonomy and internal experiments are not release-note entries.

Historical product validation remains recorded in [upstream compatibility run 52451598138](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598138) and [coordinated product run 52451598141](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598141). These validate the listed test paths at their tested commits; they are not claims of validation for every later development commit.

Latest product checks: MFT/CLI run [52740134078](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740134078), DirectShow run [52740134215](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740134215), and FFmpeg Linux runtime run [52740134227](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740134227) passed. The root product sources were not modified in this session. Experiment validation also passed: Windows codec CI [52740613538](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613538), Mode 3 CI [52740613473](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613473), FFmpeg Linux runtime [52740613461](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613461), and the all-profile ACM oracle [52740613483](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740613483). No release/tag/publish action was taken; no formal release qualification is claimed.

## Upstream migration state

- `upstream/libogg` and `upstream/libvorbis` contain ordinary tracked source trees from the selected upstream snapshots. Their original import was checked by relative path and Git blob identity: 125/125 libogg files and 421/421 libvorbis files.
- `upstream/libvorbis/lib/psy.c` has an intentional local Issue #46 safety patch after import; do not describe the complete tree as byte-identical to upstream after that patch.
- The upstream adapter uses in-band RC3 headers for Mode 1 and a build-generated upstream libvorbis profile table for Mode 3/3+. The upstream table is distinct from the RC3 fixed table.
- Upstream compatibility run [52451598138](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598138) passed core CTest 8/8, DirectShow graph regression 49/49, and A/V synchronization 12/12. Coordinated product validation [52451598141](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598141) passed the recorded MFT/CLI, DirectShow, FFmpeg bridge, assembly, and six-tag PCM-fidelity gates.
- Issue #38 has been updated to state the upstream track boundary and its completed evidence. It remains open for maintainer review; do not migrate the root product dependencies without a separate decision and validation.

## Separate Repair utility

`OVCM-repair/` remains unshipped, excluded from the three product packages, and not release-qualified. Its implementation includes Mode 1 WAVE/classic AVI recovery and Mode 3 profile assessment/sidecar/optional Mode 2 output. Latest observed standalone Repair workflow [52717186745](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52717186745) succeeded; CodeQL [52717186860](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52717186860) also succeeded for the same code head. Remaining real-world AVI coverage and other limitations stay in the archived detailed status and the Repair component documents.

## Live repository and CI hand-off

- `development` is the only routine work branch. `master` remains at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5`.
- No open pull requests were found. Open issues: [#21](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/21) (deferred ACM design and scoped future work) and [#38](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/38) (upstream migration review).
- Documentation checks passed after the OVCM user/developer reference additions and profile table updates ([run 52740787199](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52740787199)). The current hand-off update will be checked by the next documentation run.
- The experiment in-band header correction passed Windows CTest 10/10 in [run 52734633502](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52734633502). The root product encoder correction is at source commit `6882b1a7`; MFT/CLI, DirectShow, and FFmpeg Linux validations are recorded above. Subsequent development commits update experiments, workflows, and documentation without changing the root product encoder sources.

## Next actions

1. Extend the original ACM oracle with malformed/truncated Ogg/WAVE cases and document the baseline versus EOF-drain behavior; keep those tests separate from the now-passing deterministic 88-profile matrix.
2. Add independent packet/payload comparisons between the historical binary and source-built baseline over more than one PCM fixture. The current all-profile matrix validates layout, EOS granules, decode completion, and exact frame counts, not bit-identical audio packets.
3. Investigate arbitrary-time ACM seeking only as a separate design experiment. The historical driver does not implement a complete seek contract; do not infer one from header availability or reset behavior.
4. Record each experiment's current-product disposition (adopted / not applicable / deferred / rejected) with the exact product implementation and regression test. Do not infer adoption from experiment success.
5. Assess upstream changes independently; keep the RC3 product baseline until a deliberate migration decision and complete compatibility gate exist.
6. Obtain maintainer review/decision on Issue #38. Keep Issue #21 limited to the separate modern ACM DriverProc/ACM Manager design question.
7. Update this hand-off after the next material implementation or validation result. Keep detailed logs in their canonical documents and archive superseded hand-off snapshots under [history](../development/history/README.md).

## Superseded status record

The previous 41 KB status document is preserved verbatim as [PROJECT-STATUS-ARCHIVE-2026-12-30.md](../development/history/PROJECT-STATUS-ARCHIVE-2026-12-30.md). It contains the detailed Repair implementation diary and earlier status inventories; use it for historical context only, not as current operating guidance.
