/*
 * OVCM-M legacy ACM-WAVE decoder adapter for FFmpeg n9.1.
 *
 * This source is intended to be copied into FFmpeg's libavcodec tree by the
 * integration patch. It is not built by the OVCM-M CMake project itself.
 */
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

#include "libavutil/channel_layout.h"
#include "libavutil/common.h"
#include "libavutil/frame.h"
#include "libavutil/mem.h"
#include "libavutil/mathematics.h"
#include "libavutil/samplefmt.h"
#include "libavcodec/avcodec.h"
#include "libavcodec/codec_internal.h"

#include "ovcm_ffmpeg_bridge.h"

typedef struct OVCMDecoderContext {
    ovcm_decoder *decoder;
    uint32_t tag;
    uint32_t average_bytes_per_second;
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
    ret = ovcm_decoder_create(s->tag, avctx->sample_rate,
        avctx->ch_layout.nb_channels, s->average_bytes_per_second,
        avctx->extradata, avctx->extradata_size, &s->decoder);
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
     * WAV/Wave64 packets are timestamped at the Ogg page's ending granule.
     * Subtract this frame's decoded sample count to recover its start sample.
     * AVI uses packet-count timestamps, so preserve its PTS/DTS unchanged.
     */
    {
        const int64_t packet_timestamp = avpkt->pts != AV_NOPTS_VALUE
            ? avpkt->pts : avpkt->dts;
        const int headers_out_of_band =
            avctx->codec_tag == 0x6750 || avctx->codec_tag == 0x6751 ||
            avctx->codec_tag == 0x6770 || avctx->codec_tag == 0x6771;
        if (first_sample >= 0 && headers_out_of_band &&
            avctx->pkt_timebase.num == 1 &&
            avctx->pkt_timebase.den == avctx->sample_rate) {
            /* Mode 2/3 headers are installed before the first audio page;
             * use the bridge's PCM origin after a random-access reset. */
            frame->pts = first_sample;
        } else if (packet_timestamp != AV_NOPTS_VALUE &&
                   avctx->pkt_timebase.num == 1 &&
                   avctx->pkt_timebase.den == avctx->sample_rate) {
            frame->pts = packet_timestamp - frame->nb_samples;
        } else if (packet_timestamp != AV_NOPTS_VALUE) {
            /* AVI timestamps are packet based; preserve them unchanged. */
            frame->pts = packet_timestamp;
        } else {
            frame->pts = AV_NOPTS_VALUE;
        }
        if (avctx->codec_tag == 0x6750 &&
            (avctx->sample_rate == 44100 || avctx->sample_rate == 22050) &&
            packet_timestamp != AV_NOPTS_VALUE &&
            packet_timestamp > (int64_t)avctx->sample_rate * 4 &&
            packet_timestamp < (int64_t)avctx->sample_rate * 6) {
            av_log(avctx, AV_LOG_WARNING,
                   "OVCM seek trace: rate=%d pkt=%lld first=%lld samples=%d tb=%d/%d pts=%lld\n",
                   avctx->sample_rate, (long long)packet_timestamp,
                   (long long)first_sample, frame->nb_samples,
                   avctx->pkt_timebase.num, avctx->pkt_timebase.den,
                   (long long)frame->pts);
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
    return 0;
}

static av_cold void ovcm_decode_flush(AVCodecContext *avctx)
{
    OVCMDecoderContext *s = avctx->priv_data;
    if (s->decoder && ovcm_decoder_reset(s->decoder, 1) < 0)
        av_log(avctx, AV_LOG_WARNING, "OVCM-M decoder reset failed: %s\n",
               ovcm_bridge_last_error());
}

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
    .caps_internal   = FF_CODEC_CAP_INIT_CLEANUP,
    CODEC_SAMPLEFMTS(AV_SAMPLE_FMT_S16),
};
