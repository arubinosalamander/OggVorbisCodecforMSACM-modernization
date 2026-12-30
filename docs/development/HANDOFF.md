# Development hand-off

Updated: 2026-12-30  
Active branch: `development`  
Current repository HEAD at hand-off refresh: `dee6032e430026e991a00504eca128ae29372e66`  
Parent: `0d19d9b03e4f4f117689087745ad9c502c516632`  
Verified Repair source/test commit: `809dbc37403886f215820105743f41196243e79b`  
`master`: `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5` (unchanged)

## Working constraints

- Continue only on `development`; never modify `master`.
- Do not create branches.
- Recheck development HEAD and its parent SHA before each new implementation batch.
- No PR, merge, release, or workflow-dispatch action is authorized.
- Do not claim a feature is qualified based on source inspection alone.
- Keep Repair and experimental conversion out of existing product packages until explicitly qualified.

## Current verified progress

### Standalone Repair

Source is now under `OVCM-repair/`; the previous `OCVM-repair/` spelling was a directory-name typo corrected in commit `1ad42a0e60f89ed74529fe2b8c74e0313342bf70`. The independent C++17 Repair project now includes:

- Bounded RIFF reader and Ogg page/packet/header validation.
- Mode 1 WAVE → Mode 2 WAVE recovery.
- Classic AVI `idx1` Mode 1 recovery with explicit audio stream selection.
- Mode 3 WAVE candidate catalog, RC3/upstream profile providers, candidate assessment, upstream libvorbis decode qualification, sidecar export, optional Mode 2 output, and real-fixture CLI tests.
- Atomic output writers and source immutability checks.

Latest completed Repair CI run: [52687911066](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52687911066), attached to source commit `809dbc37403886f215820105743f41196243e79b`. Windows 2022 and Ubuntu both passed Core CTest 4/4 and RC3 + upstream Mode 3 provider-enabled CTest 10/10.

| CI configuration | Windows 2022 | Ubuntu |
|---|---:|---:|
| Core | 4/4 CTest passed | 4/4 CTest passed |
| RC3 + upstream Mode 3 providers | 10/10 CTest passed | 10/10 CTest passed |

The core AVI tests include a synthetic two-audio-stream AVI with distinct Ogg serial numbers and separate JUNK header carriers. Explicit selection recovers the corresponding stream; automatic selection rejects multiple audio streams; duplicate matching carriers are rejected. Static audit found three existing AVI test functions were not called by `main()`; the canonical real AVI/WAVE byte comparison, real-file repair/sidecar/source-immutability test, and unsupported sample-rate test are now invoked. All pass in run 52687911066. The real Mode 1+ WAVE fixture exposed an auxiliary padding logical stream (serial `0xffffffff`) containing a BOS page followed by 18,188 sequential empty-packet pages. The parser validates and filters these pages from the primary audio-page output, including pages after primary EOS. The provider-enabled test decodes the extracted primary Mode 1+ audio and confirms terminal-granule sample-count agreement. That fixture's WAVE `fact` count (9,792) conflicts with its EOS granule (529,200). The current review batch changes Mode 1+ handling to treat `fact` as advisory and normalize it in Mode 2 output; this change awaits a fresh CI run. The provider-enabled tests also include real Mode 3 WAVE fixtures and CLI sidecar/Mode 2 output integration.

This CI result validates the tested configurations only. It does not establish release readiness or complete real-world AVI compatibility.

### AVI multi-audio stream behavior

The previous global-candidate rejection was corrected. The parser now associates each plausible unindexed JUNK header carrier with its Ogg serial, reads the serial from the selected indexed `NNwb` stream, and uses only the matching carrier. Other audio-stream carriers are ignored. Duplicate carriers for the selected serial remain a hard error.

Remaining AVI scope:
- One classic `movi`, one `idx1`, and `movi_type_pos` offset convention only.
- OpenDML/AVI 2.0, AVIX, indexless AVI, and alternate index bases are rejected.
- The multiple-audio test is synthetic; add and qualify real multi-stream AVI fixtures. The canonical single-stream real AVI/WAVE byte-comparison and real-file repair tests pass in run 52687911066. Mode 1+ auxiliary padding pages are separated from the primary audio view but retained in Mode 2 output data byte-for-byte; the checked-in 0x676f WAVE is now accepted with advisory `fact` metadata and its Mode 2 output normalizes `fact` to the primary EOS granule. The follow-up assertion passed in Repair workflow 52690313073 on Windows 2022 and Ubuntu.
- Run independent decode/PCM comparison for each recovered selected stream.

