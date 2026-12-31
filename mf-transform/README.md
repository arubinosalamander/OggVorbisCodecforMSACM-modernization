# Legacy Vorbis Media Foundation Transform and CLI

Windows 10/11 x64. The binary DLLs require the Microsoft Visual C++ 2015–2022 Redistributable (x64). This project builds a synchronous Media Foundation Transform (MFT) DLL and a command-line encoder/decoder for the six legacy WAVE modes used by vorbis.acm. The original ACM source is unchanged.

## Outputs

- `vorbis_mf.dll`: Media Foundation Transform encoder/decoder.
- `vorbis.exe`: command-line encoder/decoder, suitable for frontend process invocation.
- `interop_wav.exe`: compatibility name for the earlier verification utility; it accepts the same CLI arguments.

## CLI usage

Encode PCM WAVE to one of the six legacy Vorbis WAVE formats:

```bat
vorbis.exe -e -i input.wav -o encoded-default.wav -q 5
vorbis.exe -e -i input.wav -o encoded-mode2.wav -m 2 -q 5
```

Decode a legacy Vorbis WAVE file to PCM WAVE. The mode is detected from the input format tag:

```bat
vorbis.exe -d -i encoded.wav -o decoded.wav

# Experimental Mode 3/3+ profile sidecar round trip
vorbis.exe -e -i input.wav -o mode3.wav -m 3 -q 5 --profile-out mode3.ovp
vorbis.exe -d -i mode3.wav -o mode3-decoded.wav --profile-in mode3.ovp
```

Arguments:

| Option | Meaning |
| --- | --- |
| `-e`, `--encode` | Encode |
| `-d`, `--decode` | Decode |
| `-i`, `--input` | Input WAVE path |
| `-o`, `--output` | Output WAVE path |
| `-m`, `--mode` | Optional encoding mode: `1`, `2`, `3`, `1p`, `2p`, or `3p`; defaults to `2p` (Mode 2+, WAVE tag `0x6770`) when omitted |
| `-q`, `--quality` | Quality index 0–10; default 5 |
| `--profile-out` | Export the selected Mode 3/3+ complete header bundle to a sidecar file (encode only) |
| `--profile-in` | Decode Mode 3/3+ using a supplied complete header-bundle sidecar, bypassing the fixed table (decode only) |
| `-h`, `--help` | Show help |

When encoding, omitting `-m` selects **Mode 2+ (`0x6770`)**. An explicitly supplied mode always takes precedence. This default applies only to encoding; decoding identifies the mode from the input WAVE format tag and never substitutes the default.

Mode mapping:

| CLI mode | WAVE format tag | Legacy mode |
| --- | --- | --- |
| `1` | `0x674f` | Mode 1 |
| `2` | `0x6750` | Mode 2 |
| `3` | `0x6751` | Mode 3 |
| `1p` | `0x676f` | Mode 1 plus |
| `2p` | `0x6770` | Mode 2 plus |
| `3p` | `0x6771` | Mode 3 plus |

Newly encoded CLI WAVE files include a `fact` sample-frame count and set `nAvgBytesPerSec` from the completed compressed payload size and PCM duration. This makes the WAVE byte clock match the actual VBR stream. Mode 3/3+ preserves its legacy RC3 profile selector in the `OVM3` WAVEFORMATEX extension; modernized MFT and DirectShow decoders use that value instead of treating the normalized container byte rate as a profile selector. Existing canonical/legacy WAVE files remain unchanged. The MFT itself is a streaming transform, not a RIFF muxer: while encoding, its output media type advertises the nominal profile rate; after drain, `GetOutputCurrentType` reports the final duration-corrected byte rate. A host that writes a WAVE file must write the `fact` sample-frame count and query that final type to back-patch the RIFF `nAvgBytesPerSec` field.

The CLI uses wide-character Windows arguments and filesystem paths, so Unicode filenames are supported. Encode input must be signed 16-bit PCM WAVE, mono or stereo, at 11025, 22050, 44100 or 48000 Hz. Decode input must be one of the six legacy WAVE formats. Output is RIFF/WAVE, not raw Ogg.

The CLI tests verify both the omitted-mode default (Mode 2+) and an explicit Mode 1 override. The process returns 0 on success and a nonzero exit code on invalid arguments, unsupported formats or I/O/codec errors. Standard error receives the error message, making it suitable for frontend subprocess integration.

## Release package

The MFT/CLI package is installed independently of the DirectShow filter and FFmpeg portable package. Extract the ZIP to a permanent directory, install the VC++ x64 redistributable if needed, and use the included PowerShell scripts from an elevated 64-bit PowerShell session. Keep the DLL, executables, scripts, manifest, NOTICE, and license texts together. The scripts register only the MFT CLSID.

