# Mode 3 legacy profile repair utility

**Legacy ACM acceptance status:** all five supported Repair output paths, including Mode 3/3+ to Mode 2, passed decoding by the exact immutable legacy/vorbis.acm binary with common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340). This is representative 44.1-kHz stereo/profile-32 evidence, not exhaustive profile qualification. A successful candidate decode and matching Ogg granule establish structural consistency, not exact original profile identity. The legacy ACM has no private Mode 3 extension and reconstructs setup from the ordinary WAVEFORMATEX profile selector.

Tags: DES, SCP, TST | Owner: `OVCM-repair/mode3-repair/README.md` | Updated: 2026-12-31

**Status (2027-01-02):** profile discovery, table-indexed search, candidate assessment, canonical profile-bundle output, and optional packet-preserving Mode 2 WAVE output are implemented. The schema-3 corpus is generated from the exact immutable binary. All five supported Repair outputs passed immutable-ACM decode/common-prefix PCM checks in [run 53128841340](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53128841340); Repair CI and package validation passed in [runs 53299920075](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53299920075) and [53299920062](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/53299920062). This proves acceptance for the tested 44.1-kHz stereo/profile-32 corpus, not every profile or ambiguous Mode 3 source.

## Canonical profile-bundle interoperability

The input sidecar format is exactly the raw three-header Ogg-page bundle exported by `vorbis.exe --profile-out` and FFmpeg `-profile_out`. No conversion or private Repair wrapper is required. The common profile-bundle reader validates the same framing, CRC, header order, and format compatibility used by the existing `--profile-in` / `-profile_in` paths.

When Mode 3 Repair exports a selected profile, it writes this same byte representation so the result can be consumed by the existing CLI and FFmpeg external-profile decode options. When it creates Mode 2 WAVE, it embeds the bundle after the 8-byte legacy version prefix; that prefix is WAVE container metadata and is not written to the sidecar.

## Purpose

Recover the external Vorbis header bundle needed to decode legacy Mode 3/3+ WAVE files whose `WAVEFORMATEX::nAvgBytesPerSec` no longer identifies the profile used when the file was encoded.

The utility must preserve the source file and must never overwrite an existing file. Its default operation is **profile discovery and canonical profile-information output**. The recovered profile information is the canonical three-header Ogg-page bundle defined in `MODE3-EXTERNAL-PROFILE-EXPERIMENT.md`. Mode 2 WAVE reconstruction is requested only when the audio output option `-o OUTPUT.wav` is supplied; `-o` is the explicit trigger for audio output. Without `-o`, no Mode 2 WAVE is created. The profile output is controlled separately by `--output_profile DIRECTORY` (or `-op DIRECTORY`); when omitted, the profile is written under the input file's directory as `output_profile.vorbis`. An external profile may be supplied with `--input_profile FILE` (or `-ip FILE`), but only together with `-o`. `--input_profile` and `--output_profile` are mutually exclusive. A supplied profile must exist and pass complete profile-bundle framing, CRC, header-order, and format-compatibility validation before any output is created. The user-facing table selectors are `acm`/`v1` (aliases for the preserved 176-profile ACM table) and `v2` (the current upstream 88-profile table). `--table search` defaults to ACM/V1; `--table search acm` and `--table search v1` are equivalent; `--table search v2` selects V2; and `--table search ALL` searches both families. The internal provider name is not exposed as a CLI table name. `--candidate N` is a zero-based index in each selected table, not an index in a filtered result list. With `ALL`, a table that does not contain N is skipped; the search proceeds in the tables where N exists. Without `--candidate`, exact-rate matches are searched across the selected table(s); `--max-delta N` widens the search to all profiles within the specified average-byte-rate distance. `--allow-neighbor` requires `--candidate` and includes neighboring-rate profiles around that candidate, bounded by `--max-delta`. Decode/granule consistency must identify one unique candidate; ambiguity is an error. `--candidate N` is a zero-based selection. No overwrite option is provided: any existing destination, same-file input/output pair, or conflicting output paths cause an error before writing. The original Mode 3 source remains untouched.

## Product boundary and layout

