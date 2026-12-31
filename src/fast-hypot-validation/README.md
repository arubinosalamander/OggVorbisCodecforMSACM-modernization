# FAST_HYPOT validation harness

This is a non-product validation harness. It does not modify the product psy.c,
the experiments psy.c, or either os.h file during its test run.

## A/B/C definitions

- **A**: libogg/libvorbis source trees from immutable tag v0.1.2
  (f84ae3c920b79d928769d02c43efba63f64ddb03).
- **B**: current development libogg/libvorbis source trees.
- **C**: a temporary copy of B with the proposed couple_hypot candidate
  applied. If B already contains the exact candidate, the patcher verifies it
  and leaves the temporary copy unchanged.

All three variants are configured using the same current mf-transform CMake
project, x64 generator, Release configuration, and its existing rc3.cmake
source-copy/OS-header handling. The harness builds only the vorbis_cli target.
It does not use a prebuilt codec library.

The candidate helper preserves the original Windows float sum and square-root
path when the sum is a normal finite float. It recomputes in double only when
the float sum is subnormal, zero, or overflows. The non-Windows branch retains
the hypot(double, double) behavior.

## Test matrix

Four stereo PCM sources are used: the repository input.wav, plus generated
transient-heavy, high-level, and low-level fixtures. Each is encoded and
decoded with all six legacy modes (1, 2, 3, 1p, 2p, 3p) at quality indices
0, 1, 5, 8, and 10 (120 cases per variant).

The packet comparator parses each compressed WAVE data chunk as Ogg pages and
compares complete packet payload bytes grouped by logical-stream first-seen
order. It also records a SHA-256 of the raw Ogg data chunk, so page-level
container differences remain visible separately from packet differences.

For each encoded file, the matching A/B/C executable also decodes it to PCM.
The comparator checks exact decoded PCM data-chunk bytes across variants and
records the first differing byte offset and hashes. This is cross-build PCM
parity, not a claim that lossy decoded PCM equals the original source PCM.

The MSVC numerical probe checks the exact helper implementation against its
expected float-path/double-fallback expression for an exponent boundary grid
and 500,000 deterministic random pairs.

## Interpretation and known confounders

The v0.1.2-to-development libvorbis source delta includes other explicit
numeric conversions outside the two FAST_HYPOT call sites. It touches
analysis.c, floor0.c, floor1.c, lpc.c, lsp.c, additional expressions in psy.c,
scales.h, and vorbisenc.c, as well as a codebook security guard. Therefore,
A-vs-B and A-vs-C are historical comparisons, not isolated measurements of
the FAST_HYPOT change.

B-vs-C is the direct test of the proposed helper before it is adopted. After
the candidate is present in B, C verifies that the temporary-copy patcher
recognizes the exact implementation and keeps the candidate source identical.

- **A = C** across the matrix supports that the candidate restores the
  v0.1.2 packet output for the tested corpus.
- **A != B and A = C** indicates the candidate removes the observed
  development-vs-baseline difference for those cases.
- **A != C** requires considering the other source changes listed above;
  it does not by itself reject the helper.
- **B = C** means the candidate did not alter packet payloads for those cases.
  This is not a failure; it is evidence that the tested inputs did not expose
  a bitstream difference.
- **B != C** identifies a candidate-related packet difference for that case;
  inspect its first differing packet and compare with A.
- PCM parity is evaluated independently. Identical packet payloads do not
  guarantee identical decoded PCM if decoder implementation changes.

A successful workflow run means the three builds, 120 encode/decode cases per
variant, numerical probe, and packet/PCM comparator completed. It does not
automatically approve the candidate: inspect summary.json and
packet-comparison.csv before making a source-policy decision.

Run locally from a Visual Studio 2022 x64 developer environment with Python,
CMake 3.20+, and the v0.1.2 tag available:

    ./src/fast-hypot-validation/run_validation.ps1
