# Vorbis Media Foundation Transform

Target: Windows 10/11 x64. Independent MFT port, not an ACM driver.

## Legacy formats
- Tags 0x674f, 0x6750, 0x6751 and 0x676f, 0x6770, 0x6771.
- PCM: signed 16-bit, mono/stereo; 48000, 44100, 22050, 11025 Hz.
- Mode 1 carries headers in the stream; mode 2 carries headers in format extra data; mode 3 reconstructs headers.
- Plus variants require separate padding stream handling.
- See ../src/vorbisacm for the reference implementation.

## Current status
Only the mode and quality mapping header has been added. This is not yet a buildable MFT. No Windows build or interoperability test has been run.

## Dependencies
Use the imported ogg-1.0rc3 and vorbis-1.0rc3 sources, subject to their actual availability and licenses. Both repositories were listed with size 0 by GitHub; verify that source files have been pushed.

## Remaining work
1. Format serialization and validation, including mode 2 headers.
2. Encoder/decoder stream adapters, Ogg packet and page handling.
3. Plus padding and EOS/drain.
4. IMFTransform implementation, COM registration and CMake build.
5. Cross-compatibility tests against the original ACM.