- Product directory: `OVCM-repair/mode3-repair/`.
- Shared executable: `ovcm-repair.exe`, using the `mode3` subcommand.
- Mode 3 owns its implementation, tests, and documentation under this directory; the executable and common RIFF/Ogg infrastructure are owned by the `OVCM-repair/` root.
- Reuse shared codec/bridge and the existing RC3 and upstream profile-table data through supported library interfaces. Do not copy profile tables into a third independent implementation.
- `mode3_wave.*` parses the Mode 3/3+ WAVE tags, validates the 8-byte legacy version prefix, concatenates multiple `data` chunks, validates Ogg CRC/page sequence/serial/continuation/EOS, and records optional `fact` agreement without treating a mismatch as conclusive rejection. It does not yet decode audio.
- `mode3_profile_catalog.*` provides a validated in-memory catalog, exact-match precedence, bounded neighbor search, deterministic ordering, and byte-identical bundle deduplication with retained table provenance.
- `mode3_profile_tables_rc3.cpp` loads the preserved 176-entry RC3 table by invoking the existing `experiments/mf-transform/tools/generate_mode3_header_table.py` generator at CMake configure time. Enable it with `-DOVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON`; its focused cardinality test is included only in that configuration.
- `mode3_profile_tables_upstream.cpp` loads 88 profiles generated by the vendored upstream libvorbis. Enable it with `-DOVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON`; this builds the vendored libogg/libvorbis generator and includes a version/cardinality test.
- Both providers are opt-in so the standalone Repair core remains dependency-light. Enabling the upstream provider also compiles `mode3_profile_decode_upstream.cpp`, which decodes the complete Ogg data using a candidate's external profile and records decoded sample count, terminal-granule agreement, and `fact` agreement. Decoder success alone is not an exact-profile proof. The candidate assessor calls a candidate structurally consistent only when decoding succeeds and decoded sample count matches the terminal granule. `fact` is advisory. These checks do not prove setup identity and are not used to rank one candidate above another. A sole exact-rate ACM/V1 candidate may be selected automatically as a table-prior choice; multiple candidates, upstream candidates, and neighboring-rate candidates require explicit selection. V2 can be searched without a candidate index; neighboring-rate expansion around a selected index requires `--allow-neighbor --max-delta N`. It always leaves `exact_profile_proven=false` because Mode 3 packets do not carry an independent setup fingerprint.
- Do not change the default behavior or interfaces of `vorbis.exe`, MFT, DirectShow, or FFmpeg.
- Mode 3 Repair is an implemented component of the fourth product deliverable, `ovcm-repair-x64.zip`, alongside Mode 1 Repair and the separate Mode Converter executable. Its representative output acceptance against the immutable legacy ACM passed in run 53128841340; broader all-profile and real-file qualification remains tracked by Issue #77.

## Operating model

### Primary operation: recover and write the profile bundle

1. Open the input read-only and parse the RIFF/WAVE structure with strict bounds checks.
2. Confirm that the format is a supported legacy Mode 3/3+ WAVE variant. Reject other modes rather than guessing.
3. Collect all usable clues: format tag/version, sample rate, channel count, `nAvgBytesPerSec`, `data` length, optional `fact` sample count, and any additional validated format metadata.
4. Load the selected table family or families. The user-facing ACM/V1 family contains 176 profiles; V2 contains 88 profiles. `ALL` loads both. A candidate index outside one selected table's range skips that table, while an index outside every selected table is an error.
5. Search exact sample-rate/channel/average-rate matches first. Neighbor-rate candidates are never selected automatically; they require both `--allow-neighbor` and an explicit `--candidate`.
6. Decode candidates using the complete external header bundle and report decoder errors, decoded PCM sample count, terminal-granule agreement, and `fact` comparison. The latter is advisory and is not a profile-identity score.
7. The assessor reports only `structurally-consistent` when decoding succeeds and the decoded sample count matches the terminal granule. It does not rank candidates by duration clues. The CLI requires one unique structurally consistent result; multiple results are ambiguous and rejected. A table index explicitly selects that entry; without an index, exact-rate matches are searched by default, while `--max-delta N` broadens the search.
8. Write the selected complete three-header bundle as the primary output. Print candidate source, rate distance, decode result, sample count, granule/fact observations, and the explicit warning that decoder acceptance does not prove exact profile identity. Only when `-o OUTPUT.wav` is supplied, additionally create a Mode 2 WAVE with the same bundle in WAVEFORMATEX and the original compressed Ogg data pages unchanged.

The utility must not claim certainty merely because libvorbis accepts the headers or decodes packets. A sole ACM/V1 exact-rate candidate is only a conservative table-prior selection, not proof of exact profile identity. Mode 3 audio does not carry an independent setup-header fingerprint; a wrong but well-formed same-rate/channel profile can sometimes decode without a definitive error. Therefore `structurally-consistent` is not synonymous with correct profile identity, and explicit user selection remains necessary whenever the table/source/rate choice is not uniquely constrained.

### Optional Mode 2 conversion (`-o OUTPUT.wav`)

Mode 2 conversion is not performed by default. When explicitly requested:

