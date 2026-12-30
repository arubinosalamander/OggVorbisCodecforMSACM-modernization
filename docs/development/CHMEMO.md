# Change Memo (CHMEMO)

Internal working notes for user-visible changes made after the most recent published release and intended for the next release.

This file is a development scratchpad, not a release changelog and not user-facing release documentation. Keep it updated during routine development on `development`.

## Working rules

- The baseline is the most recent successfully published GitHub Release, not the latest commit, draft release, release candidate, or existing CHANGELOG entry.
- Record only user-visible changes made after that baseline. Do not carry forward features, fixes, or limitations already documented in the previous release's CHANGELOG.
- Add or revise an entry when a code or product change affects users. Record the behavior, affected component, compatibility impact, and relevant limitation.
- Record only user-relevant outcomes. Do not turn this into a CI diary, commit list, task tracker, or record of repository-only maintenance.
- Entries may be provisional while implementation and validation are in progress. Mark uncertainty explicitly; do not present unverified behavior as established fact.
- At release-candidate preparation, compare the memo against the last published release tag and review the actual source diff. Use only confirmed post-release changes to prepare the new versioned entry in the root `CHANGELOG.md`.
- Keep the memo as the working record while the candidate is being validated and promoted. If validation fails or the candidate changes, update this memo first, then revise the candidate's `CHANGELOG.md` entry to match.
- Do not clear this memo merely because a validation run passed or a PR was merged. Clear its completed entries only after the coordinated GitHub Release has been successfully published and its final state has been checked against `CHANGELOG.md`.
- After completion, retain this file and its headings as an empty template for the next development cycle.

## Pending user-visible changes since the previous release

- **MFT/CLI and FFmpeg bridge — provisional:** The CLI and FFmpeg adapter support explicit Mode 3/3+ profile sidecar export/import. The sidecar contains the exact complete three-header Ogg-page bundle; importing it bypasses profile-table lookup. Default fixed-table behavior is unchanged. The same behavior is not exposed by DirectShow/MFT. The cross-product adapter validation completed successfully in workflow 52451598141; retain this entry for the next release review.
- **Standalone Repair utility — provisional / not shipped:** A separate `ovcm-repair` C++17 utility now has Mode 1 WAVE/classic AVI recovery and Mode 3 WAVE profile recovery source paths. It writes separate outputs and can export canonical profile sidecars; optional Mode 2 output preserves compressed audio data and all post-header auxiliary padding pages byte-for-byte. Repair workflow [52693154701](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52693154701) passed on Windows and Ubuntu (core 4/4; provider-enabled 10/10 each). The canonical 0x674f AVI/WAVE byte-comparison and real-file repair tests are active; the real 0x676f WAVE and AVI fixtures now pass Mode 1 parsing, Mode 2 output validation, and upstream decode/granule comparison. The Mode 1 parser validates and filters the complete Mode 1+ auxiliary padding logical stream, including sequential zero-length-packet pages after primary EOS; `fact` is advisory for plus input and normalized in Mode 2 output; the review batch treats the Mode 1+ `fact` count (9,792) as advisory against EOS granule (529,200), then normalizes it in Mode 2 output; this change passed the follow-up Repair CI matrix in workflow 52692086706. Real multi-stream AVI corpus validation, alternate classic AVI index conventions, and independent PCM comparison remain outstanding. The utility is not included in product packages and is not release-qualified.
- **Experimental Mode converter — prototype only / not shipped:** A separate experimental source prototype exists for Mode 2 → Mode 1. It is not wired into CMake, the build option remains guarded, and no compilation or runtime validation has been completed. Do not describe this conversion as available.

- **Output safety — provisional:** Repair output destinations are no longer replaced silently. Existing files require explicit `--overwrite`; source files remain read-only.

## Existing compatibility limitations (context only; not new changes)

