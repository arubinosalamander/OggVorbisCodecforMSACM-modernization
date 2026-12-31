# Changelog policy

Tags: CHG, USR, REL, MNG | Owner: `docs/development/CHANGELOG-POLICY.md` | Updated: 2026-12-31

This document defines the distinct purposes and update rules for the internal development memo and the public, versioned changelog.

## Document responsibilities

- `docs/development/CHMEMO.md` is the sole working record for user-visible changes accumulated during development after the latest published Release. Update it as changes are implemented, clarified, or validated. It may contain provisional status, compatibility notes, limitations, and links to technical evidence.
- Root `CHANGELOG.md` is the user-facing release history. It is not a development log, task tracker, or mirror of CHMEMO.
- Do not synchronize, duplicate, or continuously copy CHMEMO entries into CHANGELOG. Do not update CHANGELOG merely because a development change or validation has occurred.
- At release preparation, use CHMEMO, the actual source diff, and the latest published tag as inputs to compose the user-facing entry for the selected release. This is a deliberate editorial step, not automatic synchronization.

## What belongs in CHANGELOG.md

Include concise, confirmed changes that materially affect users: capabilities, supported formats, observable behavior, bug fixes, security/reliability improvements, compatibility requirements, known limitations, and deployment notes.

Exclude internal CI run diaries, workflow state, cache statistics, branch management, implementation-only experiments, repository housekeeping, and unverified claims. Keep detailed evidence in the relevant engineering document or `PROJECT-STATUS.md`.

## Entry structure and style

- Keep entries concise, factual, and understandable without repository-internal knowledge.
- Group changes under relevant headings such as `Added`, `Changed`, `Fixed`, `Removed`, `Security and robustness`, and `Compatibility and limitations`.
- Describe observable behavior and user impact, not implementation steps.
- State compatibility boundaries precisely; do not imply broader compatibility than the evidence supports.
- Avoid duplication between categories.
- Preserve historical Markdown conventions and wording. Do not rewrite published version entries during routine development.

## Development and release-preparation rules

1. During development, record and maintain all candidate user-visible changes in CHMEMO. Keep technical evidence in its owning document or `PROJECT-STATUS.md`.
2. Do not add development entries to CHANGELOG. The existing historical release entries remain untouched. An empty `## [Unreleased]` heading may remain as a placeholder, but it must not be populated as a running development summary.
3. The next release version is **v0.2.0**, as selected by the operator. Record that target explicitly in CHMEMO and in release-preparation tracking. Do not describe the version as undecided or substitute `Unreleased` for the known target.
4. When release preparation is explicitly started, review CHMEMO against the actual source diff and latest published Release. Compose the v0.2.0 CHANGELOG entry from confirmed, user-facing changes only. Do not copy internal validation history or every CHMEMO detail.
5. Prepare the matching user-facing body in `.github/RELEASE_TEMPLATE.md`. The `## 更新内容` section must accurately reflect the versioned CHANGELOG entry and appear before `## ダウンロード`. Remove placeholders, examples, empty bullets, and inapplicable headings.
6. Obtain the operator's explicit approval of the versioned CHANGELOG entry, Release body, and title before the promotion PR. Both approved documents must be present in the candidate commit that receives required PR validation.
7. If candidate content changes or validation fails, retain CHMEMO and revise the candidate release documents only as part of the release-preparation process. Never clear CHMEMO on a failed or unpublished candidate.
8. After the tag-triggered workflow succeeds and the operator publishes the Release, verify the published version, body, and assets. Only then clear completed CHMEMO entries, retaining its headings as an empty template.

## Version headings

- The selected next release is `v0.2.0`. During development, this target belongs in CHMEMO; CHANGELOG remains historical until release preparation.
- At release preparation, create the versioned heading using the established convention, including the date and `(prerelease)` suffix when applicable.
- Keep historical version headings and dates unchanged. Never retroactively rename a published version.
- Do not include ZIP filenames, asset inventories, download links, or GitHub Release publication metadata in CHANGELOG; those belong on the GitHub Release page.

For release lifecycle, promotion, validation, tagging, publication, and approval gates, follow [RELEASE-DESIGN.md](../project/RELEASE-DESIGN.md) and [RELEASING.md](../../RELEASING.md).
