# OVCM codec reference

[日本語版はこちら](OVCM-CODEC-REFERENCE.ja.md)。

This document explains the OVCM-compatible Vorbis WAVE formats for users and integrators. It describes the six legacy format tags and the behavior reproduced by this project. It is not a declaration that the proprietary WAVE tags are an IETF or Xiph standard.

## What OVCM is

OVCM is the project name used for the Ogg Vorbis Codec for MSACM modernization. The audio coding itself is Vorbis. The compressed audio data is carried in Ogg pages, while a WAVE file identifies the OVCM variant through a legacy WAVE format tag and a `WAVEFORMATEX` structure.

This distinction matters: an OVCM WAVE file is not simply a generic `.ogg` file renamed to `.wav`. The WAVE format tag, extra format bytes, profile metadata, and (for PLUS variants) the padding logical stream are part of the compatibility contract.

The current project delivers separate Media Foundation Transform/CLI, DirectShow, and FFmpeg 9.1 integrations. These are not a replacement ACM driver and do not install or register as one. The preserved original ACM source and binary are used as historical behavior references.

## Supported format families

The six WAVE tags are:

| Family | Tag | Description |
|---|---:|---|
| Mode 1 | `0x674f` | In-band Ogg/Vorbis headers |
| Mode 2 | `0x6750` | In-band headers plus duplicate header pages in WAVE extra data |
| Mode 3 | `0x6751` | In-band headers plus profile-based out-of-band setup reconstruction |
| Mode 1+ | `0x676f` | Mode 1 with pseudo-CBR padding |
| Mode 2+ | `0x6770` | Mode 2 with pseudo-CBR padding |
| Mode 3+ | `0x6771` | Mode 3 with pseudo-CBR padding |

All six variants carry Vorbis audio in an Ogg logical stream. The PLUS variants may add padding pages on a separate Ogg logical stream when needed; those pages are not audio and must not be passed to Vorbis audio synthesis.

## Profiles and audio settings

The historical ACM format table defines 88 profiles:

- Sample rates: 48,000, 44,100, 22,050, and 11,025 Hz.
- Channels: mono or stereo.
- Quality: 0.0 through 1.0 in steps of 0.1 (11 values).
- Sample representation at the ACM boundary: signed 16-bit PCM.

The selected profile is identified by the sample rate, channel count, bit depth, and nominal `nAvgBytesPerSec` tuple. The nominal byte-rate field is therefore not merely decorative metadata. It participates in profile selection and, for Mode 3/3+, determines which legacy setup profile is reconstructed.

The original encoder uses Vorbis VBR quality initialization. The nominal byte-rate table is not an ABR target. Actual encoded size varies with the audio content.

## How encoding works

At a high level, the encoder:

1. Accepts interleaved signed 16-bit PCM.
2. Converts PCM samples into Vorbis floating-point analysis buffers.
3. Runs Vorbis analysis and packet generation using the selected quality profile.
4. Places Vorbis packets into an Ogg audio logical stream and writes complete Ogg pages.
5. For PLUS formats, writes additional padding pages on a separate logical stream to approximate the nominal byte-rate clock.

Vorbis has three required header packets: Identification, Comment, and Setup. Ogg groups packets into pages; packet boundaries do not necessarily coincide with page boundaries.

## How decoding works

The decoder reads the WAVE tag to select the mode-specific header acquisition path, initializes the Vorbis decoder, then processes Ogg pages and packets sequentially. Vorbis packets are submitted to synthesis; decoded floating-point samples are converted back to signed 16-bit PCM.

Mode 1 obtains its headers from the beginning of the compressed Ogg stream. Mode 2 and Mode 3 can initialize from WAVE metadata before consuming the audio stream. The decoder must still recognize and skip the duplicate in-band header packets when they appear later in the stream. PLUS padding belongs to a different logical stream and is not decoded as audio.