- The six legacy OVCM WAVE tags and three separate Windows x64 products remain the release scope; the original ACM driver remains reference-only.
- Existing non-plus WAV duration/time-to-byte behavior in the Windows WAVE Parser remains a limitation. The DirectShow uninstall and installation-location changes do not address parser seeking or byte-position behavior.
- FFmpeg 9.1 AVI VBR random seeking remains a separate limitation from DirectShow graph seeking.



## Claude review follow-up status

- Mode 1+ parser validates and separates the serial-`0xffffffff` empty-packet stream, including pages after primary EOS; Mode 2 output retains those pages byte-for-byte in original order while keeping the primary decoder-facing audio view separate. The stale plus-mode `fact` count is advisory and output normalization targets the primary EOS granule.
- Mode 3 now uses RC3 as the default family, requires explicit `--source upstream --candidate N` for upstream, and requires explicit candidate selection plus `--allow-neighbor` for neighbor rates. The assessor reports structural consistency, not profile identity; automatic selection is restricted to a sole exact-rate RC3 candidate.
- Existing output paths are protected by default; explicit `--overwrite` is required.
- Review implementation commit `1ad42a0e60f89ed74529fe2b8c74e0313342bf70`; test-fix commit `505c88bfe597d68c31a684acc85bd459a0571ed5`; the auxiliary-page preservation follow-up in `3daaacb0cc92999b4d672d96ac4a35c8551bb79c` passed workflow 52692086706.
- `OVCM-repair/` is the corrected directory name. `experiments/` remains a distinct isolated product experiment tree with separate tag-gated release workflow.
- FAST_HYPOT/CodeQL follow-up is now implemented and verified on development; see the final section below.


## Verification update

Repair workflow [52690313073](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52690313073) passed Core 4/4 and RC3 + upstream provider-enabled 10/10 on Windows 2022 and Ubuntu after the review test fixes. The source tested was `505c88bfe597d68c31a684acc85bd459a0571ed5`. FAST_HYPOT/CodeQL behavior was subsequently addressed and verified; see the final section below.


## Verified Mode 1+ auxiliary-page preservation — 2026-12-30

Repair workflow [52692086706](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52692086706), testing source commit `3daaacb0cc92999b4d672d96ac4a35c8551bb79c`, passed all four Windows 2022/Ubuntu matrix jobs: core 4/4 and RC3 + upstream provider-enabled 10/10 on each platform. The real `0x676f` WAVE test verifies that all post-header Ogg pages (primary audio and auxiliary serial-`0xffffffff` padding) are retained byte-for-byte and in original order in Mode 2 `data`; the provider-enabled decode test feeds the complete data sequence and confirms upstream libvorbis ignores the auxiliary serial while decoding the primary stream. Mode 1+ `fact` is advisory and output is normalized to the primary EOS granule. This does not qualify the experimental converter or the Repair product for release.


## Real Mode 1+ AVI regression

The `0x676f` AVI fixture now passes Mode 1 parsing, Mode 2 WAVE construction/validation with exact data-page retention, and upstream libvorbis decode/granule comparison in workflow 52693154701. The plus-mode auxiliary stream is preserved in Mode 1+ WAVE-derived Mode 2 data; the AVI fixture's recovered indexed Ogg stream is likewise retained byte-for-byte. The Repair utility remains unshipped and not release-qualified.


## FAST_HYPOT float-preserving coupling fix — provisional / not shipped

- The Windows coupling calculation in both RC3 `psy.c` copies now preserves the legacy float arithmetic for normal finite sums and uses double recomputation only for zero, subnormal, or overflowing float sums. The two call sites are updated; `os.h` is unchanged.
- The MSVC A/B/C encode/decode matrix passed 120/120 exact packet-payload comparisons and 120/120 decoded-PCM comparisons for each pair. The numerical probe passed 83,521 boundary pairs and 500,000 deterministic random pairs.
- CodeQL, Product MFT CI, experiments codec CI, and the libvorbis ASan security regression passed. See `docs/project/PROJECT-STATUS.md` for exact run IDs.
- This is a development-branch source change only. It has not been merged to master or published in a release.
