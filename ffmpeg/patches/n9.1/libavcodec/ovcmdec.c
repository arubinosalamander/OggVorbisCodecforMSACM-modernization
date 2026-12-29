/*
 * OVCM-M legacy ACM-WAVE decoder adapter for FFmpeg n9.1.
 *
 * This source is intended to be copied into FFmpeg's libavcodec tree by the
 * integration patch. It is not built by the OVCM-M CMake project itself.
 */
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdlib.h>
#include <string.h>

#include "libavutil/channel_layout.h"
#include "libavutil/common.h"
#include "libavutil/dict.h"
#include "libavutil/dict.h"
#include "libavutil/frame.h"
#include "libavutil/intreadwrite.h"
#include "libavutil/mem.h"
#include "libavutil/file_open.h"
#include "libavutil/opt.h"
#include "libavutil/mathematics.h"
#include "libavutil/samplefmt.h"
#include "libavcodec/avcodec.h"
#include "libavcodec/codec_internal.h"

#include "ovcm_ffmpeg_bridge.h"

typedef struct OVCMDecoderContext {
    const AVClass *class;
    ovcm_decoder *decoder;
    uint32_t tag;
    uint32_t average_bytes_per_second;
    char *profile_in;
    uint8_t *profile_data;
    size_t profile_size;
} OVCMDecoderContext;

static int ovcm_valid_tag(uint32_t tag)
{
    switch (tag) {
    case 0x674f: case 0x6750: case 0x6751:
    case 0x676f: case 0x6770: case 0x6771:
        return 1;
    default:
        return 0;
    }
}

static int ovcm_load_profile_file(AVCodecContext *avctx,
                                  OVCMDecoderContext *s)
{
    FILE *file;
    long size;

    if (!s->profile_in || !s->profile_in[0])
        return AVERROR(EINVAL);
    file = avpriv_fopen_utf8(s->profile_in, "rb");
    if (!file) {
        av_log(avctx, AV_LOG_ERROR, "Cannot open external Mode 3 profile '%s'\n",
               s->profile_in);
        return AVERROR(errno ? errno : EIO);
    }
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
        size > 1024 * 1024 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        av_log(avctx, AV_LOG_ERROR,
               "External Mode 3 profile must be 1..1048576 bytes\n");
        return AVERROR_INVALIDDATA;
    }
    s->profile_data = av_malloc((size_t)size);
    if (!s->profile_data) {
        fclose(file);
        return AVERROR(ENOMEM);
    }
    if (fread(s->profile_data, 1, (size_t)size, file) != (size_t)size) {
        fclose(file);
        av_freep(&s->profile_data);
        return AVERROR(EIO);
    }
    if (fclose(file) != 0) {
        av_freep(&s->profile_data);
        return AVERROR(EIO);
    }
    s->profile_size = (size_t)size;
    return 0;
}

static int ovcm_create_decoder(AVCodecContext *avctx,
                               OVCMDecoderContext *s)
{
    if (s->profile_in) {
        if (s->tag != 0x6751 && s->tag != 0x6771) {
            av_log(avctx, AV_LOG_ERROR,
                   "External profiles are supported only for Mode 3/3+\n");
            return AVERROR(EINVAL);
        }
        if (!s->profile_data) {
            int ret = ovcm_load_profile_file(avctx, s);
            if (ret < 0)
                return ret;
        }
        return ovcm_decoder_create_with_profile(s->tag, avctx->sample_rate,
            avctx->ch_layout.nb_channels, s->average_bytes_per_second,
            avctx->extradata, avctx->extradata_size, s->profile_data,
            s->profile_size, &s->decoder);
    }
    return ovcm_decoder_create(s->tag, avctx->sample_rate,
        avctx->ch_layout.nb_channels, s->average_bytes_per_second,
        avctx->extradata, avctx->extradata_size, &s->decoder);
}

