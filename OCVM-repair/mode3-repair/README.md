# Mode 3 legacy profile repair utility

Tags: DES, SCP, TST | Owner: `OCVM-repair/mode3-repair/README.md` | Updated: 2026-12-30

**Status: profile catalog and opt-in product RC3 table provider implemented; upstream table provider, audio decode qualification, sidecar export, and CLI integration remain unimplemented.** This is one component of the proposed independent repair product. It is intentionally isolated from the existing MFT/CLI, DirectShow, and FFmpeg product trees. It must not be added to release packaging until the utility is implemented, independently tested, and explicitly qualified.

## Canonical profile-bundle interoperability

The input sidecar format is exactly the raw three-header Ogg-page bundle exported by `vorbis.exe --profile-out` and FFmpeg `-profile_out`. No conversion or private Repair wrapper is required. The common profile-bundle reader validates the same framing, CRC, header order, and format compatibility used by the existing `--profile-in` / `-profile_in` paths.

When Mode 3 Repair exports a selected profile, it writes this same byte representation so the result can be consumed by the existing CLI and FFmpeg external-profile decode options. When it creates Mode 2 WAVE, it embeds the bundle after the 8-byte legacy version prefix; that prefix is WAVE container metadata and is not written to the sidecar.

## Purpose

Recover the external Vorbis header bundle needed to decode legacy Mode 3/3+ WAVE files whose `WAVEFORMATEX::nAvgBytesPerSec` no longer identifies the profile used when the file was encoded.

The utility must preserve the source file. Its default operation is **profile discovery and external profile export**, not media conversion. Mode 2 conversion is an explicit secondary operation, available only after a candidate has been selected and validated.

## Product boundary and layout

- Product directory: `OCVM-repair/mode3-repair/`.
- Shared executable: `ovcm-repair.exe`, using the `mode3` subcommand.
- Mode 3 owns its implementation, tests, and documentation under this directory; the executable and common RIFF/Ogg infrastructure are owned by the `OCVM-repair/` root.
- Reuse shared codec/bridge and the existing RC3 and upstream profile-table data through supported library interfaces. Do not copy profile tables into a third independent implementation.
- `mode3_profile_catalog.*` provides a validated in-memory catalog, exact-match precedence, bounded neighbor search, deterministic ordering, and byte-identical bundle deduplication with retained table provenance.\n- `mode3_profile_tables_rc3.cpp` loads the preserved 176-entry RC3 table by invoking the existing `experiments/mf-transform/tools/generate_mode3_header_table.py` generator at CMake configure time. Enable it with `-DOVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON`; its focused cardinality test is included only in that configuration.\n- The provider is opt-in so the standalone Repair core remains dependency-light. It does not yet perform decoder qualification.
- Do not change the default behavior or interfaces of `vorbis.exe`, MFT, DirectShow, or FFmpeg.
- Treat this as a proposed fourth product only after implementation and qualification. Until then, existing three-product packaging and release workflows remain unchanged.

## Operating model

### Default: inspect and export a profile

1. Open the input read-only and parse the RIFF/WAVE structure with strict bounds checks.
2. Confirm that the format is a supported legacy Mode 3/3+ WAVE variant. Reject other modes rather than guessing.
3. Collect all usable clues: format tag/version, sample rate, channel count, `nAvgBytesPerSec`, `data` length, optional `fact` sample count, and any additional validated format metadata.
4. Search both supported profile-table families: product RC3 and vendored upstream libvorbis 1.3.7. Do not assume the tables have identical cardinality. The current product RC3 matrix contains 176 Mode 3/3+ combinations; the upstream matrix contains 88 profiles.
5. First retain exact metadata matches. If no unique candidate remains, expand to neighboring supported profile rates/quality entries, bounded by matching sample rate and channel count. Deduplicate byte-identical header bundles while retaining table provenance.
6. Rank candidates using the available clues, but never treat proximity of `nAvgBytesPerSec` alone as proof.
7. Validate candidates by initializing the external-profile decoder and decoding the complete stream. Record decoder errors, decoded PCM sample count, terminal/granule behavior, and comparison with `fact` when present. Treat duration inferred from compressed input size as weak evidence; decoded PCM sample count is the primary duration measure.
8. If one candidate is sufficiently supported, export its complete three-header Ogg-page bundle using the same representation accepted by the existing `--profile-in` path. If multiple candidates remain plausible, require explicit selection or export separate candidate sidecars. Never silently choose an ambiguous candidate.
9. Print a report containing the chosen/remaining candidate(s), source table, rate distance, format match, decode result, decoded sample count, `fact` comparison, and confidence/reason codes.

The utility must not claim certainty merely because libvorbis accepts the headers or decodes packets. Mode 3 audio does not carry an independent setup-header fingerprint; a wrong but well-formed same-rate/channel profile can sometimes decode without a definitive error. Candidate scoring therefore reports evidence and ambiguity instead of asserting perfect identification.

### Optional: convert to Mode 2

Mode 2 conversion is explicitly opt-in (proposed option: `--convert-mode2`) and requires a selected candidate that passed validation.

