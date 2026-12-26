Historical body of issue #10, preserved when the independent external review request was declined and the issue closed. Engineering/package evidence below is not a legal opinion.

---

## Finding

The earlier release package was statically linked: it had no FFmpeg shared DLLs. A dedicated Windows shared-link prototype now establishes that FFmpeg 9.1 can be built and run as a portable DLL package.

## Verified prototype

- Dedicated Windows package run [51741575139](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51741575139) passed.
- The tested package uses `--enable-shared --disable-static`, includes FFmpeg 9.1 DLLs (`avcodec-63.dll`, `avdevice-63.dll`, `avfilter-12.dll`, `avformat-63.dll`, `avutil-61.dll`, `swresample-7.dll`, `swscale-10.dll`), the OVCM bridge DLL, and collected UCRT64 runtime dependencies.
- The package was extracted and tested with MSYS2 runtime PATH removed. ffmpeg/ffplay/ffprobe version and feature checks, playback smoke, and the six-tag WAV/AVI/Wave64, pipe, and seek matrix passed.
- Coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) passed source verification, FFmpeg shared-DLL package, MFT/CLI package, upstream FFmpeg FATE, DirectShow package, and release assembly. The tag-only publish job was skipped on the feature-branch push.

## Implementation now on development

- [x] Confirm actual prototype link mode from configure output and executable imports.
- [x] Research LGPL 2.1 §6 options and FFmpeg's official compliance checklist. FFmpeg recommends dynamic linking and distribution of the exact corresponding source, modifications, and configure instructions. See [FFmpeg legal guidance](https://www.ffmpeg.org/legal.html) and [LGPL 2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html).
- [x] Adopt the shared-library path in `.github/workflows/release.yml`: `--enable-shared --disable-static`, FFmpeg DLL staging, recursive UCRT64 dependency collection, and clean-PATH package smoke tests.
- [x] Include the exact pinned FFmpeg n9.1 source tree with OVCM modifications applied, patch, configure recipe/log, LGPL text, prominent notice, and runtime DLL license inventory.
- [x] Extend `.github/scripts/verify_release_packages.py` to require the shared libraries, corresponding source archive, configure materials, LGPL notice, and exact manifest DLL inventory.

Implementation commits:
- `a219ad9fc541c0a0d80039598fee35a488b4f723`
- `3795c900d58fea4175a6f3c15d94d6de1ad647d6`
- `088359668b04d16a52aa8e7ce92b68c9c46c655b`
- `1b0ad77e5742657c07681a7dd1ff695b1a4d7b67`
- `97e6dc7e3917426fa9f5c3bf2e7b1ec11bd86927` (classify FFmpeg shared DLLs separately from MSYS2 runtime DLLs)
- `df8982882ce83f285df73150f12598da5b8b93c6` (validate shared-only configure flags)
- `a1e2cde4c5e68839fbe0fc6da418a8ea95369920` (document DLL replacement and source materials in the user README)

Run [51748471198](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51748471198) failed because GNU tar received a Windows `RUNNER_TEMP` path from MSYS. First correction `b5908b7bd3bedf161036eabd24cd19d6543308e5` moved source extraction to a relative MSYS path; rerun [51749816009](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51749816009) then exposed the output-path variant (`tar: Cannot connect to D`). Corrected in `6dd9186b3d7dc2566250ae9a50e46a27a6f44b0f` by converting the archive output path with `cygpath -u`. Coordinated run [51750675674](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51750675674) was superseded/cancelled when the README-only correction commit triggered the same path-filtered workflow. Before cancellation, source verification and MFT/CLI package passed; FFmpeg bridge build, immutable source fetch/patch, configure-component checks, and SDL2 backend checks passed. The FFmpeg compile step was cancelled before completion, so archive staging and clean-PATH smoke did not run; FATE was still building. Replacement coordinated run [51751475464](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51751475464) is queued on the corrected README commit. Avoid further changes under ffmpeg/ or workflow/script paths until this run completes, to prevent concurrency cancellation. Earlier runs 51747659992, 51747683968, 51747712555, 51747750941, 51747894480, 51747988265, 51748043142, 51748238697, and 51748371574 were superseded/cancelled.

## Remaining acceptance

- [x] Compare the configure log and PE import tables against the staged build: all functional configure flags match the release workflow (the bridge-build absolute path is intentionally normalized in the published recipe), and all non-system imports are shipped.

