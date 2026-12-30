# Project status and hand-off

Updated: 2026-12-30  
Active branch: `development`  
Code head represented by this hand-off: `a74b0bd92268c257533510c9746e69e0b52eaf5c`  
Release/entry-point branch: `master` at `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5` (unchanged)

## Highest-level objective

The repository's highest-level engineering objective is **faithful reproduction of the original Vorbis.acm specification and observable behavior**, followed by evidence-based maintenance and improvement of compatible playback implementations. This is a codec/format behavior objective; it does not authorize replacing, installing, or shipping the historical ACM driver.

The work is divided into three distinct tracks. Their canonical definitions and hand-off rules are in [docs/development/README.md](../development/README.md#project-objective-and-development-tracks).

| Track | Objective | Current state |
|---|---|---|
| **Specification reproduction — `experiments/`** | Reproduce and regression-test original Vorbis.acm behavior using isolated RC3-based source copies and preserved ACM references. | Active evidence exists for profile/header generation, Mode 3/3+ decoding, six-tag round trips, and selected MFT/DirectShow/FFmpeg paths. This is partial coverage, not proof that the full original specification has been reproduced. |
| **Current product — root source trees** | Maintain playback-compatible modern components based on RC3, adopting reviewed findings where product-level evidence supports them. | MFT/CLI, DirectShow, and FFmpeg 9.1 integrations remain the current products. Product code and tests are separate from the isolated experiments. |
| **Upstream codec migration — `upstream/`** | Upgrade libogg/libvorbis while resolving RC3 compatibility gaps, especially Mode 3/3+ setup behavior. | Vendored upstream snapshots and compatibility adapters/tests are present. The upstream workspace does not replace the root RC3 baseline. Issue [#38](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/38) remains open for maintainer review; no production migration is implied. |

`OVCM-repair/` is a separate unshipped repair utility, not a fourth track. The pinned FFmpeg 9.1 source checkout is distinct from the repository-level `upstream/` workspace.

## Specification-reproduction evidence

The isolated experiment tree has meaningful tests, but the evidence is deliberately bounded:

- The configure-time generator extracts 88 Mode 2 and 88 Mode 2+ Setup Header page sequences from the preserved `src/vorbisacm/dump.inl`, validating Ogg page boundaries, lengths, and CRCs.
- `mode3_header_table_compare` compares fixed and RC3-generated Setup Header bytes across all 176 Mode 3/3+ profiles and compares decoded PCM for a representative synthetic Mode 3+ stream.
- Four fixed/generated fixture decode tests cover `0x6751` and `0x6771` and compare against canonical PCM.
- The codec round-trip suite covers the six legacy WAVE modes, supported rates/channels/quality profiles; separate tests cover the FFmpeg bridge, MFT host activation, and CLI smoke behavior.
- Windows x64 experiment workflow [52491817302](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52491817302) passed all 9 CTest cases.

- The `mode12_header_oracle` test compares Mode 1 and Mode 2 generated headers against all 176 preserved original Mode 2/2+ profile entries. It also checks Mode 1's one-time in-band header emission and Mode 2's exact WAVEFORMATEX extra-data storage. Windows x64 run [52725926443](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52725926443) built the test and passed all 10 CTest cases. See [Mode 1/2 header oracle experiment](../development/MODE12-HEADER-ORACLE-EXPERIMENT.md).
- The experiment FFmpeg bridge fixture matrix decodes all six original compressed-WAVE fixtures and independently cross-checks the output against FFmpeg 9.1's native Vorbis decoder. It also encodes the canonical PCM source into all six modes, decodes the generated streams, and independently compares those outputs. Linux run [52727658206](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52727658206) passed 6/6 original-fixture comparisons and 6/6 generated-stream comparisons (529,200 frames each; max absolute difference 1 LSB). This is evidence for the tested 44.1 kHz stereo / quality-10 profile, not all 88 encoder profiles.

The experiment also contains a Mode 1 AVI header reconstruction test. That result must not be generalized to claim that the root DirectShow/FFmpeg products accept the original unindexed AVI layout. See [Mode 1 AVI analysis](../development/MODE1-AVI-MISSING-BOS-ANALYSIS.md).

**Coverage gap:** no complete, line-by-line specification coverage matrix exists yet for every original Vorbis.acm API path, format edge case, stream lifecycle, timing rule, and malformed-input behavior. Keep untested behavior marked unverified. Detailed technical conclusions belong in [legacy codec format behavior](../development/LEGACY-ACM-CODEC-FORMAT.md), [Vorbis setup and Mode 3 compatibility](../development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md), and their linked experiment records—not in this hand-off.

## Current product state

- The root MFT/CLI, DirectShow, and FFmpeg 9.1 source trees remain the RC3-based current product.
- The default Mode 3/3+ path continues to use the fixed RC3 profile table. The upstream-generated profile table remains isolated under `upstream/`.
- The optional external profile sidecar is implemented in `vorbis.exe` and the FFmpeg 9.1 adapter: it exports/imports the exact complete three-header Ogg-page bundle and bypasses table lookup only when explicitly selected. The sidecar is bounded to 1 MiB and has no table fallback. DirectShow and MFT do not expose this option.
- RC3 coupling arithmetic preserves legacy float behavior for normal finite sums and uses double recomputation only for zero, subnormal, or overflowing float sums. Packet/PCM comparison and numerical regression evidence is summarized in [CHMEMO](../development/CHMEMO.md) and this document's linked CI history.
- The next-release user-visible changes are maintained in [CHMEMO](../development/CHMEMO.md) and [CHANGELOG.md](../../CHANGELOG.md#unreleased). Documentation taxonomy and internal experiments are not release-note entries.

Historical product validation remains recorded in [upstream compatibility run 52451598138](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598138) and [coordinated product run 52451598141](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52451598141). These validate the listed test paths at their tested commits; they are not claims of validation for every later development commit.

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
- Documentation workflow [52727142446](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52727142446) passed for the experiment implementation commit `61b45efeffdf3229c52fe9fcc7d0f8b50c00f8b8`. This run preceded the latest workflow-only correction `a74b0bd92268c257533510c9746e69e0b52eaf5c`; the current status update will be checked by the next documentation run.
- The new experiment-only codec and cross-decoder tests changed files under `experiments/`; root current-product codec sources were not modified. The Windows x64 experiment CTest run [52725926443](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52725926443) passed 10/10. The Linux independent reference matrix passed in [52727658206](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52727658206).

## Next actions

1. Run and inspect the Windows x64 `mode12_header_oracle` result on the new implementation commit; investigate any profile mismatch rather than weakening the byte comparison.
2. Extend independent decoder-side fixture/PCM comparisons for Mode 1/2/3 and plus modes, separating original fixture evidence from same-implementation round trips.
3. Continue the specification-reproduction track with an explicit behavior-coverage matrix: original source/API behavior, observable input/output, controlled fixture/oracle, result, and unverified gaps. Keep detailed results in the owning experiment documents.
2. For each experiment conclusion, record its current-product disposition (adopted / not applicable / deferred / rejected) and link the exact product implementation and regression test. Do not infer adoption from experiment success.
3. Assess upstream changes independently; keep the RC3 product baseline until a deliberate migration decision and complete compatibility gate exist.
4. Obtain maintainer review/decision on Issue #38. Keep Issue #21 limited to the separate modern ACM DriverProc/ACM Manager design question.
5. Update this hand-off after the next material implementation or validation result. Keep detailed logs in their canonical documents and archive superseded hand-off snapshots under [history](../development/history/README.md).

## Superseded status record

The previous 41 KB status document is preserved verbatim as [PROJECT-STATUS-ARCHIVE-2026-12-30.md](../development/history/PROJECT-STATUS-ARCHIVE-2026-12-30.md). It contains the detailed Repair implementation diary and earlier status inventories; use it for historical context only, not as current operating guidance.
