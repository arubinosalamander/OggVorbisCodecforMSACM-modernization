/*
 * OVCM-M legacy ACM-WAVE encoder adapter for FFmpeg n9.1.
 *
 * The output is a sequence of complete Ogg pages using the historical
 * OggVorbisCodecforMSACM packet/header rules. It is not current Vorbis.
 */
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "libavutil/channel_layout.h"
#include "libavutil/common.h"
#include "libavutil/frame.h"
#include "libavutil/intreadwrite.h"
#include "libavutil/mem.h"
#include "libavutil/file_open.h"
#include "libavutil/wchar_filename.h"
#include "libavutil/opt.h"
#include "libavutil/avstring.h"
#include "libavutil/samplefmt.h"
#include "libavcodec/avcodec.h"
#include "libavcodec/codec_internal.h"

#include "ovcm_ffmpeg_bridge.h"

#define OVCM_PAD_BUDGET (64 * 1024)

typedef struct OVCMEncoderContext {
    const AVClass *class;
    ovcm_encoder *encoder;
    uint32_t tag;
    uint32_t average_bytes_per_second;
    int64_t submitted_samples;
    int64_t emitted_granule;
    int drained;
    char *profile_out;
    char *mode;
    int quality;
} OVCMEncoderContext;

static int ovcm_mode_tag(const char *mode, uint32_t *tag)
{
    if (!mode || !tag) return AVERROR(EINVAL);
    if (!strcmp(mode, "1")) *tag = 0x674f;
    else if (!strcmp(mode, "2")) *tag = 0x6750;
    else if (!strcmp(mode, "3")) *tag = 0x6751;
    else if (!strcmp(mode, "1p") || !strcmp(mode, "1+")) *tag = 0x676f;
    else if (!strcmp(mode, "2p") || !strcmp(mode, "2+")) *tag = 0x6770;
    else if (!strcmp(mode, "3p") || !strcmp(mode, "3+")) *tag = 0x6771;
    else return AVERROR(EINVAL);
    return 0;
}

static const uint32_t ovcm_profile_bytes_per_second[8][11] = {
    {8000,10000,12000,14000,16000,20000,24000,30000,32000,43750,56250},
    {6000,8000,9000,10000,11000,12000,14000,16000,18000,24000,32000},
    {8000,10000,12000,14000,16000,20000,24000,30000,32000,43750,56250},
    {6000,8000,9000,10000,11000,12000,14000,16000,18000,24000,32000},
    {7000,9000,10000,11000,12000,14000,18000,22000,24000,32000,40000},
    {4500,5250,6000,6500,7000,8000,10000,11000,12000,16000,21000},
    {4500,5500,6250,6500,7000,8000,10000,12000,14000,18000,21000},
    {2750,3250,3500,3750,4000,4250,5000,6000,7000,9000,11000}
};

static int ovcm_profile_rate(int sample_rate, int channels, int quality,
                             uint32_t *bytes_per_second)
{
    static const int rates[4] = {48000,44100,22050,11025};
    int i, row = -1;
    if (quality < 0 || quality > 10 || !bytes_per_second) return AVERROR(EINVAL);
    for (i = 0; i < 4; ++i)
        if (rates[i] == sample_rate) { row = 2*i + (channels == 1); break; }
    if (row < 0 || channels < 1 || channels > 2) return AVERROR(EINVAL);
    *bytes_per_second = ovcm_profile_bytes_per_second[row][quality];
    return 0;
}

static int ovcm_encoder_tag_valid(uint32_t tag)
{
    switch (tag) {
    case 0x674f: case 0x6750: case 0x6751:
    case 0x676f: case 0x6770: case 0x6771:
        return 1;
    default:
        return 0;
    }
}