- [x] Coordinated run 51751475464 passed all package, FATE, assembly, and source validation jobs.
- [x] Download and inspect all three product ZIPs. Outer/inner ZIP integrity passed; manifests match source commit/version/architecture. FFmpeg source archive integrity and path safety passed; reverse dry-run of the OVCM patch succeeded against all 12 changed source files. PE import-table review of all 24 FFmpeg EXE/DLL files found all non-system dependencies shipped. Runtime license inventory and corresponding license files are present.
- [x] Confirm user-facing README/NOTICE describe replaceable shared-library linking and source materials.
- [ ] Obtain an appropriate legal/compliance review before any public release.

## Constraints

- Continue on `development` only.
- Do not create a branch or PR.
- Do not merge to `master`, create a tag, or publish without explicit approval.
- This issue tracks engineering evidence, not a legal opinion. No compliance conclusion is asserted until the resulting ZIP is inspected and reviewed.

See [PROJECT-STATUS.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/development/PROJECT-STATUS.md) and [RELEASE-DESIGN.md](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/blob/development/RELEASE-DESIGN.md).

## Current validation continuation — 2026-12-25

- Current coordinated run [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140): release-source guard passed; MFT/CLI package passed; FFmpeg package and upstream FATE are still running. Its resulting FFmpeg ZIP must be downloaded and re-inspected before treating the current candidate as verified.
- Current Windows package run [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173) passed the portable shared-DLL build and clean-PATH runtime/seek matrix. Its CI staging artifact has an empty MSYS2-RUNTIME-LICENSES.txt because the test workflow calls pacman -Qoq on the copied staging path. This is not the release package builder: the release workflow independently resolves each DLL under /ucrt64/bin/$basename, fails if no owning package is found, and fails if no non-empty license text is copied. Therefore the empty CI test inventory is a test-staging defect to fix, not evidence that the final product workflow skips license collection.
- After the active DirectShow/FATE/package jobs finish, align the Windows test package's license inventory loop with the release workflow's installed-source-path lookup and non-empty-text checks, then rerun the Windows package workflow. Do not weaken the release validator or legal review gate.
- Linux [51792013146](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013146) and Windows [51792013173](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013173) both passed all six-tag persistent-context seeks (24 comparisons each, MAE 0.00). This confirms the previous seek failures were test comparator false positives, not product PCM corruption.



### Current FFmpeg release ZIP inspected — 2026-12-25

Coordinated run [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) has produced the FFmpeg package artifact [release-vorbis-ffmpeg-x64](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140). The downloaded outer ZIP and inner product ZIP both pass CRC checks. The inner ZIP has 114 entries, no empty files, no unsafe paths, and no test fixtures/seek diagnostics.

Inspection results:
- Manifest source commit is adf205d609da527e797f32b5f8bbb7eaa6f41f8b (the workflow artifact head); architecture is Windows x64; FFmpeg version is 9.1; linkage is declared shared.
- Manifest DLL inventory exactly matches the 39 top-level DLLs. PE import-table review of all 42 EXE/DLL files found no missing non-system dependency; all Windows system imports were classified as OS-provided.
- All 24 non-FFmpeg/non-bridge runtime DLLs map to 21 MSYS2 packages in MSYS2-RUNTIME-LICENSES.txt. Every package has at least one non-empty license text under licenses/msys2/; the libidn2 LGPL-3.0 selection and source texts are recorded.
- The FFmpeg source archive has 11,182 members, no .git metadata, no absolute/traversal paths, and no compiled EXE/DLL/object/library files. The OVCM patch reverse dry-run succeeds against the patched source tree. FFmpeg-CONFIGURE.txt matches the actual configure log, including --enable-shared --disable-static and GPL/nonfree disabled.
- No test fixtures, WAV/AVI outputs, or debug diagnostics are present in the release ZIP.

This is engineering/package evidence only. Independent LGPL 2.1 legal/compliance review remains open. Upstream FATE and the coordinated DirectShow/package assembly jobs are still running in 51792013140.


Upstream FFmpeg FATE in coordinated run [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) has now completed successfully. FFmpeg package and MFT/CLI package also passed; DirectShow registration/test and final assembly remain in progress. The package integrity and license evidence above is from the actual FFmpeg artifact of this run, not a prior snapshot.


The coordinated DirectShow package job in [51792013140](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51792013140) has now passed its 14 CTests, including six-tag graph coverage and moving-picture A/V sync. All three component package jobs and upstream FATE are green; the final three-package assembly check is the remaining automated gate. Independent legal/compliance review remains open.