### Experimental Mode converter

A first Mode 2 → Mode 1 source prototype exists in:
- `OVCM-repair/experimental/mode-converter/converter.hpp`
- `OVCM-repair/experimental/mode-converter/converter.cpp`

It is deliberately not included in the CMake build graph. `OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER=ON` still fails configuration as a guard. The prototype has not been compiled or tested. Before enabling it:
1. Review page serial/sequence rebinding and CRC regeneration.
2. Review Mode 3+ auxiliary padding behavior separately; Mode 1+ auxiliary-page preservation is implemented and verified.
3. Verify packet-byte preservation, all supported tags, ancillary chunks and `fact`.
4. Add malformed-input and fault-injection tests.
5. Decode outputs with libvorbis and compare PCM/sample counts.
6. Keep all converter code/tests isolated behind the OFF-by-default option.

The other five conversion directions are design-only.

## Issue #38

Issue [#38](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/38) was updated on 2026-12-30 with completed source-vendoring and regression evidence. The ordinary source trees are now under `upstream/libogg/` and `upstream/libvorbis/`. Git blob identity matched 125/125 libogg and 421/421 libvorbis files against the selected upstream commits. Compatibility run 52451598138 and coordinated product run 52451598141 passed. The issue remains open for maintainer review; production RC3 dependencies were not replaced.

## Documentation updated

- `docs/project/PROJECT-STATUS.md`: authoritative Repair CI status, AVI serial-selection behavior, Issue #38 completion evidence, remaining limits; stale pre-CI verification statements were corrected.
- `docs/development/CHMEMO.md`: provisional Mode 3 sidecar, unshipped Repair utility, and unbuilt converter prototype.
- `upstream/README.md` and `docs/development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md`: final Issue #38 build/regression evidence and migration boundary.
- `OVCM-repair/README.md`, `mode1-repair/README.md`, and `mode3-repair/README.md`: implementation boundaries, multi-stream behavior, real-fixture and Repair CI evidence.
- `OVCM-repair/experimental/mode-converter/README.md`: prototype status and qualification gaps.

## Next actions

1. Continue static audit of the Repair implementation after the first passing CI matrix; prioritize real multi-stream AVI corpus fixtures and independent decode/PCM comparison.
2. Review the Mode 2 → Mode 1 converter prototype for plus-mode auxiliary stream handling before any CMake integration.
3. Add converter tests in a separate target while keeping the default Repair build independent.
4. Re-run the standalone Repair matrix after any source changes and record the exact commit/run in PROJECT-STATUS and CHMEMO as appropriate.
5. Keep package/release integration deferred until explicit qualification.

No release or package qualification is claimed for the Repair utility or experimental converter.


## Review batch in progress

Review implementation commit: `1ad42a0e60f89ed74529fe2b8c74e0313342bf70`; test follow-up commit: `505c88bfe597d68c31a684acc85bd459a0571ed5`. The first CI run exposed two stale assertions/API references; the follow-up fixed them and Repair workflow 52690313073 passed.

- Mode 1+ padding stream: validate the full serial-`0xffffffff` empty-packet page sequence, filter it from primary output, and keep primary Ogg pages byte-identical.
- Mode 1+ `fact`: advisory on input; normalize a valid output `fact` to primary EOS granule.
- Mode 3: RC3 default; upstream opt-in; no score-based candidate ranking; no automatic neighbor selection; report structural consistency rather than identity.
- Output: refuse existing destinations unless `--overwrite` is explicitly passed.
- Repair directory typo corrected to `OVCM-repair/`.
- Root `experiments/` remains a separate product experiment tree. Its release workflow can write to the repository only in the explicit corpus-refresh job and tag-gated draft-release job; this is not a Repair release path.
- FAST_HYPOT was later implemented and verified on development; see the final follow-up section below.


## Verified review-batch result

The Mode 1+ padding/fact changes and Mode 3 selection-policy changes passed [Repair workflow 52690313073](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52690313073): Windows 2022 and Ubuntu each passed Core 4/4 and provider-enabled 10/10 CTest. The candidate-policy source was tested in `505c88bfe597d68c31a684acc85bd459a0571ed5`; the subsequent Mode 1+ auxiliary-page preservation source was tested in `3daaacb0cc92999b4d672d96ac4a35c8551bb79c` by workflow 52692086706. FAST_HYPOT was subsequently implemented and verified; see the final follow-up section below.


## Verified Mode 1+ auxiliary-page preservation — 2026-12-30

Repair workflow [52692086706](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52692086706), testing source commit `3daaacb0cc92999b4d672d96ac4a35c8551bb79c`, passed all four Windows 2022/Ubuntu matrix jobs: core 4/4 and RC3 + upstream provider-enabled 10/10 on each platform. The real `0x676f` WAVE test verifies that all post-header Ogg pages (primary audio and auxiliary serial-`0xffffffff` padding) are retained byte-for-byte and in original order in Mode 2 `data`; the provider-enabled decode test feeds the complete data sequence and confirms upstream libvorbis ignores the auxiliary serial while decoding the primary stream. Mode 1+ `fact` is advisory and output is normalized to the primary EOS granule. This does not qualify the experimental converter or the Repair product for release.


## Real Mode 1+ AVI regression

The real `test-data/avi/ovcm-676f.avi` fixture now passes parse, Mode 2 output construction/validation, exact `data`-page retention, and upstream decode/granule comparison in [Repair workflow 52693154701](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52693154701). All four Windows 2022/Ubuntu matrix jobs passed: core 4/4 and provider-enabled 10/10. Remaining AVI work is real multi-audio corpus coverage and alternate index conventions, not this canonical plus fixture.


## FAST_HYPOT follow-up — implementation and verification

The float-preserving `couple_hypot()` helper is implemented in both the product and
experiments RC3 `psy.c` copies. Their contents are identical. The change is limited to
the two coupling calls in `couple_point()`; `os.h` was deliberately left unchanged.

Verification:
- Windows 2022 / MSVC 19.44 numerical probe: 83,521 boundary pairs plus 500,000 deterministic random pairs passed.
- A/B/C encode/decode matrix: [52698898991](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698898991) passed 120/120 cases for exact Ogg packet payload equality and 120/120 for exact decoded PCM equality across all pairs.
- CodeQL: [52698739738](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739738) succeeded on the source containing the helper. No open CodeQL issue group was found for the product `psy.c`.
- Product MFT CI [52698739623](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739623), experiments codec CI [52698739714](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739714), and libvorbis ASan security regression [52698739847](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52698739847) passed.

The test corpus is four stereo inputs (including three deterministic 44.1 kHz stress fixtures)
across six modes and five quality indices. It establishes cross-build packet and
decoded-PCM parity for that matrix; it does not cover every sample rate, compiler, or
platform. If extending validation, add 22.05/48 kHz fixtures and a second Windows
compiler/toolchain before claiming broader coverage.

The source is on `development` only. Keep `os.h` unchanged. No merge, release tag, or
release publication is authorized by this work.


## Latest user-run Repair observations — 2026-12-30

The user reports that both table families enabled passed 10/10 tests; Mode 1 0x674f and 0x676f WAVE/AVI repair passed all four combinations; and Mode 3 0x6751 and 0x6771 selected RC3 candidates automatically. These observations supplement, but are distinct from, repository CI evidence.

A user-run Mode 3 test also changed `nAvgBytesPerSec` to 8000 and still observed automatic confirmation with a warning and output writing. This demonstrates that automatic selection must not be described as reliable validation of that header field. The Mode 3 README now documents the limitation and recommends independent verification. Do not claim exact profile identity from the automatic selection or decoder success.

Next technical priorities: broaden real AVI coverage (multi-audio streams and alternate classic index conventions), validate repaired AVI playback independently where possible, and keep Mode 2 conversion as a separately validated fallback rather than treating it as proof that Mode 1 AVI handling is complete. Continue upstream refresh and experiments work in their isolated workspaces; do not replace the production RC3 baseline without a separately approved migration decision.


## Current implementation step — classic AVI idx1 offset bases

A scoped parser improvement was added after reviewing the documented AVI limitation. The parser resolves both offsets relative to the `movi` fourcc and offsets relative to the first chunk following it. Resolution is all-entry and structural: each candidate base must identify every indexed chunk with matching ID/size and no duplicate references; conflicting valid mappings are rejected. A synthetic test covers the alternate base. This is not a claim of full AVI index compatibility; OpenDML/AVIX, multiple movi segments, and other conventions remain unsupported. Record CI status before treating this change as verified.
