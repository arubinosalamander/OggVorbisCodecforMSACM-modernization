# Mode 3 profile identity and fixed-table lifecycle proposal

Tags: DES, SCP, EXP | Owner: `docs/development/MODE3-PROFILE-IDENTITY-AND-TABLE-LIFECYCLE.md` | Updated: 2026-12-30

**Status: agreed architecture; implementation partial on `development`.** The current product uses the fixed RC3-derived Mode 3/3+ header table as its normal compatibility path and retains `OVCM_MODE3_USE_DYNAMIC_HEADERS=ON` as a separate development/validation option. The upstream successor maintains a distinct current-libvorbis-generated table by default and a separately selectable RC3 compatibility table. Table generations are to be immutable and identified explicitly; decoding resolves the matching generation by checking the identifier together with the file's format/header data. Known future generations can be added without reinterpreting older files. The full on-disk identifier and automatic decode-time classification still require implementation and end-to-end tests.

> **Separate experimental direction (2026-12-30):** The external-profile sidecar is an optional file-I/O path, not a replacement for fixed-table lookup or generation identity. It carries one exact complete three-header bundle and bypasses table lookup only when explicitly requested. See [MODE3-EXTERNAL-PROFILE-EXPERIMENT.md](MODE3-EXTERNAL-PROFILE-EXPERIMENT.md). DirectShow and MFT remain on their normal table paths. This does not alter the implemented RC3 product table or the upstream-generated default table.

## Historical problem statement

Mode 3 deliberately omits the Vorbis header packets from each compressed stream to avoid repeating several kilobytes of header/setup data across many short samples. The decoder must therefore reconstruct the setup that was used by the encoder.

The legacy implementation achieves this by selecting a profile from the ACM format and using the decoder's embedded `dump.inl` data. This gives deterministic legacy behavior, but ties the available profile set to the historical RC3-era table.

Unrestricted dynamic setup generation is more flexible, but encoder and decoder must independently arrive at a compatible setup. Small changes to profile-selection or setup-generation behavior can change the generated setup, even without a major Vorbis release. Assigning a new permanent identifier and maintaining a fixed table for every minor variation would create unnecessary table and identifier proliferation.

## Proposed policy

Use **versioned profile identifiers plus immutable fixed tables**, while retaining a dynamic-generation path for experiments and future profile discovery.

The fixed-table catalog should change deliberately, not track every upstream implementation change:

- Keep the existing RC3 table as the legacy compatibility generation.
- Create the first new table from the profile selection and setup generation of the latest available Vorbis implementation at the time this proposal is adopted (reference date: 2026-12-30).
- Add a new table generation only for a major Vorbis generation change or a material change to profile selection/setup generation that is worth adopting.
- Do not create a new table merely because of a minor implementation change or a small variation in profile-selection behavior.
- Once published, treat a table generation and its profile definitions as immutable. Preserve older generations for decoding existing files.

This is a compatibility policy, not a prediction that upstream Vorbis will or will not change. The expected long interval between meaningful upstream changes makes a deliberately curated table practical.

## Identifier behavior

The exact binary representation and container storage location remain implementation decisions; the semantic contract is agreed. The identifier names an immutable table generation, and the decoder must validate the identifier against the media's format/header data before selecting a table. The resolution policy is:

| File metadata | Decoder table selection |
|---|---|
| No identifier (legacy file) | Apply the explicit legacy rule: RC3 table, after checking that the file data is consistent with the legacy format contract |
| Explicit RC3 generation identifier | RC3 table, with format/header-data validation |
| Explicit identifier for the current upstream generation | Current-upstream table, with format/header-data validation |
| Explicit identifier for another known generation | The immutable table assigned to that generation, with format/header-data validation |
| Unknown identifier, or identifier/data contradiction | Report unsupported or invalid format; do not silently substitute another generation |

Treating an absent identifier as RC3 is a backward-compatibility rule. It is distinct from treating an unknown, non-empty identifier as RC3: the latter could decode with the wrong setup and must not happen silently.

The identifier must identify a stable Mode 3 setup-table generation, not merely copy the upstream Vorbis library's version string. The decoder also checks profile/format fields and setup/header data (including a canonical digest where the container permits it) so a stale, malformed, or contradictory identity cannot select the wrong table. A library version/build value is provenance, not by itself a generation identity.

## Fixed-table operation and generation selection

The fixed-table architecture is the default. Dynamic setup/header generation is a separate opt-in development and validation path; it must not silently replace fixed-table behavior. The current product's RC3 fixed table and the upstream successor's current-libvorbis table are separate immutable generations. The upstream decoder/adapter must be able to select the RC3 compatibility generation when requested and resolve a file's generation identity during normal decoding.

### Fixed-table path

- The current product decoder uses the fixed RC3 table generated from `dump.inl` by default.
- The fixed table covers all 176 Mode 3/3+ profile combinations.
- The current encoder continues to use the RC3 encoder's profile selection and setup generation; the fixed table is currently a decoder-side source of setup headers.
- There is no file identifier yet. The product currently assumes RC3 for Mode 3/3+ files.

### Dynamic path

