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

- **MFT/CLI and FFmpeg bridge — provisional:** Mode 3/3+ decoding now has an explicit CMake compatibility switch for embedded legacy fixed-header data. The default is OFF, so normal product decoding reconstructs headers through the active encoder/profile path; opt-in behavior remains available for controlled compatibility checks. Validation is pending.

## Existing compatibility limitations (context only; not new changes)

- The six legacy OVCM WAVE tags and three separate Windows x64 products remain the release scope; the original ACM driver remains reference-only.
- Existing non-plus WAV duration/time-to-byte behavior in the Windows WAVE Parser remains a limitation. The DirectShow uninstall and installation-location changes do not address parser seeking or byte-position behavior.
- FFmpeg 9.1 AVI VBR random seeking remains a separate limitation from DirectShow graph seeking.

