# Player seek trace manifest

Copy this file once per player/fixture run. Keep the API Monitor trace and Process Monitor capture beside the completed manifest. This is an observational test; do not install or register an experimental ACM driver.

## Run identity

- Run ID:
- Date/time and time zone:
- Operator:
- Player name/version:
- Player executable (redacted path):
- Player process bitness:
- Windows edition/build:
- Loaded ACM module (redacted path, or `not observed`):
- Loaded ACM module bitness:
- Fixture tag:
- Fixture path alias (for example, `CANONICAL_WAV`):
- Fixture SHA-256:
- Container: WAV / AVI
- Playback path confirmed: ACM / other / not established
- API Monitor capture filename:
- Process Monitor capture filename:

## Capture configuration

- API Monitor version and bitness:
- APIs captured: `acmStreamOpen`, `acmStreamConvert`, `acmStreamReset`
- Process Monitor version:
- Process filter:
- File path filter:
- Events captured: `CreateFile`, `ReadFile`, file-position operations where available
- Stack capture enabled:
- Capture start timestamp:
- Capture end timestamp:

## Playback observations

| Trial | Operation | Target time | Displayed duration | Playhead result | Audio result | Notes |
|---|---|---:|---:|---|---|---|
| 1 | Sequential playback | 0 s | | | | |
| 2 | Seek | 25% | | | | |
| 3 | Seek | 50% | | | | |
| 4 | Seek | 75% | | | | |
| 5 | Seek | Near end | | | | |
| 6 | Repeat selected seek | | | | | |

## ACM call sequence

Record one row per API entry/return pair. Capture header values both before and after `acmStreamConvert`; distinguish capacities from used lengths.

| Sequence | Timestamp | API | Stream handle | Flags / `fdwConvert` | `cbSrcLength` | `cbSrcLengthUsed` | `cbDstLength` | `cbDstLengthUsed` | Return code | Notes |
|---:|---|---|---|---|---:|---:|---:|---:|---|---|
| 1 | | | | | | | | | | |

For `acmStreamOpen`, record source/destination format fields and open flags. For `acmStreamReset`, record its timestamp and return code. Do not interpret a successful reset as proof that a synchronous decoder was rewound.

## File-position and read sequence

Record file offsets from Process Monitor event properties. Keep file I/O as a separate sequence from ACM source-buffer consumption; read-ahead and buffering mean the events are not one-to-one.

| Sequence | Timestamp | Operation | File offset | Requested bytes | Result bytes | Stack/component | Notes |
|---:|---|---|---:|---:|---:|---|---|
| 1 | | | | | | | |

## Correlation and conclusion

- Seek request timestamp(s):
- Corresponding file-position/read events:
- Corresponding ACM conversion sequence:
- Was a discontinuous file offset observed?
- Was `ACM_STREAMCONVERTF_START` observed after the seek?
- Were Mode-1 headers available at the new source position?
- Was Vorbis preroll available?
- Did playback resume with valid PCM?
- Does the trace establish ACM use? Yes / No / Inconclusive
- Most likely layer: WAVE Parser / ACM call sequence / decoder setup and preroll / other / inconclusive
- Follow-up required:

## Privacy and integrity

- [ ] Usernames, personal directory names, and unrelated process activity removed.
- [ ] Canonical fixture was not modified.
- [ ] Fixture SHA-256 was recorded.
- [ ] Raw captures are retained locally; only necessary redacted excerpts are shared.
- [ ] No driver was installed or registered for this observation.