- Preserve compressed audio packet bytes; do not decode/re-encode.
- Write a new WAVE file with the corresponding Mode 2 WAVEFORMATEX extension containing the selected header bundle.
- Never overwrite the input. Require a distinct output path.
- Validate the resulting RIFF sizes, WAVEFORMATEX extension, data chunk, and successful decode through the ordinary Mode 2 fixed/header path.
- Keep the exported Mode 3 sidecar as the default deliverable even when conversion is requested, unless a later explicit option says otherwise.
- If validation fails, retain the source and sidecar; do not leave a partially written destination. Use temporary output and atomic replacement where supported.

The Mode 2 output is a new container/header representation around the original compressed audio, not a claim that the original file was Mode 2.

## Candidate search

Candidate search is staged rather than an unconditional brute-force sweep:

1. Filter by supported Mode 3/3+ tag, sample rate, and channel count.
2. Look up exact `nAvgBytesPerSec` keys in both table families.
3. If exact lookup is absent or ambiguous, consider adjacent profile entries in each compatible table, with a documented neighborhood bound.
4. Use file-level clues and full decode validation to rank remaining candidates.
5. Expand the neighborhood only when the evidence remains inconclusive, and report every expansion.

Table identity is not assumed from the file. RC3 and upstream candidates are both considered until evidence excludes one. The implementation must retain provenance so the user can see which table supplied a candidate. A future table family should be addable through a provider interface without rewriting the scoring and WAVE parsing logic.

## Evidence and scoring rules

- Sample rate and channel count are hard compatibility filters.
- Format tag/version and structural validity are hard filters.
- Exact average-byte-rate match is strong lookup evidence, not conclusive proof.
- Neighboring average-byte-rate matches are weaker evidence; distance and table ordering must be visible.
- `data` length divided by average byte rate is only a rough duration clue and must not be treated as the authoritative media duration.
- `fact` sample count is useful corroborating evidence but may be absent or stale.
- Decoded PCM sample count is the primary duration evidence.
- Decoder success is necessary but not sufficient for candidate correctness.
- If two candidates produce indistinguishable validation evidence, report ambiguity and do not auto-convert.

Do not silently infer a profile from compressed file length alone. Do not alter the input's average byte rate as a shortcut unless the selected profile has been independently validated and the operation is explicitly a metadata-only repair; metadata-only rewrite is not part of the initial product scope.

## Proposed CLI shape

Exact spelling is provisional; behavior and safety invariants are normative.

```text
ovcm-repair.exe mode3 inspect INPUT.wav
ovcm-repair.exe mode3 inspect INPUT.wav --profile-out OUTPUT.vorbis
ovcm-repair.exe mode3 inspect INPUT.wav --candidate N --profile-out OUTPUT.vorbis
ovcm-repair.exe mode3 inspect INPUT.wav --list-candidates
ovcm-repair.exe mode3 inspect INPUT.wav --candidate N --convert-mode2 OUTPUT.wav
```

The default command should produce a report and, when a single candidate is selected by the documented policy, export the profile sidecar. Candidate numbering must be stable within one report and include table provenance. Do not silently overwrite sidecars or converted outputs.

## Initial test plan

- Valid Mode 3 and 3+ fixtures for both table families, all supported sample rates/channel counts represented by the fixture corpus.
- Exact-key match, non-key requested average, and neighbor-profile recovery.
- Files whose table family is unknown but whose profile is present in one of the two tables.
- Same-format ambiguous candidates and deliberately wrong same-rate/channel sidecars.
- Missing, malformed, truncated, oversized, inconsistent RIFF chunks, duplicate/overlapping chunks, and integer-overflow boundaries.
- Missing/stale/valid `fact` chunks and disagreement between `fact`, compressed-size estimate, and decoded PCM sample count.
- Truncated/corrupt audio packets, decoder errors, and files with trailing bytes.
- Profile export byte-for-byte validation and external-profile decode parity.
- Mode 2 conversion preserves compressed packet bytes, decodes successfully, and leaves the source byte-identical.
- Failure injection during sidecar and converted-WAVE writes; no partial destination may be reported as success.
- Regression proof that the existing three products and their default paths are unchanged.

## Implementation phases

1. WAVE/RIFF parser and read-only inspection/report.
2. Table-provider abstraction for RC3 and upstream profile families.
3. Exact and neighboring candidate enumeration with provenance.
4. External-profile candidate decode and evidence scoring.
5. Default sidecar export and ambiguity handling.
6. Explicit Mode 2 conversion with byte-preservation and decode verification.
7. Windows x64 packaging, security review, and release qualification as the fourth product.

No release/package integration should be added before phase 7 is complete and approved.

## Boundary with experimental conversion

Mode 3 Repair's normative operation remains profile discovery, validation, and export of the canonical external profile bundle. Its explicit optional Mode 2 reconstruction remains part of the repair workflow because it directly produces a usable repaired file from a validated candidate.

General Mode1/Mode2/Mode3 conversion in either direction belongs to the independent experimental converter under `OCVM-repair/experimental/mode-converter/`. Mode 3 Repair must not depend on that module. Disabling or deleting the experimental converter must leave Mode 3 Repair buildable and fully testable.

