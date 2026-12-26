# Project status and hand-off

Tags: HND, STS, SCP | Owner: `docs/project/PROJECT-STATUS.md` | Updated: 2026-12-26

## Current hand-off

- Working branch: `development`.
- Branch hygiene incident: the ACM Manager probe was briefly added to `master` at `5c743b830f07127e8fb1427191caa746dca19a09` because the file-creation call omitted its branch argument. It was immediately deleted at `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`; the file is absent from the current master tree. The two history commits remain; no force rewrite was performed. This was an execution error, not an approved master change.
- Branch tip at this hand-off: `10a6999538d635429346f0cdcab4e99a57ea29e9`. Last ACM decoder implementation change: `ebf31adf16717ada4df4dc976a3c35b2c3432e8a` (queued-packet drain before Ogg pageout/EOS). PR #19 base synchronization merge: `9deba4810f9e71b77af4bc6819425db753c2c727`.
- Product scope: MFT/CLI, DirectShow, and FFmpeg 9.1. The original ACM source/binary remain reference-only; ACM variants are opt-in experiments and are never installed or packaged.
- Canonical `test-data/` WAV/AVI fixtures and manifest remain immutable during ordinary tests.
- User-observed acceptance target: WAV playback works but WAV seeking is problematic; AVI playback and seeking work in the tested player.

## Verified state