- The current product decoder can bypass the fixed RC3 table with `OVCM_MODE3_USE_DYNAMIC_HEADERS=ON` and generate setup headers through the linked RC3 encoder.
- This option is intended for comparison tests. It does not automatically guarantee cross-version compatibility.
- The upstream workspace generates a fixed 88-profile table from its vendored libvorbis 1.3.7 source at build time; this is the default upstream generation.
- The RC3 table remains a distinct compatibility generation and must be selectable rather than conflated with the upstream table.
- The file-generation identifier and automatic decode-time identity/data validation are agreed requirements, but are not yet proven implemented end-to-end.

## Deferred identifier assignment for dynamically encoded files

A dynamically encoded file may initially carry a **provisional/unassigned identifier** rather than claiming membership in a released fixed-table generation.

Alongside that provisional state, store sufficient provenance to identify the generated setup later. Candidate fields include:

- Vorbis implementation/version and build identity;
- profile-selection inputs, including channel count, sample rate, quality/bitrate-related format fields, and any other inputs that affect selection;
- profile-selection/generator algorithm revision;
- a digest of the actual generated Vorbis Setup Header (and, where useful, the complete generated header set);
- a metadata schema revision.

The setup digest is an important verification aid: version and nominal settings alone may not uniquely identify the generated setup. It is not itself a replacement for the decoder's ability to reconstruct that setup.

A future **identifier-assignment utility** would:

1. Read the provisional metadata and setup digest.
2. Match the recorded inputs/provenance against the catalog of released fixed-table generations.
3. Verify that the candidate table entry reproduces the required setup compatibility (preferably by regenerating and comparing the canonical setup data, not by trusting a version string alone).
4. If exactly one released generation/profile is a verified match, write only that generation/profile identifier into the file.
5. If no match or more than one ambiguous match exists, leave the file provisional and report the reason. Assigning RC3 is appropriate only when RC3 compatibility has actually been established; an arbitrary failed lookup is not proof of RC3 compatibility.

This permits files created before a new fixed-table generation is formally assigned to be classified later, without re-encoding their audio payload.

The utility's ability to update only the identifier depends on the eventual container metadata design. The identifier field must have reserved capacity or be stored in a metadata structure that can be safely rewritten. In-place edits must not invalidate RIFF/AVI chunk sizes, offsets, indexes, or checksums; otherwise the tool must perform a safe container rewrite while preserving payload bytes.

## Candidate workflow for a new generation

1. Build the current Vorbis implementation and run the dynamic profile-selection path.
2. Enumerate the supported input/profile space and generate setup/header reference data.
3. Record provenance and setup digests for every candidate.
4. Compare candidate profiles against existing generations. Do not create a new generation for changes that do not warrant a new compatibility contract.
5. Evaluate meaningful changes with encode/decode tests and quality/bitrate measurements.
6. If adopted, assign a new generation identifier, freeze its profile catalog, and add regression vectors.
7. Keep the previous generations available to decode older files.
8. Run the identifier-assignment utility against provisional files where an exact, verified match exists.

## Required validation

Before implementation or format adoption, define tests for:

- Legacy files without identifiers selecting RC3.
- Explicit RC3 identifiers selecting exactly the same RC3 table entries.
- Each known generation selecting its own immutable table.
- Unknown explicit identifiers failing clearly rather than silently falling back.
- Fixed encoder + fixed decoder round trips for every supported profile.
- Dynamic encoder + dynamic decoder using matching generator provenance.
- Fixed/dynamic cross-combinations, including expected rejection when setups differ.
- Setup digest stability and mismatch detection.
- Identifier assignment for exact matches, no matches, and ambiguous matches.
- Metadata-only identifier updates preserving compressed audio payload bytes and container integrity.
- Backward compatibility of existing Mode 3 and Mode 3+ files.

The 176-combination RC3 header/PCM comparison now validates both the fixed RC3 table and the opt-in dynamic RC3 path, including decoded PCM equality. The upstream 88-profile table is separately generated and checked against the current upstream encoder and synthesis decoder. These tests do not validate file-generation identifiers, arbitrary dynamic cross-version decoding, or the proposed identifier-assignment workflow.

## Open design decisions

- Identifier width, namespace, and binary/text representation.
- Exact identifier width/namespace/encoding and container-specific storage location (WAVEFORMATEX extension, RIFF chunk, or another safe metadata location).
- How the decoder validates the identifier against the available file data and setup/header digest without breaking WAVE and AVI layouts.
- Exact canonicalization and digest scope for setup compatibility.
- How the decoder obtains the exact dynamic generator implementation when decoding provisional files created by another build.
- Whether the dynamic path is exposed in production builds, test builds only, or both.
- Policy for a provisional file whose provenance cannot be matched to any released table. The safe default is to leave it unassigned and report unsupported rather than guess.

## Related design and evidence

- [Vorbis encoder setup generation and Mode 3 compatibility](VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md) — RC3 versus current upstream setup generation, the legacy dump, and existing comparison evidence.
- [Legacy ACM codec and WAVE format behavior](LEGACY-ACM-CODEC-FORMAT.md) — original profile selection and Mode 3 header reconstruction.
