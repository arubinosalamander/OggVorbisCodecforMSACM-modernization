# Changelog policy

Tags: CHG, USR, REL, MNG | Owner: `docs/development/CHANGELOG-POLICY.md` | Updated: 2026-12-28

This document governs how the public `CHANGELOG.md` is written and maintained. It is contributor guidance, not part of the user-facing changelog. The public changelog is a forward-looking summary of user-visible changes expected in the next release, with dated version history retained for releases already made.

## Audience and responsibility

- `CHANGELOG.md` is the concise, user-facing record of changes by version.
- `docs/development/CHMEMO.md` is the internal working record for collecting user-visible changes during development.
- This document owns changelog editorial rules. Release lifecycle, promotion, validation, tagging, and publication gates remain in [RELEASE-DESIGN.md](../project/RELEASE-DESIGN.md) and [RELEASING.md](../../RELEASING.md).

Do not put editorial policy, workflow instructions, or internal process explanations in `CHANGELOG.md`.

## What belongs in CHANGELOG.md

Include changes that materially affect users, such as:

- New or removed capabilities and supported formats.
- Behavior changes and bug fixes.
- Security, reliability, and robustness improvements with user impact.
- Compatibility requirements, known limitations, and important deployment notes.

Exclude internal CI run diaries, cache statistics, branch management, implementation-only experiments, repository housekeeping, and unverified claims. Such details belong in the relevant engineering document, history record, or pull request.

## Entry structure and style

- Keep entries concise, factual, and understandable without knowledge of repository internals.
- Group changes under relevant headings. Use established labels such as `Added`, `Changed`, `Fixed`, `Removed`, `Security and robustness`, and `Compatibility and limitations`. Do not add empty categories merely to fill a template.
- Describe observable behavior and user impact rather than listing implementation steps.
- State compatibility boundaries precisely. Do not imply that testing one input shape, host, or component proves broader compatibility.
- Avoid repeating the same fact in multiple categories.
- Preserve the existing document's Markdown conventions and historical wording. Do not rewrite prior version entries as part of routine updates.

## Development section and version headings

- During ongoing development, collect the next release's user-visible changes under `## Unreleased`. Do not assign a version number or release date while they remain undecided.
- When preparing an actual release, determine the version according to the project's versioning decision, then replace `Unreleased` with the established version heading and date.
- For a prerelease, retain the established `(prerelease)` suffix used by the historical entries. Do not invent alternate status labels.
- Keep historical version headings and their dates unchanged. Do not retroactively rename a published version.
- Do not include ZIP filenames, asset inventories, download links, or GitHub Release publication metadata. Those belong on the GitHub Release page.
- Do not put validation progress or workflow state in the public changelog.

## Preparation and reconciliation

1. Maintain `CHMEMO.md` during development as changes and limitations become clear.
2. During development, keep the reviewed next-release summary under `## Unreleased` in `CHANGELOG.md` and synchronize it with CHMEMO.
3. At release preparation, the operator selects the version and date. Replace `Unreleased` with the versioned heading, then prepare the matching user-facing body in `.github/RELEASE_TEMPLATE.md`. The versioned CHANGELOG entry and completed Release body must be reviewed and explicitly approved before the promotion PR; both must be present in the candidate commit being validated. A successful check on an earlier commit does not validate later note changes.
4. If validation fails or candidate content changes, update CHMEMO and the Unreleased/versioned entry so both reflect the actual candidate.
5. After the release workflow and operator publication are complete, verify that the versioned changelog entry accurately describes the changes delivered. Release assets and publication metadata are managed on the GitHub Release page, not copied into CHANGELOG. Only then clear completed CHMEMO entries for the next development cycle.

For the mandatory sequence, approval boundaries, and recovery procedure, follow the release design and operator checklist linked above.
