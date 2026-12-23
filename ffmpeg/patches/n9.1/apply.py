#!/usr/bin/env python3
"""Apply the OVCM-M adapter integration to an FFmpeg n9.1 source checkout.

Run from any directory:
  python apply.py C:/src/FFmpeg

The script is intentionally strict and idempotent. It refuses unknown source
layouts instead of silently producing a partially patched FFmpeg tree.
"""
from pathlib import Path
import shutil
import sys

ROOT = Path(__file__).resolve().parents[3]
PATCH = ROOT / "ffmpeg" / "patches" / "n9.1"

def replace_once(path: Path, old: str, new: str) -> None:
    text = path.read_text(encoding="utf-8")
    if new in text:
        return
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"{path}: expected one patch anchor, found {count}")
    path.write_text(text.replace(old, new), encoding="utf-8", newline="")

def copy_adapter(src: str, dst: str) -> None:
    target = FF / dst
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(PATCH / src, target)

if len(sys.argv) != 2:
    raise SystemExit("usage: apply.py <FFmpeg-n9.1-source-directory>")
FF = Path(sys.argv[1]).resolve()
if not (FF / "libavcodec" / "codec_id.h").is_file():
    raise SystemExit(f"not an FFmpeg source directory: {FF}")
release = (FF / "RELEASE").read_text(encoding="utf-8", errors="ignore").strip() if (FF / "RELEASE").exists() else ""
if release and release not in ("9.1", "n9.1"):
    raise SystemExit(f"expected FFmpeg 9.1, found RELEASE={release!r}")

copy_adapter("libavcodec/ovcmdec.c", "libavcodec/ovcmdec.c")
copy_adapter("libavcodec/ovcmenc.c", "libavcodec/ovcmenc.c")
copy_adapter("../../bridge/ovcm_ffmpeg_bridge.h", "libavcodec/ovcm_ffmpeg_bridge.h")

replace_once(
    FF / "libavcodec" / "codec_id.h",
    "    /* subtitle codecs */\n",
    "    AV_CODEC_ID_OVCM,\n\n    /* subtitle codecs */\n",
)
replace_once(
    FF / "libavcodec" / "codec_desc.c",
    '''        .id        = AV_CODEC_ID_VORBIS,
        .type      = AVMEDIA_TYPE_AUDIO,
        .name      = "vorbis",
        .long_name = NULL_IF_CONFIG_SMALL("Vorbis"),
        .props     = AV_CODEC_PROP_INTRA_ONLY | AV_CODEC_PROP_LOSSY,
    },
''',
    '''        .id        = AV_CODEC_ID_VORBIS,
        .type      = AVMEDIA_TYPE_AUDIO,
        .name      = "vorbis",
        .long_name = NULL_IF_CONFIG_SMALL("Vorbis"),
        .props     = AV_CODEC_PROP_INTRA_ONLY | AV_CODEC_PROP_LOSSY,
    },
    {
        .id        = AV_CODEC_ID_OVCM,
        .type      = AVMEDIA_TYPE_AUDIO,
        .name      = "ovcm",
        .long_name = NULL_IF_CONFIG_SMALL("OVCM-M legacy Vorbis ACM-WAVE"),
        .props     = AV_CODEC_PROP_INTRA_ONLY | AV_CODEC_PROP_LOSSY,
    },
''',
)
replace_once(
    FF / "libavcodec" / "allcodecs.c",
    "extern const FFCodec ff_vorbis_decoder;\n",
    "extern const FFCodec ff_vorbis_decoder;\nextern const FFCodec ff_ovcm_encoder;\nextern const FFCodec ff_ovcm_decoder;\n",
)
replace_once(
    FF / "libavcodec" / "Makefile",
    "OBJS-$(CONFIG_VORBIS_ENCODER)          += vorbisenc.o vorbis.o \\\n                                          vorbis_data.o\n",
    "OBJS-$(CONFIG_VORBIS_ENCODER)          += vorbisenc.o vorbis.o \\\n                                          vorbis_data.o\n"
    "OBJS-$(CONFIG_OVCM_DECODER)            += ovcmdec.o\n"
    "OBJS-$(CONFIG_OVCM_ENCODER)            += ovcmenc.o\n",
)
replace_once(
    FF / "libavformat" / "riff.c",
    "    { AV_CODEC_ID_VORBIS,          ('V' << 8) + 'o' },\n",
    "    { AV_CODEC_ID_OVCM,            0x674f },\n"
    "    { AV_CODEC_ID_OVCM,            0x6750 },\n"
    "    { AV_CODEC_ID_OVCM,            0x6751 },\n"
    "    { AV_CODEC_ID_OVCM,            0x676f },\n"
    "    { AV_CODEC_ID_OVCM,            0x6770 },\n"
    "    { AV_CODEC_ID_OVCM,            0x6771 },\n"
    "    { AV_CODEC_ID_VORBIS,          ('V' << 8) + 'o' },\n",
)
print("OVCM-M adapters and codec/tag registrations applied.")
print("Next: build the ovcm_ffmpeg_bridge DLL with the same MSVC toolchain,")
print("then configure FFmpeg with its import-library path and enable ovcm.")
