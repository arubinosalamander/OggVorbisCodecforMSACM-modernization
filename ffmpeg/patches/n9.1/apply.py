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
    "    /* subtitle codecs */\n",
    '''    {
        .id        = AV_CODEC_ID_OVCM,
        .type      = AVMEDIA_TYPE_AUDIO,
        .name      = "ovcm",
        .long_name = NULL_IF_CONFIG_SMALL("OVCM-M legacy Vorbis ACM-WAVE"),
        .props     = AV_CODEC_PROP_LOSSY,
    },

    /* subtitle codecs */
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
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    int rifx; // RIFX: integer byte order for parameters is big endian\n} WAVDemuxContext;\n",
    "    int rifx; // RIFX: integer byte order for parameters is big endian\n    uint8_t ovcm_scan[70000];\n    int ovcm_scan_size;\n    int64_t ovcm_scan_offset;\n} WAVDemuxContext;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "static int wav_read_packet(AVFormatContext *s, AVPacket *pkt)\n",
    """static void wav_index_ovcm_data(WAVDemuxContext *wav, AVStream *st,
                                  const uint8_t *data, int size, int64_t packet_pos)
{
    if (wav->ovcm_scan_offset < 0 ||
        packet_pos != wav->ovcm_scan_offset + wav->ovcm_scan_size) {
        wav->ovcm_scan_size = 0;
        wav->ovcm_scan_offset = packet_pos;
    }
    if (size > (int)sizeof(wav->ovcm_scan) - wav->ovcm_scan_size) {
        /* A damaged or unusually large fragment: resynchronize at this packet. */
        wav->ovcm_scan_size = 0;
        wav->ovcm_scan_offset = packet_pos;
        if (size > (int)sizeof(wav->ovcm_scan)) {
            data += size - sizeof(wav->ovcm_scan);
            packet_pos += size - sizeof(wav->ovcm_scan);
            size = sizeof(wav->ovcm_scan);
            wav->ovcm_scan_offset = packet_pos;
        }
    }
    memcpy(wav->ovcm_scan + wav->ovcm_scan_size, data, size);
    wav->ovcm_scan_size += size;

    for (;;) {
        size_t capture = 0;
        size_t segments, header_size, body_size = 0, page_size, i;
        int32_t serial;
        int64_t granule;

        while (capture + 4 <= (size_t)wav->ovcm_scan_size &&
               memcmp(wav->ovcm_scan + capture, "OggS", 4) != 0)
            capture++;
        if (capture + 4 > (size_t)wav->ovcm_scan_size) {
            size_t keep = wav->ovcm_scan_size < 3 ?
                wav->ovcm_scan_size : 3;
            size_t drop = wav->ovcm_scan_size - keep;
            if (drop) {
                memmove(wav->ovcm_scan, wav->ovcm_scan + drop, keep);
                wav->ovcm_scan_size = keep;
                wav->ovcm_scan_offset += drop;
            }
            return;
        }
        if (capture) {
            memmove(wav->ovcm_scan, wav->ovcm_scan + capture,
                    wav->ovcm_scan_size - capture);
            wav->ovcm_scan_size -= capture;
            wav->ovcm_scan_offset += capture;
        }
        if (wav->ovcm_scan_size < 27)
            return;
        if (wav->ovcm_scan[4] != 0) {
            memmove(wav->ovcm_scan, wav->ovcm_scan + 1,
                    --wav->ovcm_scan_size);
            wav->ovcm_scan_offset++;
            continue;
        }
        segments = wav->ovcm_scan[26];
        if ((size_t)wav->ovcm_scan_size < 27 + segments)
            return;
        header_size = 27 + segments;
        for (i = 0; i < segments; i++)
            body_size += wav->ovcm_scan[27 + i];
        page_size = header_size + body_size;
        if (page_size > sizeof(wav->ovcm_scan)) {
            memmove(wav->ovcm_scan, wav->ovcm_scan + 1,
                    --wav->ovcm_scan_size);
            wav->ovcm_scan_offset++;
            continue;
        }
        if ((size_t)wav->ovcm_scan_size < page_size)
            return;

        serial = (int32_t)AV_RL32(wav->ovcm_scan + 14);
        granule = (int64_t)AV_RL64(wav->ovcm_scan + 6);
        /* Serial -1 is the legacy pseudo-CBR padding stream, not audio. */
        if (serial != -1 && granule >= 0)
            av_add_index_entry(st, wav->ovcm_scan_offset, granule,
                               0, 0, AVINDEX_KEYFRAME);

        memmove(wav->ovcm_scan, wav->ovcm_scan + page_size,
                wav->ovcm_scan_size - page_size);
        wav->ovcm_scan_size -= page_size;
        wav->ovcm_scan_offset += page_size;
    }
}

static int wav_read_packet(AVFormatContext *s, AVPacket *pkt)
""",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    set_max_size(st, wav);\n\n    return 0;\n",
    "    set_max_size(st, wav);\n    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM) {\n        wav->ovcm_scan_size = 0;\n        wav->ovcm_scan_offset = -1;\n    }\n\n    return 0;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    ret = av_get_packet(s->pb, pkt, size);\n    if (ret < 0)\n        return ret;\n    pkt->stream_index = 0;\n\n    return ret;\n",
    "    ret = av_get_packet(s->pb, pkt, size);\n    if (ret < 0)\n        return ret;\n    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM)\n        wav_index_ovcm_data(wav, st, pkt->data, pkt->size, pkt->pos);\n    pkt->stream_index = 0;\n\n    return ret;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    case AV_CODEC_ID_XMA2:\n        /* use generic seeking with dynamically generated indexes */\n        return -1;\n",
    "    case AV_CODEC_ID_XMA2:\n        /* use generic seeking with dynamically generated indexes */\n        return -1;\n    case AV_CODEC_ID_OVCM:\n        /* OVCM pages are indexed by their granule positions. */\n        wav->ovcm_scan_size = 0;\n        wav->ovcm_scan_offset = -1;\n        return -1;\n",
)
print("OVCM-M adapters and codec/tag registrations applied.")
print("Next: build the ovcm_ffmpeg_bridge DLL with the same MSVC toolchain,")
print("then configure FFmpeg with its import-library path and enable ovcm.")
