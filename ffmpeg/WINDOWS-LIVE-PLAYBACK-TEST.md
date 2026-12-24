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
WASAPI, DirectSound, and WinMM drivers. These are SDL backend names, not
FFmpeg `-f` output formats.

Test each backend separately:

```bat
set SDL_AUDIODRIVER=wasapi
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=directsound
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=winmm
ffplay.exe -i legacy.avi

set SDL_AUDIODRIVER=
```

For each available backend, confirm that FFplay opens the device and produces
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
