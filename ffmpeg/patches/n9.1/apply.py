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
    FF / "libavformat" / "riffenc.c",
    '#include "libavutil/channel_layout.h"\n',
    '#include "libavutil/avstring.h"\n#include "libavutil/channel_layout.h"\n',
)
replace_once(
    FF / "libavformat" / "riffenc.c",
    "    } else if (par->block_align != 0) { /* specified by the codec */\n"
    "        blkalign = par->block_align;\n"
    "    } else\n"
    "        blkalign = bps * par->ch_layout.nb_channels / av_gcd(8, bps);\n",
    "    } else if (par->codec_id == AV_CODEC_ID_OVCM) {\n"
    "        /* Match the legacy CLI's WAV nBlockAlign=1. AVI needs zero so\n"
    "         * DirectShow indexes variable-size Ogg pages by packet, not bytes. */\n"
    "        blkalign = s->oformat && av_match_name(s->oformat->name, \"avi\") ? 0 : 1;\n"
    "    } else if (par->block_align != 0) { /* specified by the codec */\n"
    "        blkalign = par->block_align;\n"
    "    } else\n"
    "        blkalign = bps * par->ch_layout.nb_channels / av_gcd(8, bps);\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    int rifx; // RIFX: integer byte order for parameters is big endian\n} WAVDemuxContext;\n",
    "    int rifx; // RIFX: integer byte order for parameters is big endian\n    int64_t ovcm_last_granule;\n    int64_t ovcm_origin;\n    int64_t ovcm_data_start;\n    int ovcm_index_built;\n    int ovcm_seek_to_start;\n    int ovcm_debug_page_count;\n} WAVDemuxContext;\n",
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

        /*
         * Every page must have a timestamp for FFmpeg's stream-copy path.
         * The legacy pseudo-CBR stream (serial -1) and Ogg continuation
         * pages have no audio granule; timestamp them at the latest known
         * audio granule (or zero before the first audio page). Otherwise
         * FFmpeg drops these AV_NOPTS_VALUE packets during -c copy.
         */
        pkt->pts = pkt->dts = wav->ovcm_last_granule >= 0
            ? wav->ovcm_last_granule : 0;
        if ((int32_t)AV_RL32(pkt->data + 14) != -1) {
            const int64_t granule = (int64_t)AV_RL64(pkt->data + 6);
            if (wav->ovcm_debug_page_count < 8) {
                av_log(s, AV_LOG_WARNING,
                       "OVCM page tag=%04x serial=%d granule=%lld seek=%d\\n",
                       s->streams[0]->codecpar->codec_tag,
                       (int32_t)AV_RL32(pkt->data + 14),
                       (long long)granule, wav->ovcm_seek_to_start);
                wav->ovcm_debug_page_count++;
            }
            if (granule >= 0) {
                const uint32_t tag = s->streams[0]->codecpar->codec_tag;
                const int out_of_band = tag == 0x6750 || tag == 0x6751 ||
                                        tag == 0x6770 || tag == 0x6771;
                if (out_of_band && granule > 0 && wav->ovcm_origin <= 0)
                    wav->ovcm_origin = granule;
                pkt->pts = pkt->dts = granule;
                if ((out_of_band && wav->ovcm_origin >= 0) || wav->ovcm_seek_to_start) {
                    AVDictionary *metadata = NULL;
                    size_t size = 0;
                    uint8_t *data;
                    if (out_of_band && wav->ovcm_origin >= 0) {
                        /* Wave64's generic packet timestamp normalization has the
                         * opposite initial-granule offset to RIFF/WAVE. */
                        const int64_t origin = !strcmp(s->iformat->name, "w64")
                            ? -wav->ovcm_origin : wav->ovcm_origin;
                        ret = av_dict_set_int(&metadata, "ovcm_granule_origin", origin, 0);
                        if (ret < 0) {
                            av_dict_free(&metadata);
                            av_packet_unref(pkt);
                            return ret;
                        }
                    }
                    if (wav->ovcm_seek_to_start) {
                        av_log(s, AV_LOG_WARNING, "OVCM demuxer: tagging first granule page at %lld\\n", (long long)granule);
                        ret = av_dict_set(&metadata, "ovcm_seek_preroll", "0", 0);
                        if (ret < 0) {
                            av_dict_free(&metadata);
                            av_packet_unref(pkt);
                            return ret;
                        }
                        wav->ovcm_seek_to_start = 0;
                    }
                    data = av_packet_pack_dictionary(metadata, &size);
                    av_dict_free(&metadata);
                    if (!data || av_packet_add_side_data(pkt, AV_PKT_DATA_STRINGS_METADATA, data, size) < 0) {
                        av_free(data);
                        av_packet_unref(pkt);
                        return AVERROR(ENOMEM);
                    }
                }
                if (wav->ovcm_last_granule >= 0 &&
                    granule >= wav->ovcm_last_granule)
                    pkt->duration = granule - wav->ovcm_last_granule;
                /* A continued packet is not a safe random-access point. */
                if (!(header[5] & 0x01))
                    pkt->flags |= AV_PKT_FLAG_KEY;
                wav->ovcm_last_granule = granule;
            }
        } else {
            /* Pseudo-CBR padding pages are zero-duration, but still part of
             * the compressed WAVE data and must survive stream-copy remux. */
            pkt->flags |= AV_PKT_FLAG_KEY;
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
    "    avio_seek(pb, data_ofs, SEEK_SET);\n\n    set_spdif(s, wav);\n    av_log(s, AV_LOG_WARNING,\n           \"OVCM WAV header codec=%d tag=%04x align=%d\\n\",\n           st->codecpar->codec_id, st->codecpar->codec_tag,\n           st->codecpar->block_align);\n    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM) {\n        /* The file header keeps the legacy CLI's nBlockAlign=1, but OVCM\n         * packets are variable-size Ogg pages. Normalize the demuxer's\n         * internal codec parameters before generic packet sizing. */\n        st->codecpar->block_align = 0;\n        wav->ovcm_last_granule = -1;\n        wav->ovcm_origin = -1;\n        wav->ovcm_data_start = data_ofs;\n        wav->ovcm_index_built = 0;\n        /* First audio granule page at stream start has no preceding overlap page. */\n        wav->ovcm_seek_to_start = 1;\n        wav->ovcm_debug_page_count = 0;\n    }\n    set_max_size(st, wav);\n\n    return 0;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    ff_metadata_conv_ctx(s, NULL, wav_metadata_conv);\n    ff_metadata_conv_ctx(s, NULL, ff_riff_info_conv);\n\n    set_spdif(s, wav);\n    set_max_size(st, wav);\n\n    return 0;\n",
    "    ff_metadata_conv_ctx(s, NULL, wav_metadata_conv);\n    ff_metadata_conv_ctx(s, NULL, ff_riff_info_conv);\n\n    set_spdif(s, wav);\n    av_log(s, AV_LOG_WARNING,\n           \"OVCM WAV header codec=%d tag=%04x align=%d\\n\",\n           st->codecpar->codec_id, st->codecpar->codec_tag,\n           st->codecpar->block_align);\n    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM) {\n        /* WAVEFORMATEX nBlockAlign=1 is a legacy file-header requirement;\n         * internally OVCM remains variable-sized, as in the W64 reader. */\n        st->codecpar->block_align = 0;\n        wav->ovcm_last_granule = -1;\n        wav->ovcm_origin = -1;\n        wav->ovcm_data_start = data_ofs;\n        wav->ovcm_index_built = 0;\n        /* First audio granule page at stream start has no preceding overlap page. */\n        wav->ovcm_seek_to_start = 1;\n        wav->ovcm_debug_page_count = 0;\n    }\n    set_max_size(st, wav);\n\n    return 0;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "    ret  = av_get_packet(s->pb, pkt, size);\n    if (ret < 0)\n        return ret;\n    pkt->stream_index = 0;\n\n    return ret;\n",
    "    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM)\n        return wav_read_ovcm_packet(s, wav, pkt, left);\n    ret  = av_get_packet(s->pb, pkt, size);\n    if (ret < 0)\n        return ret;\n    pkt->stream_index = 0;\n\n    return ret;\n",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    "static int wav_read_seek(AVFormatContext *s,\n",
    """static int wav_build_ovcm_index(AVFormatContext *s, WAVDemuxContext *wav)
{
    AVIOContext *pb = s->pb;
    AVStream *st = s->streams[0];
    const int64_t restore_pos = avio_tell(pb);
    int64_t end = wav->data_end;
    int32_t audio_serial = -1;
    int ret = 0;

    if (wav->ovcm_index_built)
        return 0;
    if (!(pb->seekable & AVIO_SEEKABLE_NORMAL) || wav->ovcm_data_start < 0)
        return AVERROR(ENOSYS);
    if (end == INT64_MAX || end <= wav->ovcm_data_start)
        end = avio_size(pb);
    if (end <= wav->ovcm_data_start)
        return AVERROR_INVALIDDATA;
    if (avio_seek(pb, wav->ovcm_data_start, SEEK_SET) < 0)
        return AVERROR(EIO);

    while (avio_tell(pb) >= 0 && avio_tell(pb) + 4 <= end) {
        uint8_t window[4] = { 0 }, header[27], lacing[255];
        int window_size = 0;
        int found = 0;

        while (avio_tell(pb) >= 0 && avio_tell(pb) < end) {
            const int byte = avio_r8(pb);
            if (avio_feof(pb))
                break;
            if (window_size < 4)
                window[window_size++] = byte;
            else {
                memmove(window, window + 1, 3);
                window[3] = byte;
            }
            if (window_size == 4 && !memcmp(window, "OggS", 4)) {
                found = 1;
                break;
            }
        }
        if (!found)
            break;

        const int64_t page_pos = avio_tell(pb) - 4;
        memcpy(header, window, 4);
        if (avio_read(pb, header + 4, 23) != 23)
            break;
        if (header[4] != 0)
            continue;

        const unsigned segments = header[26];
        if (avio_read(pb, lacing, segments) != (int)segments)
            break;
        unsigned body_size = 0;
        for (unsigned i = 0; i < segments; i++)
            body_size += lacing[i];
        if (body_size > end - avio_tell(pb))
            break;

        const int page_size = 27 + segments + body_size;
        const int64_t granule = (int64_t)AV_RL64(header + 6);
        const int32_t serial = (int32_t)AV_RL32(header + 14);
        const int continued = !!(header[5] & 0x01);
        if (serial != -1) {
            if (audio_serial < 0)
                audio_serial = serial;
            if (serial == audio_serial && granule >= 0 && !continued) {
                if (granule > 0 && wav->ovcm_origin <= 0)
                    wav->ovcm_origin = granule;
                /* WAV stream time_base is 1/sample_rate, matching Ogg granules. */
                ret = av_add_index_entry(st, page_pos, granule, page_size, 0,
                                         AVINDEX_KEYFRAME);
                if (ret < 0)
                    break;
            }
        }
        if (avio_skip(pb, body_size) < 0)
            break;
    }

    if (avio_seek(pb, restore_pos, SEEK_SET) < 0)
        return AVERROR(EIO);
    if (ret < 0)
        return ret;
    if (!avformat_index_get_entries_count(st))
        return AVERROR_INVALIDDATA;
    av_log(s, AV_LOG_DEBUG,
           "indexed %d OVCM Ogg pages for serial %d seeking\\n",
           avformat_index_get_entries_count(st), audio_serial);
    wav->ovcm_index_built = 1;
    return 0;
}

static int wav_read_seek(AVFormatContext *s,
""",
)
replace_once(
    FF / "libavformat" / "wavdec.c",
    """    case AV_CODEC_ID_XMA2:
        /* use generic seeking with dynamically generated indexes */
        return -1;
""",
    """    case AV_CODEC_ID_XMA2:
        /* use generic seeking with dynamically generated indexes */
        return -1;
    case AV_CODEC_ID_OVCM: {
        int index, ret;
        const AVIndexEntry *entry;
        int64_t preroll, seek_timestamp;
        ret = wav_build_ovcm_index(s, wav);
        if (ret < 0)
            return ret;
        av_log(s, AV_LOG_WARNING,
               "OVCM demuxer: seek timestamp=%lld first-granule=%lld data-start=%lld\\n",
               (long long)timestamp, (long long)wav->ovcm_origin,
               (long long)wav->ovcm_data_start);
        /*
         * Out-of-band OVCM headers can make the first audio granule nonzero.
         * Treat a request at or before that origin as a start seek and replay
         * the entire data chunk, including any continued first Ogg page.
         */
        if (timestamp <= FFMAX(wav->ovcm_origin, 0)) {
            if (avio_seek(s->pb, wav->ovcm_data_start, SEEK_SET) < 0)
                return AVERROR(EIO);
            wav->ovcm_last_granule = -1;
            wav->ovcm_seek_to_start = 1;
            wav->audio_eof = 0;
            return 0;
        }
        /* Vorbis overlap synthesis needs preceding packets after a reset. */
        preroll = FFMAX(ast->codecpar->sample_rate / 2, 8192);
        seek_timestamp = FFMAX(timestamp - preroll, 0);
        index = av_index_search_timestamp(ast, seek_timestamp,
                                          flags | AVSEEK_FLAG_BACKWARD);
        if (index < 0)
            index = 0;
        entry = avformat_index_get_entry(ast, index);
        if (!entry || avio_seek(s->pb, entry->pos, SEEK_SET) < 0)
            return AVERROR(EIO);
        wav->ovcm_last_granule = -1;
        wav->ovcm_seek_to_start = 0;
        wav->audio_eof = 0;
        return 0;
    }
""",
)
replace_once(
    FF / "libavformat" / "avidec.c",
    "                    ast->dshow_block_align = st->codecpar->block_align;\n",
    "                    ast->dshow_block_align = st->codecpar->block_align;\n"
    "                    /* OVCM packets are variable-size Ogg pages. AVI's\n"
    "                     * dwSampleSize=0 indexes packets, so do not turn\n"
    "                     * WAVEFORMATEX block_align into byte-based timestamps. */\n"
    "                    if (st->codecpar->codec_id == AV_CODEC_ID_OVCM)\n"
    "                        ast->dshow_block_align = 0;\n",
)

# FFmpeg n9.1's filter registration source uses two spaces after
# "extern", while configure's original sed expressions expected one. Without
# this normalization FILTER_LIST is empty and FFplay's abuffer/buffer filters
# are not registered even when --enable-filter is passed.
replace_once(
    FF / "configure",
    r"sed -n 's/^extern const FFFilter ff_[avfsinkrc]\{2,5\}_\([[:alnum:]_]\{1,\}\);/\1_filter/p' $file",
    r"sed -n 's/^extern[[:space:]]\{1,\}const FFFilter ff_[avfsinkrc]\{2,5\}_\([[:alnum:]_]\{1,\}\);/\1_filter/p' $file",
)
replace_once(
    FF / "configure",
    r'eval "$(sed -n "s/^extern const FFFilter ff_\([avfsinkrc]\{2,5\}\)_\(.*\);/full_filter_name_\2=\1_\2/p" $source_path/libavfilter/allfilters.c)"',
    r'eval "$(sed -n "s/^extern[[:space:]]\{1,\}const FFFilter ff_\([avfsinkrc]\{2,5\}\)_\(.*\);/full_filter_name_\2=\1_\2/p" $source_path/libavfilter/allfilters.c)"',
)

print("OVCM-M adapters and codec/tag registrations applied.")
print("Next: build the ovcm_ffmpeg_bridge DLL with the same MSVC toolchain,")
print("then configure FFmpeg with its import-library path and enable ovcm.")
