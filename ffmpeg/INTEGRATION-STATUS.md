# FFmpeg integration status

Tags: STS, SCP, CI | Owner: `ffmpeg/INTEGRATION-STATUS.md` | Updated: 2026-12-26

## Current state

- Upstream FFmpeg is fixed at 9.1 commit `74e4393595cf2b5857f0da925c4e0dd74ea306e5`. The source is not vendored. CI caches the bare Git object database and compiler outputs, creates a clean worktree, then applies OVCM-owned integration patches.
- OVCM changes are confined to `ffmpeg/patches/n9.1/`; this directory must not become a second copy of the full upstream source.
- Product configuration keeps upstream FFmpeg defaults, adds OVCM, and excludes GPL/nonfree components according to the distribution policy. Minimal configurations are test-only.
- The six canonical WAVE and AVI fixtures are consumed from `test-data/`; no per-run substitute corpus is generated for ordinary tests.

## Verified results

- Linux runtime run [51905105817](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905105817), source `574f9d3`, completed successfully. The bridge test passed; the workflow's six-tag decode/seek and pipe matrix completed. ccache reported 252/324 cacheable calls (77.78%).
- FFmpeg patch-check run [51905105841](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905105841), source `574f9d3`, completed successfully.
- Windows package run [51904587607](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51904587607), source `af4f58f`, failed in `check_avi_header.py`, not in codec decode: the validator required two unindexed Mode-1 JUNK header chunks. A freshly encoded Mode-1 AVI may validly retain its header pages in indexed audio chunks. The validator now accepts either layout while still requiring valid audio index accounting. A fresh Windows package run is pending.
- Windows FFmpeg random AVI seeking is not a passing claim. The FFmpeg 9.1 AVI demuxer has failed to map VBR index entries consistently to the OVCM timebase in prior tests. The Windows package gate validates AVI header metadata and full decode; DirectShow graph tests are the current Windows AVI seek authority.
- WAVE/Wave64 random access remains in the FFmpeg matrix. Do not infer DirectShow WAVE Parser or ACM behavior from FFmpeg seek results.

## Current validation runs

- Current-head Windows package: [51905662579](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905662579) — queued when last checked.
- Current-head FFmpeg patch check: [51905667487](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905667487) — queued when last checked.
- Current-head Linux runtime: [51905667510](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905667510) — queued when last checked.
- Current-head coordinated Windows: [51905667490](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51905667490) — pending when last checked.

Check the live Actions page before treating any of these states as current.

## Scope boundaries

- FFmpeg encoder/decoder, demuxer/muxer integration, CLI/API tests and portable package are owned here.
- DirectShow graph seeking is owned by `directshow/` and the cross-component design in [SEEKING-DESIGN.md](../docs/development/SEEKING-DESIGN.md).
- Original ACM behavior is reference-only and is investigated separately in [ACM-SEEK-EXPERIMENT.md](../docs/development/ACM-SEEK-EXPERIMENT.md).
- Build/cache operations are governed by [CI-OPERATIONS.md](../docs/project/CI-OPERATIONS.md).
- Detailed dated experiments and superseded run inventories are retained in [DevelopmentHistory](../docs/development/history/FFMPEG-INTEGRATION-LOG-2026-12-26.md).

## Update rule

Keep this file to current FFmpeg-specific facts, verified results, current blockers, and boundaries. Do not append run-by-run diaries. Link the current cross-repository next actions from [PROJECT-STATUS.md](../docs/project/PROJECT-STATUS.md).