## Build

GitHub Actions builds and tests this component as part of the coordinated three-package release pipeline. The independent release asset `vorbis-mf-transform-x64.zip` contains the DLL, both CLI executable names, `install.ps1`, `uninstall.ps1`, this README, `NOTICE.txt`, `MANIFEST.json`, and the project/libogg/libvorbis license texts. It is separate from `vorbis-directshow-x64.zip` and `vorbis-ffmpeg-x64.zip`; all three are built from the same release-tag commit. The MFT DLL requires the Microsoft Visual C++ 2015–2022 Redistributable (x64), which is not bundled. The release asset is a binary package; source remains in the tagged repository tree.

### Mode 3 profile-table selection

The product decoder uses the fixed RC3 profile table by default. CMake generates that table from the preserved original `src/vorbisacm/dump.inl` data at configure time; the table covers all 176 Mode 3/3+ profile combinations.

For comparison testing, configure with `-DOVCM_MODE3_USE_DYNAMIC_HEADERS=ON`. This makes the decoder reconstruct setup headers with the linked RC3 encoder instead of looking them up in the fixed table. The default is `OFF` (fixed table). The same option is available in the DirectShow and standalone FFmpeg bridge builds.

This switch selects the decoder's setup-header source. Audio encoding continues to use the RC3 encoder and its legacy profile selection. It does not affect Mode 1's in-band headers or Mode 2 headers stored in WAVEFORMATEX extra data. File-level generation identifiers are not implemented; the explicit external-profile sidecar is the experimental alternative for carrying the selected profile itself without relying on profile-selection metadata.

### Build from bundled RC3 source trees

Install Visual Studio 2022 C++ tools, Windows SDK and CMake 3.20+.

```powershell
cmake -S mf-transform -B build-mf -A x64 -DOGG_SOURCE_DIR=src/libogg -DVORBIS_SOURCE_DIR=src/libvorbis
cmake --build build-mf --config Release
ctest --test-dir build-mf -C Release --output-on-failure
```

To register the MFT, open 64-bit PowerShell as Administrator and run `./install.ps1` from the extracted binary package, or `./mf-transform/install.ps1` from the source checkout. To unregister, run the corresponding `uninstall.ps1`. Both scripts automatically use the DLL beside the script when packaged, otherwise they use `build-mf/Release/vorbis_mf.dll`; you can also pass an explicit DLL path as the first argument. They check for 64-bit Windows, 64-bit PowerShell and elevation, invoke the x64 System32 `regsvr32.exe`, and report failures. Manual alternatives are `regsvr32 build-mf/Release/vorbis_mf.dll` and `regsvr32 /u build-mf/Release/vorbis_mf.dll`. The COM host smoke test exercises type negotiation, input, output and drain without installing the DLL.

These scripts register only the Media Foundation Transform. They do not register a DirectShow filter. See [`directshow/`](../directshow/README.md) for the experimental MPC-HC/MPC-BE filter source and build instructions, and [`ffmpeg/`](../ffmpeg/README.md) for the FFmpeg 9.1 decoder/encoder integration and its current validation status.

## Legacy interoperability validation

Codec round-trip and CLI help are tested in CI. These self-tests do not prove interoperability with every build of the original ACM driver.

### Manual validation: Mode 3+

A user-run test has verified one Mode 3+ file in the decode direction:

- The file was encoded as Mode 3+ (`-m 3p`) at quality index 10 using `vorbis.exe`.
- `vorbis.exe -d` successfully decoded the file to PCM WAVE.
- MediaInfo identified the decoded output as PCM, and listening tests found no obvious audio issue.

This is a useful end-to-end interoperability result for the tested file and configuration, but it is a single-file test—not proof for all Mode 3+ streams, quality settings, or the other five modes. Broader validation should include multiple source files and files created by the original `vorbis.acm`, in both directions, especially mode 2 extra data, mode 3 codebooks and plus-mode padding.


### Experimental external Mode 3 profile sidecar

The CLI implements `--profile-out` and `--profile-in` for explicit Mode 3/3+ file workflows. The encoder exports its exact complete three-header Ogg-page bundle; the decoder loads that bundle and bypasses fixed-table lookup. The default RC3 fixed-table behavior is unchanged. The sidecar is limited to 1 MiB, must contain exactly the three Vorbis headers, and is required for decoding in this mode. This experiment is file-I/O only; MFT and DirectShow remain unchanged. See
[`docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md`](../docs/development/MODE3-EXTERNAL-PROFILE-EXPERIMENT.md)
for the sidecar format, rejection rules, known mismatch-detection limits, and the
verification matrix. The Windows MFT/CLI CI passed all 8 tests, including CLI external-profile export/import parity and malformed-profile rejection.