### Windows test-package staging hardening — 2026-12-25

Commit [11dc910](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/commit/11dc910183c06b6549437b52fa73774e4ed7d2b8) fixes the test-only empty MSYS2 runtime license inventory: DLL ownership is resolved from /ucrt64/bin/<DLL>, unknown owners and missing/non-empty license text are fatal, and libidn2's LGPL/GPL license alternatives are explicitly included. The test package's corresponding-source tar is now generated from a clean upstream Git archive plus the exact OVCM patch, rather than the post-build tree with executables/objects. The final release.yml builder was already using the correct installed-path lookup and passed actual product ZIP inspection; this change aligns the test workflow with it.

Validation reruns: Windows package [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218), targeted DirectShow [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228), coordinated product/FATE/assembly [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577). Independent LGPL review remains open.


### Windows test staging fix verified — 2026-12-25

Windows package run [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) passed. The corrected test artifact now has a non-empty MSYS2-RUNTIME-LICENSES.txt covering all six runtime DLLs and six owning MSYS2 packages; nine non-empty license files were copied. The FFmpeg corresponding-source archive now has 11,182 members, no .git metadata, no traversal paths, no compiled EXE/DLL/object/library files, and includes all three OVCM source files. The OVCM patch reverse dry-run passes against this clean archive. The portable package clean-PATH runtime test also passed. The DirectShow CTest job in this Windows workflow and the coordinated release run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) remain in progress.


## Latest post-staging validation — 2026-12-25

The corrected test-package workflow [51795996218](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996218) completed successfully, including the six-tag Windows DirectShow/seek suite. The separate DirectShow run [51795996228](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996228) also passed. Coordinated run [51795996577](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51795996577) completed successfully: source guard, MFT/CLI package, FFmpeg package, upstream FFmpeg FATE, DirectShow package and three-package assembly all passed; tag-only publish was skipped as intended for a branch push. The three release artifacts are available: `release-vorbis-mf-transform-x64` (17852956727), `release-vorbis-ffmpeg-x64` (17853836014), and `release-vorbis-directshow-x64` (17854217260).

These CI results establish engineering/package gates only. The required independent LGPL/compliance review remains unchecked. Physical Windows speaker/backend playback, live network input, and DirectShow capture also remain external acceptance gates. No release tag or publication is authorized by this validation.


## Exact artifacts from coordinated run 51795996577 independently inspected — 2026-12-25

Downloaded and unpacked all three artifacts from this exact successful run (all product manifests identify source commit `11dc910183c06b6549437b52fa73774e4ed7d2b8`, Windows x64, version `development`). Outer and inner ZIP CRC checks pass; all non-directory files are non-empty; no unsafe ZIP paths were found.

| Artifact | Inner ZIP SHA-256 | Files |
|---|---|---:|
| MFT/CLI (`17852956727`) | `0ab5781414f5b6042f80e6186b61d8a3285cd02c659fe1664df183da035638f7` | 11 |
| FFmpeg (`17853836014`) | `53643f7c2eec476bd9ae95acc9cad09149650cfd5c90a765c8b03ff6f4df5d65` | 91 |
| DirectShow (`17854217260`) | `9bb2af38fec4f6a0e24179725bca2efd2aad5941e23f390ce263f1b127f92cc7` | 10 |

FFmpeg-specific checks: 114 ZIP entries (including directory records), 39 top-level DLLs exactly match the manifest; all 42 EXE/DLL PE import tables resolve to bundled DLLs or Windows system/API-set DLLs. The 21 unique MSYS2 runtime packages represented in the DLL inventory each have at least one non-empty license file in `licenses/msys2/` (33 license files total); inventory records 24 DLL-to-package mappings. The source archive has 11,182 members, no unsafe paths, no `.git` metadata, and no compiled EXE/DLL/object/library/PDB files; all three OVCM source files are present and `patch -R -p1 --dry-run` succeeds for the exact included patch. Configure recipe and log both contain shared-only flags and explicit GPL/nonfree disablement. The FFmpeg notice, LGPL 2.1 text, source attribution, patch, recipe, and build log are present.

MFT/CLI and DirectShow packages have expected binaries, install/uninstall scripts, README, manifests, NOTICE, and applicable license texts. This closes the engineering artifact-inspection item for run 51795996577. It does not constitute independent legal review; that final gate remains unchecked. Hardware acceptance also remains outstanding.