static int ovcm_replace_profile_file(const char *temporary,
                                      const char *destination)
{
#ifdef _WIN32
    wchar_t *temporary_w = NULL;
    wchar_t *destination_w = NULL;
    int ret = 0;

    if (utf8towchar(temporary, &temporary_w) < 0 ||
        utf8towchar(destination, &destination_w) < 0) {
        ret = AVERROR(errno ? errno : EINVAL);
        goto end;
    }
    if (!MoveFileExW(temporary_w, destination_w,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        ret = AVERROR(EIO);
end:
    av_free(temporary_w);
    av_free(destination_w);
    return ret;
#else
    return rename(temporary, destination) < 0
        ? AVERROR(errno ? errno : EIO) : 0;
#endif
}

static int ovcm_write_profile_file(AVCodecContext *avctx,
                                    const char *path,
                                    const uint8_t *data, size_t size)
{
    char *temporary;
    FILE *file;
    int ret = 0;

    if (!path || !path[0] || !data || !size || size > 1024 * 1024)
        return AVERROR(EINVAL);
    temporary = av_asprintf("%s.tmp", path);
    if (!temporary)
        return AVERROR(ENOMEM);
    file = avpriv_fopen_utf8(temporary, "wb");
    if (!file) {
        ret = AVERROR(errno ? errno : EIO);
        goto end;
    }
    if (fwrite(data, 1, size, file) != size || fflush(file) != 0)
        ret = AVERROR(EIO);
    if (fclose(file) != 0 && ret >= 0)
        ret = AVERROR(EIO);
    if (ret >= 0)
        ret = ovcm_replace_profile_file(temporary, path);
    if (ret < 0)
        remove(temporary);
end:
    if (ret < 0)
        av_log(avctx, AV_LOG_ERROR,
               "Could not write external Mode 3 profile '%s'\n", path);
    av_free(temporary);
    return ret;
}

static av_cold int ovcm_encode_init(AVCodecContext *avctx)
{
    OVCMEncoderContext *s = avctx->priv_data;
    uint8_t *extra = NULL;
    size_t extra_size = 0;
    int ret;

    {
        uint32_t requested_tag = 0;
        int mode_set = s->mode && s->mode[0];
        int bitrate_set = avctx->bit_rate > 0;
        int quality = s->quality;
        if (quality < 0 && (avctx->flags & AV_CODEC_FLAG_QSCALE)) {
            if (avctx->global_quality < 0 ||
                avctx->global_quality % FF_QP2LAMBDA) {
                av_log(avctx, AV_LOG_ERROR,
                       "OVCM -q:a quality must be an integer from 0 through 10\n");
                return AVERROR(EINVAL);
            }
            quality = avctx->global_quality / FF_QP2LAMBDA;
        }
        if (mode_set && ovcm_mode_tag(s->mode, &requested_tag) < 0) {
            av_log(avctx, AV_LOG_ERROR,
                   "Invalid OVCM mode '%s'; use 1, 2, 3, 1p, 2p or 3p\n", s->mode);
            return AVERROR(EINVAL);
        }
        if (mode_set && avctx->codec_tag && avctx->codec_tag != requested_tag) {
            av_log(avctx, AV_LOG_ERROR,
                   "OVCM mode conflicts with the explicitly selected codec tag\n");
            return AVERROR(EINVAL);
        }
        if (mode_set) s->tag = requested_tag;
        else if (avctx->codec_tag) s->tag = avctx->codec_tag;
        else {
            s->tag = 0x6770;
            av_log(avctx, AV_LOG_INFO,
                   "OVCM: mode omitted; using preset Mode 2+ (0x6770)\n");
        }
        // Keep the WAVE/AVI container tag aligned with the selected OVCM mode.
        // The generic AVCodecTag fallback is only the legacy base tag 0x0750.
        avctx->codec_tag = s->tag;

        if (quality >= 0) {
            if (ovcm_profile_rate(avctx->sample_rate, avctx->ch_layout.nb_channels,
                                  quality, &s->average_bytes_per_second) < 0) {
                av_log(avctx, AV_LOG_ERROR,
                       "OVCM quality requires 11.025, 22.05, 44.1 or 48 kHz mono/stereo\n");
                return AVERROR(EINVAL);
            }
            avctx->bit_rate = (int64_t)s->average_bytes_per_second * 8;
            av_log(avctx, AV_LOG_INFO,
                   "OVCM: quality preset q=%d selected (%u bytes/s)\n",
                   quality, s->average_bytes_per_second);
        } else if (!bitrate_set) {
            if (ovcm_profile_rate(avctx->sample_rate, avctx->ch_layout.nb_channels,
                                  5, &s->average_bytes_per_second) < 0) {
                av_log(avctx, AV_LOG_ERROR,
                       "OVCM default q=5 requires 11.025, 22.05, 44.1 or 48 kHz mono/stereo\n");
                return AVERROR(EINVAL);
            }
            avctx->bit_rate = (int64_t)s->average_bytes_per_second * 8;
            av_log(avctx, AV_LOG_INFO,
                   "OVCM: -q:a/-quality and -b:a omitted; using preset q=5 (%u bytes/s)\n",
                   s->average_bytes_per_second);
        }
    }
    if (!ovcm_encoder_tag_valid(s->tag)) {
        av_log(avctx, AV_LOG_ERROR, "Invalid OVCM WAVE tag 0x%04x\n", s->tag);
        return AVERROR(EINVAL);
    }
    if (avctx->sample_rate <= 0 || avctx->ch_layout.nb_channels <= 0 ||
        avctx->ch_layout.nb_channels > 2 ||
        avctx->sample_fmt != AV_SAMPLE_FMT_S16) {
        av_log(avctx, AV_LOG_ERROR, "OVCM-M encoder requires packed S16 PCM\n");
        return AVERROR(EINVAL);
    }
    if (avctx->bit_rate <= 0 || avctx->bit_rate / 8 > UINT32_MAX)
        return AVERROR(EINVAL);

    /* Packet PTS and durations are expressed in PCM samples. */
    avctx->time_base = (AVRational){ 1, avctx->sample_rate };
    s->average_bytes_per_second = avctx->bit_rate / 8;
    av_log(avctx, AV_LOG_INFO,
           "OVCM: nominal profile byte-rate target=%u bytes/s\n",
           s->average_bytes_per_second);
    ret = ovcm_encoder_create(s->tag, avctx->sample_rate,
        avctx->ch_layout.nb_channels, s->average_bytes_per_second,
        &s->encoder, &extra, &extra_size);
    if (ret < 0) {
        av_log(avctx, AV_LOG_ERROR, "OVCM-M encoder initialization failed: %s\n",
               ovcm_bridge_last_error());
        return AVERROR(EINVAL);
    }
    ret = ovcm_encoder_get_average_bytes_per_second(s->encoder,
        &s->average_bytes_per_second);
    if (ret < 0) {
        ovcm_encoder_destroy(s->encoder);
        s->encoder = NULL;
        ovcm_bridge_free(extra);
        av_log(avctx, AV_LOG_ERROR,
               "OVCM-M encoder profile-rate query failed: %s\n",
               ovcm_bridge_last_error());
        return AVERROR(EINVAL);
    }
    if (s->tag == 0x6751 || s->tag == 0x6771)
        avctx->bit_rate = (int64_t)s->average_bytes_per_second * 8;

    if (s->profile_out) {
        uint8_t *profile = NULL;
        size_t profile_size = 0;
        if (s->tag != 0x6751 && s->tag != 0x6771) {
            ovcm_encoder_destroy(s->encoder);
            s->encoder = NULL;
            ovcm_bridge_free(extra);
            av_log(avctx, AV_LOG_ERROR,
                   "External profile export is supported only for Mode 3/3+\n");
            return AVERROR(EINVAL);
        }
        ret = ovcm_encoder_get_profile(s->encoder, &profile, &profile_size);
        if (ret >= 0)
            ret = ovcm_write_profile_file(avctx, s->profile_out,
                profile, profile_size);
        ovcm_bridge_free(profile);
        if (ret < 0) {
            ovcm_encoder_destroy(s->encoder);
            s->encoder = NULL;
            ovcm_bridge_free(extra);
            return ret;
        }
    }

    av_freep(&avctx->extradata);
    avctx->extradata = av_mallocz(extra_size + AV_INPUT_BUFFER_PADDING_SIZE);
    if (!avctx->extradata) {
        ovcm_bridge_free(extra);
        ovcm_encoder_destroy(s->encoder);
        s->encoder = NULL;
        return AVERROR(ENOMEM);
    }
    memcpy(avctx->extradata, extra, extra_size);
    avctx->extradata_size = extra_size;
    ovcm_bridge_free(extra);

    avctx->codec_tag = s->tag;
    avctx->bits_per_coded_sample = 16;
    avctx->bits_per_raw_sample = 16;
    /*
     * AVI indexes each variable-size Ogg page as one packet. Keep the
     * packet-count time base at 1024 PCM samples and clear block_align;
     * the matching AVI demuxer patch ignores WAVE block_align for OVCM.
     */
    avctx->block_align = 0;
    avctx->frame_size = 1024;
    avctx->initial_padding = 0;
    s->submitted_samples = 0;
    s->emitted_granule = 0;
    s->drained = 0;
    return 0;
}

/* Find the last non-negative Ogg granule position in the complete pages
 * emitted by the legacy encoder. Ogg pages are byte-stream units here, not
 * AVPackets; the parser therefore walks lacing tables instead of assuming
 * one page per packet.
 */
static int64_t ovcm_last_granule(const uint8_t *data, size_t size)
{
    size_t pos = 0;
    int64_t result = -1;

    while (pos + 27 <= size) {
        size_t segments, header_size, body_size = 0, i;
        int64_t granule;
        if (memcmp(data + pos, "OggS", 4)) {
            pos++;
            continue;
        }
        if (data[pos + 4] != 0)
            return result;
        segments = data[pos + 26];
        if (pos + 27 + segments > size)
            break;
        header_size = 27 + segments;
        for (i = 0; i < segments; i++)
            body_size += data[pos + 27 + i];
        if (body_size > size - pos - header_size)
            break;
        /* Ignore padding pages (serial != 0). Their granule 0 would otherwise
           reset the running PTS when the page is appended after real audio. */
        if (AV_RL32(data + pos + 14) == 0) {
            granule = (int64_t)AV_RL64(data + pos + 6);
            if (granule >= 0)
                result = granule;
        }
        pos += header_size + body_size;
    }
    return result;
}

static int ovcm_encode_frame(AVCodecContext *avctx, AVPacket *avpkt,
                             const AVFrame *frame, int *got_packet_ptr)
{
    OVCMEncoderContext *s = avctx->priv_data;
    uint8_t *encoded = NULL, *padding = NULL;
    size_t encoded_size = 0, padding_size = 0, total_size;
    int end = frame == NULL;
    int ret;
    int64_t pts = AV_NOPTS_VALUE, duration = 0;

    *got_packet_ptr = 0;
    if (frame) {
        if (frame->format != AV_SAMPLE_FMT_S16 ||
            frame->ch_layout.nb_channels != avctx->ch_layout.nb_channels ||
            (frame->sample_rate && frame->sample_rate != avctx->sample_rate) ||
            frame->nb_samples <= 0)
            return AVERROR(EINVAL);
        if (frame->nb_samples > INT_MAX / (2 * avctx->ch_layout.nb_channels))
            return AVERROR(EINVAL);
        ret = ovcm_encoder_push(s->encoder, frame->data[0],
            (size_t)frame->nb_samples * avctx->ch_layout.nb_channels * 2,
            0, &encoded, &encoded_size);
        if (ret < 0)
            goto bridge_error;
        s->submitted_samples += frame->nb_samples;
    } else {
        /* FFmpeg may call the encoder repeatedly with NULL while draining. */
        if (s->drained)
            return 0;
        ret = ovcm_encoder_push(s->encoder, NULL, 0, 1,
            &encoded, &encoded_size);
        if (ret < 0)
            goto bridge_error;
        s->drained = 1;
    }

    ret = ovcm_encoder_pad_to_rate(s->encoder,
        avctx->sample_rate * avctx->ch_layout.nb_channels * 2,
        s->average_bytes_per_second, OVCM_PAD_BUDGET, end,
        &padding, &padding_size);
    if (ret < 0)
        goto bridge_error;

    if (encoded_size > INT_MAX - padding_size) {
        ret = AVERROR(EOVERFLOW);
        goto done;
    }
    total_size = encoded_size + padding_size;
    if (!total_size) {
        ret = 0;
        goto done;
    }
    ret = av_new_packet(avpkt, total_size);
    if (ret < 0)
        goto done;
    if (encoded_size)
        memcpy(avpkt->data, encoded, encoded_size);
    if (padding_size)
        memcpy(avpkt->data + encoded_size, padding, padding_size);

    {
        int64_t granule = ovcm_last_granule(avpkt->data, total_size);
        if (granule >= 0) {
            duration = granule - s->emitted_granule;
            if (duration < 0)
                duration = 0;
            pts = granule - duration;
            s->emitted_granule = granule;
        } else {
            /* Padding-only or granule-less packet. Keep the previous granule
               as PTS with duration 0 so the timeline does not jump backward
               when the first real audio page appears later. */
            pts = s->emitted_granule;
            duration = 0;
        }
    }
    avpkt->pts = pts;
    avpkt->dts = pts;
    avpkt->duration = duration;
    avpkt->flags |= AV_PKT_FLAG_KEY;
    *got_packet_ptr = 1;
    ret = 0;
    goto done;

bridge_error:
    av_log(avctx, AV_LOG_ERROR, "OVCM-M encoder failed: %s\n",
           ovcm_bridge_last_error());
    ret = AVERROR_INVALIDDATA;
done:
    ovcm_bridge_free(encoded);
    ovcm_bridge_free(padding);
    return ret;
}

static av_cold int ovcm_encode_close(AVCodecContext *avctx)
{
    OVCMEncoderContext *s = avctx->priv_data;
    ovcm_encoder_destroy(s->encoder);
    s->encoder = NULL;
    return 0;
}

#define OFFSET(x) offsetof(OVCMEncoderContext, x)
#define FLAGS AV_OPT_FLAG_AUDIO_PARAM | AV_OPT_FLAG_ENCODING_PARAM
static const AVOption ovcm_encoder_options[] = {
    { "profile_out", "write the selected Mode 3 profile sidecar",
      OFFSET(profile_out), AV_OPT_TYPE_STRING, { .str = NULL }, 0, 0, FLAGS },
    { "mode", "legacy OVCM mode: 1, 2, 3, 1p, 2p or 3p (default 2p)",
      OFFSET(mode), AV_OPT_TYPE_STRING, { .str = NULL }, 0, 0, FLAGS },
    { "m", "alias for mode", OFFSET(mode),
      AV_OPT_TYPE_STRING, { .str = NULL }, 0, 0, FLAGS },
    { "quality", "legacy ACM quality index 0..10 (default 5 if bitrate is omitted)",
      OFFSET(quality), AV_OPT_TYPE_INT, { .i64 = -1 }, -1, 10, FLAGS },
    { NULL },
};

static const FFCodecDefault ovcm_encoder_defaults[] = {
    { "b", "0" },
    { NULL },
};

static const AVClass ovcm_encoder_class = {
    .class_name = "ovcm encoder",
    .item_name  = av_default_item_name,
    .option     = ovcm_encoder_options,
    .version    = LIBAVUTIL_VERSION_INT,
};

const FFCodec ff_ovcm_encoder = {
    .p.name         = "ovcm",
    CODEC_LONG_NAME("OVCM-M legacy Vorbis ACM-WAVE"),
    .p.type         = AVMEDIA_TYPE_AUDIO,
    .p.id           = AV_CODEC_ID_OVCM,
    .p.capabilities = AV_CODEC_CAP_DELAY | AV_CODEC_CAP_SMALL_LAST_FRAME,
    .p.priv_class    = &ovcm_encoder_class,
    .priv_data_size = sizeof(OVCMEncoderContext),
    .defaults       = ovcm_encoder_defaults,
    .init           = ovcm_encode_init,
    FF_CODEC_ENCODE_CB(ovcm_encode_frame),
    .close          = ovcm_encode_close,
    CODEC_SAMPLEFMTS(AV_SAMPLE_FMT_S16),
    .caps_internal  = FF_CODEC_CAP_INIT_CLEANUP,
};
