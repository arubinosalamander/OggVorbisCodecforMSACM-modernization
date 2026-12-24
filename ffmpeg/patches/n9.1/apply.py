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
    "    int rifx; // RIFX: integer byte order for parameters is big endian\n    int64_t ovcm_last_granule;\n} WAVDemuxContext;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "static int wav_read_packet(AVFormatContext *s, AVPacket *pkt)\n",
    """static int wav_read_ovcm_packet(AVFormatContext *s, WAVDemuxContext *wav,
                                  AVPacket *pkt, int64_t left)
{
    AVIOContext *pb = s->pb;
    uint8_t window[4], header[27], lacing[255];
    int window_size = 0;
    int ret;

    /* Find the next complete Ogg page without seeking, so this also works on pipes. */
    while (left > 0) {
        uint8_t byte;
        ret = avio_read(pb, &byte, 1);
        if (ret < 0)
            return ret;
        if (ret == 0)
            return AVERROR_EOF;
        left--;

        if (window_size < 4)
            window[window_size++] = byte;
        else {
            memmove(window, window + 1, 3);
            window[3] = byte;
        }
        if (window_size != 4 || memcmp(window, "OggS", 4))
            continue;

        const int64_t page_pos = avio_tell(pb) - 4;
        memcpy(header, window, 4);
        if (left < 23)
            return AVERROR_INVALIDDATA;
        ret = avio_read(pb, header + 4, 23);
        if (ret < 0)
            return ret;
        if (ret != 23)
            return AVERROR_INVALIDDATA;
        left -= 23;
        if (header[4] != 0) {
            window_size = 0;
            continue;
        }

        const unsigned segments = header[26];
        if (left < (int64_t)segments)
            return AVERROR_INVALIDDATA;
        ret = avio_read(pb, lacing, segments);
        if (ret < 0)
            return ret;
        if (ret != (int)segments)
            return AVERROR_INVALIDDATA;
        left -= segments;

        unsigned body_size = 0;
        for (unsigned i = 0; i < segments; i++)
            body_size += lacing[i];
        if (left < (int64_t)body_size)
            return AVERROR_INVALIDDATA;

        const int page_size = 27 + segments + body_size;
        ret = av_new_packet(pkt, page_size);
        if (ret < 0)
            return ret;
        memcpy(pkt->data, header, 27);
        memcpy(pkt->data + 27, lacing, segments);
        ret = avio_read(pb, pkt->data + 27 + segments, (int)body_size);
        if (ret < 0 || ret != (int)body_size) {
            av_packet_unref(pkt);
            return ret < 0 ? ret : AVERROR_INVALIDDATA;
        }

        pkt->pos = page_pos;
        pkt->stream_index = 0;
        pkt->pts = pkt->dts = AV_NOPTS_VALUE;
        pkt->duration = 0;
        pkt->flags = 0;

        /* Ignore the separate serial -1 pseudo-CBR padding pages. */
        if ((int32_t)AV_RL32(pkt->data + 14) != -1) {
            const int64_t granule = (int64_t)AV_RL64(pkt->data + 6);
            if (granule >= 0) {
                pkt->pts = pkt->dts = granule;
                if (wav->ovcm_last_granule >= 0 &&
                    granule >= wav->ovcm_last_granule)
                    pkt->duration = granule - wav->ovcm_last_granule;
                /* A continued packet is not a safe random-access point. */
                if (!(header[5] & 0x01))
                    pkt->flags |= AV_PKT_FLAG_KEY;
                wav->ovcm_last_granule = granule;
            }
        }
        return page_size;
    }
    return AVERROR_EOF;
}

static int wav_read_packet(AVFormatContext *s, AVPacket *pkt)
""",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    avio_seek(pb, data_ofs, SEEK_SET);\n\n    set_spdif(s, wav);\n    set_max_size(st, wav);\n\n    return 0;\n",
    "    avio_seek(pb, data_ofs, SEEK_SET);\n\n    set_spdif(s, wav);\n    set_max_size(st, wav);\n    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM)\n        wav->ovcm_last_granule = -1;\n\n    return 0;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    set_max_size(st, wav);\n\n    return 0;\n",
    "    set_max_size(st, wav);\n    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM)\n        wav->ovcm_last_granule = -1;\n\n    return 0;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    ret  = av_get_packet(s->pb, pkt, size);\n    if (ret < 0)\n        return ret;\n    pkt->stream_index = 0;\n\n    return ret;\n",
    "    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM)\n        return wav_read_ovcm_packet(s, wav, pkt, left);\n    ret  = av_get_packet(s->pb, pkt, size);\n    if (ret < 0)\n        return ret;\n    pkt->stream_index = 0;\n\n    return ret;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    case AV_CODEC_ID_XMA2:\n        /* use generic seeking with dynamically generated indexes */\n        return -1;\n",
    "    case AV_CODEC_ID_XMA2:\n        /* use generic seeking with dynamically generated indexes */\n        return -1;\n    case AV_CODEC_ID_OVCM:\n        /* OVCM pages are indexed by their granule positions. */\n        wav->ovcm_last_granule = -1;\n        return -1;\n",
)
print("OVCM-M adapters and codec/tag registrations applied.")
print("Next: build the ovcm_ffmpeg_bridge DLL with the same MSVC toolchain,")
print("then configure FFmpeg with its import-library path and enable ovcm.")