static av_cold int ovcm_decode_init(AVCodecContext *avctx)
{
    OVCMDecoderContext *s = avctx->priv_data;
    int ret;

    s->tag = avctx->codec_tag;
    if (!ovcm_valid_tag(s->tag)) {
        av_log(avctx, AV_LOG_ERROR, "Unsupported OVCM-M WAVE tag 0x%04x\n", s->tag);
        return AVERROR(EINVAL);
    }
    if (avctx->sample_rate <= 0 || avctx->ch_layout.nb_channels <= 0 ||
        avctx->ch_layout.nb_channels > 2 || avctx->bits_per_coded_sample != 16) {
        av_log(avctx, AV_LOG_ERROR, "Unsupported OVCM-M PCM format\n");
        return AVERROR(EINVAL);
    }
    if (!avctx->extradata || avctx->extradata_size < 8) {
        av_log(avctx, AV_LOG_ERROR, "Missing OVCM-M WAVEFORMATEX extra data\n");
        return AVERROR_INVALIDDATA;
    }

    s->average_bytes_per_second = avctx->bit_rate > 0 ?
        (uint32_t)(avctx->bit_rate / 8) : 0;
    ret = ovcm_create_decoder(avctx, s);
    if (ret < 0) {
        av_log(avctx, AV_LOG_ERROR, "OVCM-M decoder initialization failed: %s\n",
               ovcm_bridge_last_error());
        return AVERROR_INVALIDDATA;
    }

    avctx->sample_fmt = AV_SAMPLE_FMT_S16;
    avctx->bits_per_raw_sample = 16;
    avctx->thread_count = 1;
    return 0;
}

static int ovcm_decode_frame(AVCodecContext *avctx, AVFrame *frame,
                             int *got_frame_ptr, AVPacket *avpkt)
{
    OVCMDecoderContext *s = avctx->priv_data;
    uint8_t *pcm = NULL;
    size_t pcm_size = 0;
    int64_t first_sample = -1;
    int ret;

    *got_frame_ptr = 0;
    if (!avpkt->size) {
        if (ovcm_decoder_finish(s->decoder) < 0) {
            av_log(avctx, AV_LOG_ERROR, "OVCM-M stream ended before valid headers: %s\n",
                   ovcm_bridge_last_error());
            return AVERROR_INVALIDDATA;
        }
        return 0;
    }

    /*
     * A seek to the beginning has no preceding audio packet to use as
     * Vorbis overlap preroll. The WAV demuxer marks its first granule page
     * so the first audio block is not discarded by reset_for_seek(true).
     */
    {
        size_t metadata_size = 0;
        const uint8_t *metadata = av_packet_get_side_data(avpkt,
            AV_PKT_DATA_STRINGS_METADATA, &metadata_size);
        AVDictionary *dict = NULL;
        if (metadata && av_packet_unpack_dictionary(metadata, metadata_size, &dict) >= 0) {
            const AVDictionaryEntry *entry = av_dict_get(dict,
                "ovcm_seek_preroll", NULL, 0);
            if (entry && !strcmp(entry->value, "0")) {
                /*
                 * Keep the already-parsed headers across a start-seek reset.
                 * Recreating the decoder loses in-band Mode 1 headers because
                 * they are not present in WAVEFORMATEX.
                 */
                ret = ovcm_decoder_reset(s->decoder, 0);
                if (ret < 0) {
                    av_dict_free(&dict);
                    av_log(avctx, AV_LOG_ERROR,
                           "OVCM-M start-seek decoder reset failed: %s\n",
                           ovcm_bridge_last_error());
                    return AVERROR_INVALIDDATA;
                }
            }
        }
        av_dict_free(&dict);
    }

    ret = ovcm_decoder_push(s->decoder, avpkt->data, avpkt->size,
                            &pcm, &pcm_size, &first_sample);
    if (ret < 0) {
        av_log(avctx, AV_LOG_ERROR, "OVCM-M decode failed: %s\n",
               ovcm_bridge_last_error());
        return AVERROR_INVALIDDATA;
    }
    if (!pcm_size) {
        ovcm_bridge_free(pcm);
        return avpkt->size;
    }
    if (pcm_size % (2 * avctx->ch_layout.nb_channels) ||
        pcm_size / (2 * avctx->ch_layout.nb_channels) > INT_MAX) {
        ovcm_bridge_free(pcm);
        return AVERROR_INVALIDDATA;
    }

    frame->nb_samples = pcm_size / (2 * avctx->ch_layout.nb_channels);
    frame->format = AV_SAMPLE_FMT_S16;
    ret = av_channel_layout_copy(&frame->ch_layout, &avctx->ch_layout);
    if (ret < 0) {
        ovcm_bridge_free(pcm);
        return ret;
    }
    ret = av_frame_get_buffer(frame, 0);
    if (ret < 0) {
        ovcm_bridge_free(pcm);
        return ret;
    }
    memcpy(frame->data[0], pcm, pcm_size);
    ovcm_bridge_free(pcm);

    /*
     * WAV/Wave64 packets carry Ogg page granules. During input seeking FFmpeg
     * shifts packet timestamps into its seek-relative timeline. For Mode 2/3,
     * the bridge also reports the absolute first PCM sample; translate that
     * sample into FFmpeg's timeline using the original page granule.
     * AVI uses packet-count timestamps and must preserve its PTS/DTS.
     */
    {
        const int64_t packet_timestamp = avpkt->pts != AV_NOPTS_VALUE
            ? avpkt->pts : avpkt->dts;
        const int headers_out_of_band =
            avctx->codec_tag == 0x6750 || avctx->codec_tag == 0x6751 ||
            avctx->codec_tag == 0x6770 || avctx->codec_tag == 0x6771;
        int64_t timestamp_offset = 0;
        if (first_sample >= 0 && headers_out_of_band &&
            avctx->pkt_timebase.num == 1 &&
            avctx->pkt_timebase.den == avctx->sample_rate &&
            avpkt->size >= 14 && !memcmp(avpkt->data, "OggS", 4)) {
            const int64_t page_granule = (int64_t)AV_RL64(avpkt->data + 6);
            timestamp_offset =
                page_granule >= 0 && packet_timestamp != AV_NOPTS_VALUE
                    ? page_granule - packet_timestamp : 0;
            frame->pts = first_sample - timestamp_offset;
        } else if (packet_timestamp != AV_NOPTS_VALUE &&
                   avctx->pkt_timebase.num == 1 &&
                   avctx->pkt_timebase.den == avctx->sample_rate) {
            frame->pts = packet_timestamp - frame->nb_samples;
        } else if (packet_timestamp != AV_NOPTS_VALUE) {
            frame->pts = packet_timestamp;
        } else if (first_sample >= 0 && avctx->pkt_timebase.num > 0 &&
                   avctx->pkt_timebase.den > 0) {
            frame->pts = av_rescale_q(first_sample,
                (AVRational){ 1, avctx->sample_rate }, avctx->pkt_timebase);
        } else {
            frame->pts = AV_NOPTS_VALUE;
        }

    }
    frame->sample_rate = avctx->sample_rate;
    *got_frame_ptr = 1;
    return avpkt->size;
}