- Preserve compressed audio packet bytes; do not decode/re-encode.
- Write the output WAVE with the corresponding Mode 2 WAVEFORMATEX extension containing the selected header bundle.
- Never overwrite the input. Require a distinct output path from both input and profile output.
- Validate the resulting RIFF sizes, WAVEFORMATEX extension, data chunk, and successful decode through the ordinary Mode 2 fixed/header path.
- If validation fails, retain the source and do not leave a partially written destination. Use temporary output and atomic replacement where supported.

The Mode 2 output is a new container/header representation around the original compressed audio, not a claim that the original file was Mode 2.

## Candidate search

Candidate search is staged rather than an unconditional brute-force sweep:

1. Filter by supported Mode 3/3+ tag, sample rate, and channel count.
2. Look up exact `nAvgBytesPerSec` keys in both table families.
3. If exact lookup is absent or ambiguous, consider adjacent profile entries in each compatible table, with a documented neighborhood bound.
4. Use full external-profile decode and terminal-granule agreement to assess candidates; keep table provenance visible. The active CLI loads ACM/V1 by default and loads upstream only when explicitly requested.
5. Expand the neighborhood only when the evidence remains inconclusive, and report every expansion.

Table identity is not assumed from the file. The CLI defaults to the ACM/V1 table; V2 is an explicit alternative, and `ALL` searches both. Candidate provenance is retained so the user can see which table supplied a candidate. A future table family should be addable through a provider interface without rewriting the scoring and WAVE parsing logic.

## Evidence and scoring rules

- Sample rate and channel count are hard compatibility filters.
- Format tag/version and structural validity are hard filters.
- Exact average-byte-rate match is strong lookup evidence, not conclusive proof.
- Neighboring average-byte-rate matches are weaker evidence; distance and table ordering must be visible.
- `data` length divided by average byte rate is only a rough duration clue and must not be treated as the authoritative media duration.
- `fact` sample count is advisory and may be absent or stale.
- Decoded PCM sample count is the primary duration evidence.
- Decoder success is necessary but not sufficient for candidate correctness.
- If two or more candidates pass structural-consistency checks, report ambiguity and do not write Mode 2 output automatically.

Do not silently infer a profile from compressed file length alone. Do not alter the input's average byte rate as a shortcut unless the selected profile has been independently validated and the operation is explicitly a metadata-only repair; metadata-only rewrite is not part of the initial product scope.

## CLI contract

The common command shape is:

```text
ovcm-repair -m MODE -i INPUT [ -o AUDIO-OUTPUT ] [OPTIONS]
```

Mode selection and input are explicit. The optional `-o` is reserved for an audio-file output; it never names a profile file.

### Mode 3 combinations

```text
ovcm-repair -m mode3 -i INPUT.wav
ovcm-repair -m mode3 -i INPUT.wav --output_profile DIRECTORY
ovcm-repair -m mode3 -i INPUT.wav -o OUTPUT.wav
ovcm-repair -m mode3 -i INPUT.wav -o OUTPUT.wav --input_profile PROFILE.vorbis
ovcm-repair -m mode3 -i INPUT.wav --table search
ovcm-repair -m mode3 -i INPUT.wav --table search ALL --max-delta N
ovcm-repair -m mode3 -i INPUT.wav --table search v2 --candidate N
```

- No `-o`, no `--input_profile`: discover a profile and write the canonical bundle to the default profile destination beside the input.
- `--output_profile DIRECTORY`: change the directory used for the recovered profile bundle. It does not request audio output.
- `-o OUTPUT.wav` without `--input_profile`: discover the profile, write the canonical profile bundle to its configured destination, and additionally create packet-preserving Mode 2 WAVE.
- `-o OUTPUT.wav` without `--input_profile`: use exact in-band headers when present, otherwise resolve through the legacy `nAvgBytesPerSec` profile selector; if ambiguous or unavailable, fail with a request for `--input_profile`.
- `-o OUTPUT.wav --input_profile PROFILE.vorbis`: validate and use the supplied profile to create packet-preserving Mode 2 WAVE. Do not also export a recovered profile.
- `--input_profile` without `-o` is an error. Supplying both `--input_profile` and `--output_profile` is an error. These rules make the audio-output trigger explicit and prevent input/output profile option confusion.

### Safety invariants

