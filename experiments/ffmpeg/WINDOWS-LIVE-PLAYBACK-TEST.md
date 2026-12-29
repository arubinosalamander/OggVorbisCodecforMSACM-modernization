# Windows live playback acceptance test

This procedure validates the Windows playback path on a machine with real audio
hardware. CI uses SDL's dummy audio driver and cannot prove that speakers emit
sound.

## 1. Package integrity

Extract the portable ZIP to a writable directory. Keep every executable and
DLL together. Open a terminal in that directory and run:

```bat
ffmpeg.exe -version
ffplay.exe -version
ffprobe.exe -version
ffmpeg.exe -codecs | findstr /i ovcm
ffmpeg.exe -decoders | findstr /i vorbis
ffmpeg.exe -protocols
ffmpeg.exe -demuxers
```

Confirm that the OVCM decoder/encoder and Vorbis decoder are listed, and that
HTTP/HTTPS, TCP/UDP, RTP, RTSP, SDP, and Ogg support are present.

## 2. OVCM speaker playback

Use an OVCM AVI known to contain a valid OVCM audio stream:

```bat
ffprobe.exe -v error -show_streams -show_format legacy.avi
ffplay.exe -i legacy.avi
```

Confirm audible playback through the default Windows playback device, stable
playback without repeated underrun/error messages, and clean exit with `q`.

Audio-only mode:

```bat
ffplay.exe -nodisp -i legacy.avi
```

## 3. Windows audio backend selection

FFplay uses SDL2 directly for speaker output. The SDL2 Windows build contains
WASAPI and DirectSound drivers. These are SDL backend names, not
FFmpeg `-f` output formats.

Test each backend separately:

```bat
set SDL_AUDIODRIVER=wasapi
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=directsound
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=
```

For each backend, confirm that FFplay opens the device and produces
audible sound. Record unavailable or unsupported backends rather than treating
them as successful. The default behavior with the variable unset must also
work.

## 4. Live network input

Use actual reachable endpoints; the example hostnames below are placeholders.

```bat
ffplay.exe https://host.example/live.ogg
ffplay.exe -rtsp_transport tcp rtsp://camera.example/live
```

Confirm that audio starts while the stream is still live, continues without
waiting for the complete media object, and exits cleanly when the stream ends
or the user presses `q`. Ogg/Vorbis streams exercise the native Vorbis decoder.
Other stream codecs must be enabled in the build before they can be decoded.

## 5. DirectShow live capture and monitoring

List capture devices:

```bat
ffmpeg.exe -list_devices true -f dshow -i dummy
```

Monitor an available microphone through FFplay:

```bat
ffplay.exe -f dshow -i audio="Microphone (device name)" -vn
```

Confirm live microphone audio reaches the selected speaker/headphones. Check
that the device opens, audio is continuous, and `q` releases the capture
device. Use headphones or mute speakers to avoid acoustic feedback.

## 6. Stop/Run and endurance

During OVCM playback, pause/resume repeatedly with the space bar, seek where
the AVI supports seeking, and verify playback resumes without a stuck audio
device. Run a sustained playback session for at least 15 minutes and check for
drift, dropouts, device loss, or memory growth.

Record Windows version, audio device, SDL backend, FFmpeg package manifest,
input sample, observed behavior, and command output. A CI pass is not a
substitute for this hardware acceptance test.


## 7. Acceptance record

Run this checklist on the extracted release-candidate ZIP, not on a build directory. Keep the completed record with the tested package SHA-256 and the exact source commit from its manifest.

| Field | Record |
|---|---|
| Test date/time and time zone | |
| Windows edition, version, and build | |
| Machine model / CPU architecture | |
| Package ZIP filename and SHA-256 | |
| Manifest source commit / FFmpeg version | |
| Audio device and driver version | |
| Input AVI filename and SHA-256 | |
| Network endpoint type (HTTP(S)/RTSP) and server implementation | |
| Capture device name and driver version | |

Record each result as **PASS**, **FAIL**, or **NOT TESTED**. A backend that is unavailable is **NOT TESTED** (with the OS/device error recorded), not PASS.

| Test | Required observation | Result / notes |
|---|---|---|
| Package and codec discovery | All three tools start; OVCM decoder/encoder and Vorbis decoder are listed; required protocol/demuxer support is present | |
| Default audio backend | Audible, continuous playback; no recurring underruns; clean `q` exit | |
| WASAPI | Device opens and audible playback is continuous, or exact unsupported-device error is recorded | |
| DirectSound | Device opens and audible playback is continuous, or exact unsupported-device error is recorded | |
| Live HTTP(S) | Audio begins before the complete resource is available; playback remains live; clean termination | |
| Live RTSP | TCP transport opens; audio begins and remains continuous; clean termination | |
| DirectShow capture | Device opens; live audio is monitored; `q` releases the device | |
| Pause/resume and seek | Repeated pause/resume and supported seeks recover without a stuck device or corrupted playback | |
| 15-minute endurance | No sustained drift, repeated dropouts, device loss, or abnormal memory growth | |

Attach command output and relevant logs. Do not publish private stream URLs, credentials, microphone recordings, or other sensitive capture data; redact credentials and retain only the minimum evidence needed to reproduce a failure. Record the exact error text for any FAIL/NOT TESTED result.

**Acceptance rule:** hardware acceptance is complete only when default audio playback, each supported SDL backend, at least one live network-input path, and DirectShow capture have been exercised on the target Windows machine. Unsupported backends must be explicitly documented and reviewed; CI/dummy-audio success does not satisfy this gate.