## Mode 1, 2, and 3: what changes

**Mode 1** is the simplest in-band layout. The Ogg stream begins with its BOS page and the three Vorbis headers. WAVE extra data contains only the eight-byte version metadata.

**Mode 2** retains the same in-band headers and also stores two Ogg header pages in WAVE extra data after the eight-byte version prefix. The duplicate pages provide an out-of-band way to initialize the decoder when the stream is not read from byte zero.

**Mode 3** retains the in-band headers, but its WAVE extra data does not contain the two pages. Instead, the decoder selects the corresponding historical profile and reconstructs the Mode 2/2+ setup header data. This makes exact profile identification essential.

The preserved historical encoder emits in-band headers for all six tags. Although its source contains a branch intended to suppress Mode 2/3 in-band headers, the normal PCM-to-Vorbis encode path selects mode flags from the PCM source format, so that branch is not activated. The project preserves the observed historical behavior rather than silently changing the bitstream layout.

## What PLUS means

PLUS means **pseudo-CBR**, not true CBR and not a switch to Vorbis ABR. The audio stream continues to use VBR quality encoding. The encoder adds padding pages on a second logical stream when needed to make the aggregate output track the nominal byte-rate estimate more closely.

Consequences:

- PLUS files are generally larger than their non-PLUS counterparts.
- The padding stream is transport/timing filler, not audible content.
- A demuxer must distinguish the audio and padding logical streams when padding pages are present.
- PLUS does not make every audio packet a fixed size and does not guarantee a mathematically constant instantaneous bitrate.

In the canonical 12-second fixtures, the non-PLUS WAVE byte-rate estimate can be much shorter than the actual VBR duration, while PLUS padding brings the nominal byte clock much closer to the full duration. This is a practical reason to prefer a PLUS profile for WAVE-wrapper interoperability where the nominal byte-rate field is used for duration or seek estimation.

## Recommended default

For new OVCM WAVE output, the recommended default is **Mode 2+ (`0x6770`)**. The `vorbis.exe` CLI now selects Mode 2+ when `-m` / `--mode` is omitted. An explicit mode (`1`, `2`, `3`, `1p`, `2p`, or `3p`) always takes precedence. This default applies only to encoding; decoding continues to select its mode from the input WAVE tag.

- It retains the historical in-band BOS/Vorbis headers.
- It also carries the duplicate header pages in WAVEFORMATEX extra data.
- Its PLUS padding improves alignment between the nominal WAVE byte clock and the actual stream duration in the tested legacy fixtures.

Mode 2 (`0x6750`) is the non-PLUS alternative when smaller VBR output is more important than nominal byte-clock alignment. Modes 1 and 3 remain supported compatibility variants, not obsolete formats. Decoders should continue to accept all six tags.

This is a project recommendation for a preferred output profile, not a claim that the historical codec formally designated Mode 2+ as its sole standard. The legacy formats remain proprietary WAVE-tag conventions.

## Seeking and limitations

A decoder reset is not the same as a correct arbitrary-time seek. Reliable seeking requires the container to locate a valid Ogg page/packet boundary, restore the correct mode-specific setup, decode enough Vorbis preroll to rebuild overlap state, and trim samples to the requested position.

The original ACM driver is synchronous-only and does not implement arbitrary-time seeking. Mode 2 extra data and Mode 3 profile reconstruction provide header/setup access; they do not by themselves provide a seek index or Vorbis preroll.

## Further technical references

- [Developer design and implementation reference](development/OVCM-CODEC-DESIGN.md)
- [Legacy ACM codec and WAVE format behavior](development/LEGACY-ACM-CODEC-FORMAT.md)
- [Vorbis setup and Mode 3 compatibility](development/VORBIS-SETUP-AND-MODE3-COMPATIBILITY.md)
- [Mode 1/2 header oracle experiment](development/MODE12-HEADER-ORACLE-EXPERIMENT.md)