- There is no overwrite switch. Existing files and directories that would be replaced cause an error.
- Reject input/output paths that resolve to the same file, including aliases detectable through canonicalization or filesystem identity.
- Validate all inputs, profile bundles, candidate selection, destination paths, and destination nonexistence before creating any output.
- For multiple outputs, prepare temporary files and publish them only after all output content has been produced and validated. On failure, remove only temporary files created by this invocation; never remove or modify pre-existing files.
- A profile supplied through `--input_profile` must exist and pass full bundle validation (framing, page CRCs, header ordering, and compatibility with the input WAVE) before Mode 2 output is attempted. The sidecar is not mandatory when the in-band headers or legacy `nAvgBytesPerSec` selector already identify a unique profile.
- A valid profile proves structural validity and compatibility, not that it was the user's intended profile. Never reinterpret a successful profile input as a request to export a profile.
- Search mode disables `-o`. A successful search writes only the canonical profile bundle. A unique structurally consistent candidate is required; zero or multiple qualifying candidates are errors. `--candidate N` is zero-based within each selected table. `ALL` skips a table when N is outside that table's range. `--max-delta N` searches all profiles within the requested average-byte-rate distance; with `--candidate N`, it bounds neighboring candidates when `--allow-neighbor` is also supplied. Decode/granule agreement is not proof of exact setup identity.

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
5. Canonical profile-bundle output and ambiguity handling.
6. Optional `-o OUTPUT.wav` Mode 2 WAVE conversion with byte-preservation and decode verification. `--table search` rejects `-o` because search mode is profile-only.
7. Windows x64 packaging, security review, and release qualification as the fourth product.

No release/package integration should be added before phase 7 is complete and approved.

## Boundary with experimental conversion

Mode 3 Repair's normative operation is profile discovery and validation, canonical profile-bundle output, and packet-preserving Mode 2 WAVE reconstruction. The profile bundle and Mode 2 WAVE are both Repair outputs. The bundle remains interoperable with the existing CLI and FFmpeg external-profile paths.

General Mode 1/Mode 2/Mode 3 conversion in either direction belongs to the separate `OVCM-repair/mode-converter/` executable. Mode 3 Repair does not depend on the converter CLI; both executables share mode-neutral common modules.



## Current verification

The latest provider-enabled Repair matrix [52973210395](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52973210395) passed on Windows 2022 and Ubuntu. The profile-first CLI, table selectors, table-index bounds, and opt-in `-o` behavior are covered by the current integration tests. The real-fixture coverage retains checks for ACM/V1 profile assessment, exact compressed-data preservation, Mode 2 WAVEFORMATEX embedding when requested, full decode from the embedded profile bundle, canonical profile output, and source immutability. This is not yet a sweep of every legacy Mode 3 profile or every external sidecar compatibility combination.


## Review follow-up verification

Historical candidate-policy validation remains bounded to the checked-in fixtures. Structural consistency is distinct from exact profile identity; the sole-exact ACM/V1 auto-selection rule is a conservative table prior, not a guarantee. Broader profile/corpus qualification remains outstanding.


## Automatic-selection limitation: header integrity is not established

Mode 3 candidate matching does not validate every WAVE header field or prove that the original setup profile has been recovered. A user test changed `nAvgBytesPerSec` to 8000 and the prior implementation still selected an exact-rate RC3 table entry and wrote output. The CLI may select a sole exact-rate ACM/V1 table-prior candidate automatically. This behavior does not detect whether the metadata value itself is corrupt; treat the result as provisional evidence and independently verify important outputs. A successful decode and matching terminal granule still do not prove exact setup-profile identity.


## Module ownership

Mode 3-specific code owns Mode 3 WAVE interpretation, profile catalogs/providers, candidate search and decode assessment. RIFF parsing, Ogg validation, Vorbis header/profile-bundle handling, Mode 2 WAVE construction/validation, and safe file publication are shared modules. Mode 3 does not own the Mode 2 writer; it supplies validated metadata and the selected profile to the common builder in `common/mode2`.

## Legacy ACM compatibility qualification boundary

The preserved ACM's Mode 3 decoder reconstructs Mode 2/2+ setup from the ordinary WAVEFORMATEX fields, including `nAvgBytesPerSec`, using the historical nearest-profile lookup. Mode 3 files have no private profile extension; the Mode 2 output must write the selected legacy profile value into the ordinary `nAvgBytesPerSec` field.

The current candidate tests use decoder success and terminal-granule agreement to establish structural consistency. The implementation explicitly records that this does not prove exact setup identity. A sole exact-rate ACM/V1 candidate is a conservative table prior, not a proof. A neighboring-rate candidate, an ambiguous candidate set, or a file with an untrusted/normalized average rate must not be presented as recovered with certainty.

Completed representative test: Mode 2 outputs from all five supported Repair paths, including Mode 3/3+, were decoded by the exact immutable `legacy/vorbis.acm` through a process-local probe and passed common-prefix PCM checks in run 53128841340. This does not establish all-profile or arbitrary-file compatibility. See [the four-product compatibility matrix](../../docs/development/LEGACY-ACM-COMPATIBILITY-MATRIX.md) and [Issue #77](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/77).