## Independent reviewer checklist — prepared from the exact candidate inventory

Please have qualified counsel/compliance review the exact three ZIPs and answer these points explicitly; engineering CI does not decide them:

1. **FFmpeg LGPL 2.1 §6 shared-library route:** verify that the shipped versioned FFmpeg DLLs are the libraries used by the executables, that users can replace them with ABI-compatible modified versions from the package directory, and that the practical replacement mechanism satisfies the applicable §6 option. Confirm whether any additional relinking materials or written offer are required for this distribution.
2. **Corresponding source:** verify that the exact immutable FFmpeg 9.1 source commit (`74e4393595cf2b5857f0da925c4e0dd74ea306e5`), complete patched source archive, exact OVCM patch, configure recipe, and configuration log satisfy the applicable source-delivery requirements and are sufficient to reproduce the shipped libraries.
3. **Build configuration:** confirm that `--disable-gpl --disable-nonfree --enable-shared --disable-static` and the recorded feature inventory support the stated LGPL distribution description; check that no GPL/nonfree FFmpeg component was enabled indirectly.
4. **Bundled runtime licenses:** review the exact 21-package MSYS2 inventory and included license texts. Pay particular attention to GCC runtime exceptions (`libgcc`, `libstdc++`), gettext's combined GPL/LGPL expression, the selected LGPLv3 libidn2 option, libiconv/libunistring, xz's multi-license expression, zstd's alternatives, and the `custom` bzip2 metadata. Confirm which license applies to each distributed binary and whether notices/source obligations are complete.
5. **Other bundled code and notices:** confirm OVCM BSD-3-Clause, libogg/libvorbis, SDL2/SDL3 compatibility, OpenSSL Apache-2.0, and DirectShow BaseClasses MIT notices are sufficient for the exact assets.
6. **User-facing obligations:** confirm the LGPL notice is prominent, license texts and source attribution are retained in the ZIP, and the replaceable-DLL instructions are clear and operational.

Review target hashes: MFT/CLI inner ZIP `0ab5781414f5b6042f80e6186b61d8a3285cd02c659fe1664df183da035638f7`; FFmpeg inner ZIP `53643f7c2eec476bd9ae95acc9cad09149650cfd5c90a765c8b03ff6f4df5d65`; DirectShow inner ZIP `9bb2af38fec4f6a0e24179725bca2efd2aad5941e23f390ce263f1b127f92cc7`. Record the reviewer's identity/qualification, review date, exact hashes reviewed, findings, and any required remediation. Do not mark this issue complete based only on the engineering checks above.


## Alpha 5 release scope and external review request — 2026-12-26

Alpha 5 release scope explicitly defers physical FFplay speaker/backend checks, FFmpeg live network-input acceptance, and DirectShow capture-device acceptance. These are not remaining acceptance items for this release. The user's completed host evidence (vorbis.exe PC encode/decode; DirectShow playback in MPC-HC, MPC-BE, and WMP 32/64-bit) is recorded in PROJECT-STATUS.md. Do not reopen these checks without a new scope decision.

The engineering/package evidence in this issue is not a legal opinion. **This issue remains blocked only on independent qualified LGPL 2.1 / bundled-dependency compliance review of the exact final Alpha 5 candidate.** Reviewer should receive the exact three ZIP files and SHA-256 hashes, the FFmpeg 9.1 corresponding source archive and OVCM patch, configure recipe/log, FFmpeg and runtime DLL inventory, and all included license/notice texts. The review should record reviewer identity/qualification, review date, candidate commit and ZIP hashes, conclusions on LGPL 2.1 §6 compliance and each bundled runtime dependency's license/notice obligations, plus required corrections. Do not mark complete based solely on automated checks or this project's own engineering inspection.

The previous physical FFplay/network/capture acceptance checklist is historical for Alpha 5 and must not be treated as a current blocker.

## Branch handoff update — 2026-12-26

The active work branch is now `development`; `master` remains release-only. The branch heads `development`, `master`, and `ffmpeg-v0.1.1-20261226` were verified identical at `2b9d85b9fb350f6175425e67de009e53e57f035e`. The former `ffmpeg-integration` ref remains as a legacy alias at the same commit and is not the work target. The project status and branch register were updated on `development`. This issue remains open and blocked on independent qualified legal/compliance review.