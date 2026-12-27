# Changelog policy

Tags: CHG, USR, REL, MNG | Owner: `docs/development/CHANGELOG-POLICY.md` | Updated: 2026-12-28

This document governs how the public `CHANGELOG.md` is written and maintained. It is contributor guidance, not part of the user-facing changelog.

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
- Release assets and publication facts, but only after they have been verified.

Exclude internal CI run diaries, cache statistics, branch management, implementation-only experiments, repository housekeeping, and unverified claims. Such details belong in the relevant engineering document, history record, or pull request.

## Entry structure and style

- Keep entries concise, factual, and understandable without knowledge of repository internals.
- Group changes under relevant headings. Use established labels such as `Added`, `Changed`, `Fixed`, `Removed`, `Security and robustness`, and `Compatibility and limitations`. Do not add empty categories merely to fill a template.
- Describe observable behavior and user impact rather than listing implementation steps.
- State compatibility boundaries precisely. Do not imply that testing one input shape, host, or component proves broader compatibility.
- Avoid repeating the same fact in multiple categories.
- Preserve the existing document's Markdown conventions and historical wording. Do not rewrite prior version entries as part of routine updates.

## Version headings and release status

- Use the established heading form: `## [vX.Y.Z] — YYYY-MM-DD (prerelease)` while the version is a prerelease.
- Keep the `(prerelease)` marker consistent with the existing version history. Do not invent alternate labels such as `release candidate; unpublished`.
- The version heading describes the version and its status; do not put validation progress or workflow state there.
- Do not describe CI artifacts as published release assets. List assets or link a GitHub Release only after verifying the actual Release and its contents.
- Update the date, prerelease status, tag, release notes, and asset list only to match verified GitHub Release facts.

## Preparation and reconciliation

1. Maintain `CHMEMO.md` during development as changes and limitations become clear.
2. Before candidate validation and promotion-PR creation, review CHMEMO and transfer the complete user-relevant summary into the appropriate versioned section of `CHANGELOG.md`.
3. Ensure the candidate entry is included in the exact commit being validated. A successful check on an earlier commit does not validate a later changelog update.
4. If validation fails or candidate content changes, update CHMEMO and revise the candidate entry so both reflect the actual candidate.
5. After the release workflow and operator publication are complete, reconcile the changelog against the live GitHub Release. Only then clear completed CHMEMO entries for the next development cycle.

For the mandatory sequence, approval boundaries, and recovery procedure, follow the release design and operator checklist linked above.