static av_cold int ovcm_decode_close(AVCodecContext *avctx)
{
    OVCMDecoderContext *s = avctx->priv_data;
    ovcm_decoder_destroy(s->decoder);
    s->decoder = NULL;
    av_freep(&s->profile_data);
    s->profile_size = 0;
    return 0;
}

static av_cold void ovcm_decode_flush(AVCodecContext *avctx)
{
    OVCMDecoderContext *s = avctx->priv_data;
    if (s->decoder && ovcm_decoder_reset(s->decoder, 1) < 0)
        av_log(avctx, AV_LOG_WARNING, "OVCM-M decoder reset failed: %s\n",
               ovcm_bridge_last_error());
}

#define OFFSET(x) offsetof(OVCMDecoderContext, x)
#define FLAGS AV_OPT_FLAG_AUDIO_PARAM | AV_OPT_FLAG_DECODING_PARAM
static const AVOption ovcm_decoder_options[] = {
    { "profile_in", "external Mode 3 profile sidecar file",
      OFFSET(profile_in), AV_OPT_TYPE_STRING, { .str = NULL }, 0, 0, FLAGS },
    { NULL },
};

static const AVClass ovcm_decoder_class = {
    .class_name = "ovcm decoder",
    .item_name  = av_default_item_name,
    .option     = ovcm_decoder_options,
    .version    = LIBAVUTIL_VERSION_INT,
};

const FFCodec ff_ovcm_decoder = {
    .p.name          = "ovcm",
    CODEC_LONG_NAME("OVCM-M legacy Vorbis ACM-WAVE"),
    .p.type          = AVMEDIA_TYPE_AUDIO,
    .p.id            = AV_CODEC_ID_OVCM,
    .priv_data_size  = sizeof(OVCMDecoderContext),
    .init            = ovcm_decode_init,
    .close           = ovcm_decode_close,
    FF_CODEC_DECODE_CB(ovcm_decode_frame),
    .flush           = ovcm_decode_flush,
    .p.capabilities  = AV_CODEC_CAP_CHANNEL_CONF,
    .p.priv_class     = &ovcm_decoder_class,
    .caps_internal   = FF_CODEC_CAP_INIT_CLEANUP,
    CODEC_SAMPLEFMTS(AV_SAMPLE_FMT_S16),
};
