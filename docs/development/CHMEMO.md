# Change Memo (CHMEMO)

Internal working notes for user-visible changes being developed for the next coordinated release.

This file is a development scratchpad, not a release changelog and not user-facing release documentation. Keep it updated during routine development on `development`.

## Working rules

- Add or revise an entry when a code or product change affects users. Record the behavior, affected component, compatibility impact, and relevant limitation.
- Record only user-relevant outcomes. Do not turn this into a CI diary, commit list, task tracker, or record of repository-only maintenance.
- Entries may be provisional while implementation and validation are in progress. Mark uncertainty explicitly; do not present unverified behavior as established fact.
- At release-candidate preparation, review the accumulated entries and use them to prepare the versioned entry in the root `CHANGELOG.md`.
- Keep the memo as the source working record while the candidate is being validated and promoted. If validation fails or the candidate changes, update this memo first, then revise the candidate's `CHANGELOG.md` entry to match the current candidate.
- Do not clear this memo merely because a validation run passed or a PR was merged. Clear its completed entries only after the coordinated GitHub Release has been successfully published and its final state has been checked against `CHANGELOG.md`.
- After completion, retain this file and its headings as an empty template for the next development cycle.

## Pending user-visible changes

### Media Foundation Transform
- An empty end-of-stream drain now resets the ended encoder/decoder and stream timing state immediately. A subsequent stream can begin without a separate FLUSH.
- Scope: MFT lifecycle/reuse after drain. This does not change the supported codec formats.

### DirectShow
- The DirectShow uninstall script now unregisters both filters instead of registering them again. The package README recommends a protected location under `%ProgramFiles%` so standard users cannot replace registered DLLs.
- Decoder reset exceptions during a seek/segment transition are caught. Decoder state is cleared and the filter reports an invalid-format error rather than allowing the exception to escape.
- This is failure handling, not a fix for upstream splitter/parser seek positioning.

### FFmpeg 9.1 OVCM encoder
- Padding-only and granule-less pages retain the last emitted audio granule as a zero-duration timestamp.
- Padding pages (non-audio logical stream) are ignored when finding the last audio granule, preventing the encoder packet timeline from moving backward.

### libvorbis and bundled VQ utilities
- Vorbis setup-header parsing rejects codebooks with `dim=0` before maptype-specific processing. This prevents a maptype-1 quantval loop from hanging and avoids zero-dimension arithmetic in residue decoding. Regression coverage includes maptype 0 and maptype 1; broader malformed floor/residue/map coverage remains separate.
- Bitrate-management setup now checks allocation-size arithmetic, allocation results, and stack bounds, and reports initialization failure cleanly.
- Vorbis setup cleanup validates type indices and partially initialized parameters before dispatching cleanup functions.
- Codebook/residue vector-quantization utilities validate input dimensions/counts and allocation sizes, handle empty input, and use heap allocations with explicit failure checks instead of unbounded stack allocations.
- These are robustness/security hardening changes; do not claim that every malformed-input case is eliminated.

## Compatibility, limitations, and migration notes

- The six legacy OVCM WAVE tags and three separate Windows x64 products remain the release scope; the original ACM driver remains reference-only.
- Existing non-plus WAV duration/time-to-byte behavior in the Windows WAVE Parser remains a limitation. DirectShow decoder reset handling cannot correct an upstream parser's incorrect byte offset.
- FFmpeg 9.1 AVI VBR random seeking remains a separate limitation from DirectShow graph seeking.
- v0.1.2 is a release candidate only. Final package outputs, validation, tag, and release metadata have not yet been verified for this candidate.