| Area | State | Evidence / boundary |
|---|---|---|
| MFT/CLI Windows package | Verified | Latest coordinated run [51928885785](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928885785) passed the MFT/CLI package job. |
| DirectShow Windows package | Verified | Run [51928885785](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928885785) passed the DirectShow package and release-assembly checks. The targeted follow-up [51926742976](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51926742976) passed the parser/graph negative-control tests. |
| DirectShow compiler cache | Verified | sccache reported 59/59 compile requests hit (100%) in run 51907701620. |
| FFmpeg Linux runtime | Verified | Latest run [51929968111](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51929968111) passed canonical corpus validation, six-tag WAV/Wave64/AVI decode and seek matrices, 22.05 kHz mono cases, non-seekable pipe round trips, sequential PCM diagnostics, and the real-PCM tone/negative-control calibration. ccache statistics were reported by the job. |
| FFmpeg patch check | Verified | Run [51909301585](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51909301585) passed patch application, idempotency, adapter compile, registration, and six-tag checks. No FFmpeg patch source changed after that run. |
| FFmpeg Windows portable package | Verified | Latest coordinated run [51928885785](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928885785) passed FFmpeg package construction and clean-PATH package validation. |
| Coordinated Windows packages | Verified | Run [51928885785](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928885785) passed MFT/CLI, DirectShow, FFmpeg package, FFmpeg FATE, and release assembly. Corpus validation and the release-validator-only job were skipped because this change set did not modify those inputs; maintenance and publication were skipped. No release was published. |
| PR #19 coordinated validation | Verified | Latest package/FATE/assembly run [51928885785](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928885785) passed. The PR is mergeable/clean after base synchronization; required checks on the current head are still being re-evaluated. |
| FFmpeg upstream | Pinned | FFmpeg 9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`; bare Git objects, compiler outputs, and MSYS2 packages are cached. Do not vendor a duplicate upstream source tree. |

- DirectShow follow-up validation: targeted run [51926742976](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51926742976) passed after the malformed `nBlockAlign=0` WAVE cases were correctly classified as expected parser rejections. Coordinated run [51926742942](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51926742942) also passed its DirectShow package and release-assembly checks; unrelated package/FATE jobs were skipped, so this is not a full release qualification pass.\n\n- Focused Markdown lint (MD018, MD019, MD047) is enabled in documentation CI and passed [run 51915444904](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51915444904), along with metadata and local-link checks.

- The experimental tone-content validator passed real FFmpeg-decoded PCM for all six tags and eight one-second windows in [run 51929968111](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51929968111): minimum expected-tone fraction 0.999739; maximum cross-channel fraction below 0.0000067. The same run passed real channel-swap and silence negative controls. This is spectral channel-ownership/crosstalk evidence, not independent full-waveform fidelity; reference PCM from a separate decoder remains outstanding.

- A non-destructive WAV parser diagnostic kit is available from [successful run 51915899816](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51915899816), artifact `wav-seek-parser-only-copies`. The six copies differ from the originals only in nominal average byte rate and are for parser/seek-mechanics diagnosis only; they are unsafe for audio-fidelity comparisons. Canonical-file manual results remain in [seeking design](../development/SEEKING-DESIGN.md): 6770 was most stable; 6751 produced corrupted audio in both players; 674f differed by playback path.

## ACM diagnostic build compatibility

- The first automated no-install ACM experiment run (51919604019) exposed an obsolete MSVC include, `<typeinfo.h>`, in the preserved HMC support library. It was changed to the standard C++ header `<typeinfo>` and the isolated workflow rerun on `development` (run 51919697565). A second RTTI include in `com.cpp` was fixed as well. Successful run [51920010332](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51920010332) built both x86 variants and passed all six direct-DriverProc one-call decode/replay checks; all six ACM PCM outputs had identical source-fidelity metrics. Follow-up [run 51920350020](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51920350020) passed 4,096-byte chunked conversion. The three-size sweep [run 51920596967](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51920596967) also passed 1,024 / 4,096 / 16,384-byte chunks; all six tags produced identical PCM hashes across chunk sizes. Destination-buffer limits and the actual ACM Manager callback pattern remain untested. No driver installation or registration occurs.

## WAV seeking diagnosis

- Non-plus canonical tags `0x674f`, `0x6750`, and `0x6751` retain legacy `nAvgBytesPerSec=56,250`, while their compressed data implies about 2.95–3.01 seconds and their `fact` chunks indicate 12 seconds. Windows WAVE Parser therefore estimates an incorrect duration/time-to-byte mapping.
- DirectShow source-fidelity tests found that normalized copies for 674f and 6751 decode to unrelated PCM (RMSE 6295, correlation -0.0034); 6750 and plus modes match, with 676f one frame short. Changing `nAvgBytesPerSec` is not a parser-only transformation. Normalized-copy tests are now parser/seek-mechanics diagnostics only; unchanged canonical WAV tests now pass source-fidelity checks on the decoded prefix. DirectShow run [51922173111](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51922173111) found that 674f plays only 132,693 frames (~3.01 s), and 6750/6751 only 129,973 frames (~2.95 s), versus 529,200 frames (12 s) expected. The plus tags play all 12 s. The canonical non-plus audio prefix is valid; the stock WAVE Parser truncates the stream because it estimates duration from the nominal average byte rate.
- The canonical corpus must remain unchanged. Reproduce the issue in the actual player with the original file and a temporary normalized copy, and identify whether the path uses ACM or a WAVE Parser/other decoder.
- The isolated x86 ACM DriverProc workflow passes all six tags. Baseline and START variants produce identical PCM; replay with START matches initial PCM. Source chunks of 1,024 / 4,096 / 16,384 bytes produce identical PCM hashes for all six tags. A 4 KiB destination-buffer stress test is in progress. The workflow never registers or installs a driver.
- The process-local ACM Manager probe was verified in run [51928466787](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928466787). It uses `acmDriverAdd(ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL)`, `acmStreamOpen`, a stable prepared `ACMSTREAMHEADER`, and synchronous `acmStreamConvert`; no registry/system installation is performed. All six tags passed at 1,024 / 4,096 / 16,384-byte source chunks, with 529,200 frames each; START replay matched the initial PCM.\n- Real FFmpeg-decoded PCM from [run 51921699376](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51921699376) was measured across all six tags and eight one-second windows. Minimum expected-tone fractions were 0.999985 (left) and 0.999739 (right); maximum cross-channel fractions were below 0.0000067, far inside the experimental 0.75 / 0.15 thresholds. A real channel-swap negative control was also rejected in local calibration. The non-gating real-PCM and negative-control CI step passed in [run 51929968111](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51929968111); independent full-waveform fidelity calibration against a separate decoder remains open.\n- The ACM bounded-output regression is verified by [run 51928466787](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51928466787) and the subsequent full rerun [51929099832](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51929099832). The direct-DriverProc matrix passed all 54 combinations (six tags × three source chunks × three destination sizes of 4 / 8 / 16 KiB), and the process-local ACM Manager matrix passed all 18 combinations (six tags × three source chunks at 4 KiB destination). Every output was 529,200 frames / 12.000 seconds; START replay matched the initial decode and baseline replay after EOS remained empty. The decoder now drains queued logical-stream packets before requesting another Ogg page or declaring EOS.
- `ACMDM_STREAM_RESET` is not a synchronous restart fix. The legacy HMC dispatcher does not implement a decoder-state reset handler for that message.

See [cross-component seeking design](../development/SEEKING-DESIGN.md) and [ACM experiment protocol](../development/ACM-SEEK-EXPERIMENT.md).

## Release and security status

- Published preview: [v0.1.1](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.1), with three product ZIPs. Its tag is immutable; do not replace assets with binaries built from a newer source commit. The next version is not selected.
- Issue #10's independent external LGPL/dependency review request was declined and closed. No independent legal opinion or blanket compliance clearance is claimed.
- The original H. Mutsuki ACM declaration conditions redistribution/reproduction on unmodified contents and does not name an OSI license for the ACM implementation. The attribution notice is not permission to distribute modified derivatives. Obtain appropriate legal review or explicit rights-holder permission before publishing ACM-derived binaries; package validation only checks notice presence.

## Next actions

1. PR #19 base synchronization is complete: merge commit [9deba481](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/9deba4810f9e71b77af4bc6819425db753c2c727) brought master into development while retaining the development tree. GitHub now reports the PR mergeable/clean. Re-check required status checks on the new head; keep the PR open and do not merge it without explicit approval.
2. Reproduce nonzero seeks in MPC-HC and WMP using the unchanged canonical WAV/AVI fixtures. Capture WAVE Parser byte offsets, duration estimates, ACM START/END flags, and source/destination buffer sizes. Keep parser-duration diagnosis separate from decoder restart and Vorbis preroll.
3. Obtain an independent decoder/reference PCM and complete full-waveform fidelity calibration for all six tags. The tone validator now passes real FFmpeg-decoded output and rejects real channel-swapped PCM, but it only checks spectral channel ownership/crosstalk and is not an independent fidelity reference.
4. Obtain legal review or explicit rights-holder permission for distribution of modified ACM-derived binaries. The original ACM attribution notice alone does not establish derivative-distribution permission.
5. Preserve the existing v0.1.1 assets and obtain explicit approval before any new release, tag, or asset replacement.

## Ownership and operating references

- [Documentation map and classification](../development/README.md)
- [Branch lifecycle](BRANCH-REGISTER.md)
- [CI policy and workflow map](CI-OPERATIONS.md)
- [Build/test commands](LOCAL-TEST-COMMANDS.md)
- [Current FFmpeg technical status](../../ffmpeg/INTEGRATION-STATUS.md)
- [Issue #2 integration tracker](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/2)
- [PR #19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19)
