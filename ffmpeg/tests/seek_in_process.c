/*
 * Exercise repeated non-monotonic OVCM WAV seeks in one persistent
 * AVFormatContext and AVCodecContext. The sequential decode is retained as
 * the PCM reference; each subsequent seek reuses the same demuxer/decoder.
 */
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/error.h>
#include <libavutil/samplefmt.h>

typedef struct PcmBuffer {
    int16_t *samples;
    size_t frames;
    size_t capacity;
    int channels;
} PcmBuffer;

static void print_error(const char *what, int err)
{
    char message[AV_ERROR_MAX_STRING_SIZE];
    av_strerror(err, message, sizeof(message));
    fprintf(stderr, "%s: %s\n", what, message);
}

static int append_frame(PcmBuffer *pcm, const AVFrame *frame, size_t limit)
{
    size_t frames = (size_t)frame->nb_samples;
    size_t needed;
    int16_t *grown;

    if (frame->format != AV_SAMPLE_FMT_S16 ||
        frame->ch_layout.nb_channels != pcm->channels ||
        !frame->data[0]) {
        fprintf(stderr, "unexpected decoded frame format/layout\n");
        return AVERROR_INVALIDDATA;
    }

    if (limit && pcm->frames >= limit)
        return 1;
    if (limit && frames > limit - pcm->frames)
        frames = limit - pcm->frames;

    if (frames > SIZE_MAX / (size_t)pcm->channels)
        return AVERROR(ENOMEM);
    needed = pcm->frames + frames;
    if (needed > pcm->capacity) {
        size_t capacity = pcm->capacity ? pcm->capacity : 4096;
        while (capacity < needed) {
            if (capacity > SIZE_MAX / 2)
                return AVERROR(ENOMEM);
            capacity *= 2;
        }
        if (capacity > SIZE_MAX / ((size_t)pcm->channels * sizeof(int16_t)))
            return AVERROR(ENOMEM);
        grown = realloc(pcm->samples,
                        capacity * (size_t)pcm->channels * sizeof(int16_t));
        if (!grown)
            return AVERROR(ENOMEM);
        pcm->samples = grown;
        pcm->capacity = capacity;
    }

    memcpy(pcm->samples + pcm->frames * (size_t)pcm->channels,
           frame->data[0],
           frames * (size_t)pcm->channels * sizeof(int16_t));
    pcm->frames += frames;
    return limit && pcm->frames >= limit ? 1 : 0;
}

/* Returns 1 when the requested capture length has been reached. */
static int drain_decoder(AVCodecContext *decoder, AVFrame *frame,
                         PcmBuffer *pcm, size_t limit)
{
    int ret;

    for (;;) {
        ret = avcodec_receive_frame(decoder, frame);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
            return 0;
        if (ret < 0)
            return ret;
        ret = append_frame(pcm, frame, limit);
        av_frame_unref(frame);
        if (ret != 0)
            return ret;
    }
}

static int decode_packets(AVFormatContext *format, AVCodecContext *decoder,
                          int stream_index, PcmBuffer *pcm, size_t limit)
{
    AVPacket *packet = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    int ret = 0;

    if (!packet || !frame) {
        ret = AVERROR(ENOMEM);
        goto done;
    }

    while ((ret = av_read_frame(format, packet)) >= 0) {
        if (packet->stream_index == stream_index) {
            ret = avcodec_send_packet(decoder, packet);
            if (ret == AVERROR(EAGAIN)) {
                ret = drain_decoder(decoder, frame, pcm, limit);
                if (ret != 0)
                    goto done;
                ret = avcodec_send_packet(decoder, packet);
            }
            if (ret < 0)
                goto done;
            ret = drain_decoder(decoder, frame, pcm, limit);
            if (ret != 0)
                goto done;
        }
        av_packet_unref(packet);
    }

    if (ret != AVERROR_EOF)
        goto done;

    if (!limit || pcm->frames < limit) {
        ret = avcodec_send_packet(decoder, NULL);
        if (ret < 0 && ret != AVERROR_EOF)
            goto done;
        ret = drain_decoder(decoder, frame, pcm, limit);
        if (ret < 0)
            goto done;
    }
    ret = 0;

done:
    if (ret < 0)
        print_error("decode", ret);
    av_packet_free(&packet);
    av_frame_free(&frame);
    return ret;
}

static void write_le16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void write_le32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static int write_pcm_wav(const char *path, const PcmBuffer *pcm, int sample_rate)
{
    uint8_t header[44] = { 0 };
    const uint64_t data_size_64 =
        (uint64_t)pcm->frames * (uint64_t)pcm->channels * sizeof(int16_t);
    FILE *file;

    if (data_size_64 > UINT32_MAX - 36 || sample_rate <= 0 ||
        pcm->channels <= 0 || pcm->channels > UINT16_MAX)
        return AVERROR(EINVAL);

    memcpy(header, "RIFF", 4);
    write_le32(header + 4, (uint32_t)data_size_64 + 36);
    memcpy(header + 8, "WAVEfmt ", 8);
    write_le32(header + 16, 16);
    write_le16(header + 20, 1);
    write_le16(header + 22, (uint16_t)pcm->channels);
    write_le32(header + 24, (uint32_t)sample_rate);
    write_le32(header + 28,
               (uint32_t)sample_rate * (uint32_t)pcm->channels * 2);
    write_le16(header + 32, (uint16_t)(pcm->channels * 2));
    write_le16(header + 34, 16);
    memcpy(header + 36, "data", 4);
    write_le32(header + 40, (uint32_t)data_size_64);

    file = fopen(path, "wb");
    if (!file)
        return AVERROR(errno);
    if (fwrite(header, 1, sizeof(header), file) != sizeof(header) ||
        fwrite(pcm->samples, 1, (size_t)data_size_64, file) != data_size_64) {
        fclose(file);
        return AVERROR(EIO);
    }
    if (fclose(file) != 0)
        return AVERROR(errno);
    return 0;
}

static double mean_error(const PcmBuffer *reference, const PcmBuffer *actual,
                         size_t reference_start, size_t actual_start,
                         size_t compare_frames, int stride)
{
    uint64_t error = 0;
    uint64_t compared = 0;
    size_t frame;
    int channel;

    for (frame = 0; frame < compare_frames; frame += (size_t)stride) {
        for (channel = 0; channel < reference->channels; channel++) {
            const int a = reference->samples[
                (reference_start + frame) * (size_t)reference->channels + channel];
            const int b = actual->samples[
                (actual_start + frame) * (size_t)actual->channels + channel];
            error += (uint64_t)abs(a - b);
            compared++;
        }
    }
    return compared ? (double)error / (double)compared : 1.0e9;
}

static int compare_seek_window(const PcmBuffer *reference,
                               const PcmBuffer *actual,
                               int sample_rate, int target_seconds)
{
    const size_t guard = (size_t)sample_rate / 10;
    const size_t compare_frames = (size_t)sample_rate / 2;
    const size_t target = (size_t)target_seconds * (size_t)sample_rate + guard;
    const size_t max_actual_start = (size_t)sample_rate;
    size_t candidate, best = 0, refine_start, refine_end;
    double best_error = 1.0e9;

    if (reference->frames < target + compare_frames ||
        actual->frames < compare_frames) {
        fprintf(stderr, "insufficient PCM for %d-second seek comparison\n",
                target_seconds);
        return 1;
    }

    /* The demuxer may return an earlier indexed page as decoder preroll.
     * Check every possible frame offset in the first second: skipping offsets
     * during the decimated coarse scan can miss the narrow correlation peak
     * of periodic fixtures. Refine the best candidate at full sample density. */
    for (candidate = 0;
         candidate <= max_actual_start &&
         candidate + compare_frames <= actual->frames;
         candidate++) {
        const double error = mean_error(reference, actual, target, candidate,
                                        compare_frames, 10);
        if (error < best_error) {
            best_error = error;
            best = candidate;
        }
    }

    refine_start = best > 1 ? best - 1 : 0;
    refine_end = best + 1;
    if (refine_end > max_actual_start)
        refine_end = max_actual_start;
    for (candidate = refine_start; candidate <= refine_end; candidate++) {
        const double error = mean_error(reference, actual, target, candidate,
                                        compare_frames, 1);
        if (error < best_error || candidate == refine_start) {
            best_error = error;
            best = candidate;
        }
    }

    printf("same-context seek %d s: mean_abs_error=%.2f, "
           "decoded_offset=%zu frames\n",
           target_seconds, best_error, best);
    if (best_error > 200.0) {
        fprintf(stderr, "seek %d s did not reproduce the reference PCM window\n",
                target_seconds);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    static const int seek_order[] = { 9, 1, 5, 1 };
    AVFormatContext *format = NULL, *reference_format = NULL;
    AVCodecContext *decoder = NULL, *reference_decoder = NULL;
    const AVCodec *codec;
    AVStream *stream;
    PcmBuffer reference = { 0 };
    int stream_index, reference_stream_index, sample_rate, ret, i, failed = 0;
    int prime_mode1_headers = 0;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <ovcm-wav>\n", argv[0]);
        return 2;
    }

    av_log_set_level(AV_LOG_ERROR);

    /*
     * Build the sequential reference on a separate context. The seek-test
     * context below must remain live and must not have reached decoder EOF
     * before its first seek; otherwise this mixes repeated-seek coverage
     * with the separate EOF -> flush -> seek lifecycle.
     */
    ret = avformat_open_input(&reference_format, argv[1], NULL, NULL);
    if (ret < 0) {
        print_error("open reference input", ret);
        goto done;
    }
    ret = avformat_find_stream_info(reference_format, NULL);
    if (ret < 0) {
        print_error("find reference stream info", ret);
        goto done;
    }
    reference_stream_index = av_find_best_stream(reference_format,
        AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (reference_stream_index < 0) {
        print_error("find reference audio stream", reference_stream_index);
        ret = reference_stream_index;
        goto done;
    }
    stream = reference_format->streams[reference_stream_index];
    reference_decoder = avcodec_alloc_context3(codec);
    if (!reference_decoder) {
        ret = AVERROR(ENOMEM);
        goto done;
    }
    ret = avcodec_parameters_to_context(reference_decoder, stream->codecpar);
    if (ret < 0) {
        print_error("copy reference codec parameters", ret);
        goto done;
    }
    reference_decoder->pkt_timebase = stream->time_base;
    reference_decoder->thread_count = 1;
    ret = avcodec_open2(reference_decoder, codec, NULL);
    if (ret < 0) {
        print_error("open reference decoder", ret);
        goto done;
    }

    sample_rate = reference_decoder->sample_rate;
    reference.channels = reference_decoder->ch_layout.nb_channels;
    if (reference_decoder->codec_id != AV_CODEC_ID_OVCM ||
        sample_rate <= 0 || reference.channels <= 0 ||
        reference.channels > 2) {
        fprintf(stderr, "input is not a supported OVCM WAV stream\n");
        ret = AVERROR_INVALIDDATA;
        goto done;
    }

    ret = decode_packets(reference_format, reference_decoder,
                         reference_stream_index, &reference, 0);
    if (ret < 0)
        goto done;
    if (reference.frames < (size_t)sample_rate * 10) {
        fprintf(stderr, "reference decode is too short: %zu frames\n",
                reference.frames);
        ret = AVERROR_INVALIDDATA;
        goto done;
    }
    printf("reference: %zu frames, %d Hz, %d channel(s)\n",
           reference.frames, sample_rate, reference.channels);

    avcodec_free_context(&reference_decoder);
    avformat_close_input(&reference_format);

    /*
     * Open a fresh, persistent demuxer/decoder pair for the repeated-seek
     * sequence. All four seeks below reuse these exact two contexts.
     */
    ret = avformat_open_input(&format, argv[1], NULL, NULL);
    if (ret < 0) {
        print_error("open seek input", ret);
        goto done;
    }
    ret = avformat_find_stream_info(format, NULL);
    if (ret < 0) {
        print_error("find seek stream info", ret);
        goto done;
    }
    stream_index = av_find_best_stream(format, AVMEDIA_TYPE_AUDIO,
                                       -1, -1, &codec, 0);
    if (stream_index < 0) {
        print_error("find seek audio stream", stream_index);
        ret = stream_index;
        goto done;
    }
    stream = format->streams[stream_index];
    decoder = avcodec_alloc_context3(codec);
    if (!decoder) {
        ret = AVERROR(ENOMEM);
        goto done;
    }
    ret = avcodec_parameters_to_context(decoder, stream->codecpar);
    if (ret < 0) {
        print_error("copy seek codec parameters", ret);
        goto done;
    }
    decoder->pkt_timebase = stream->time_base;
    decoder->thread_count = 1;
    ret = avcodec_open2(decoder, codec, NULL);
    if (ret < 0) {
        print_error("open seek decoder", ret);
        goto done;
    }
    if (decoder->sample_rate != sample_rate ||
        decoder->ch_layout.nb_channels != reference.channels ||
        decoder->codec_id != AV_CODEC_ID_OVCM) {
        fprintf(stderr, "reference and seek stream formats differ\n");
        ret = AVERROR_INVALIDDATA;
        goto done;
    }

    /*
     * Mode 1 stores its setup headers only in-band. A seek performed before
     * the decoder has seen the initial BOS/header pages cannot initialize
     * synthesis because WAVEFORMATEX carries no setup header. Prime the
     * persistent context once, then verify repeated seeks preserve/restart
     * the already-parsed setup. Modes 2/3 have out-of-band setup and retain
     * the pre-initialization first-seek test below.
     */
    prime_mode1_headers = stream->codecpar->codec_tag == 0x674f ||
                          stream->codecpar->codec_tag == 0x676f;
    if (prime_mode1_headers) {
        PcmBuffer primed = { 0 };
        primed.channels = reference.channels;
        ret = decode_packets(format, decoder, stream_index, &primed,
                             (size_t)sample_rate / 2);
        if (ret < 0 || primed.frames == 0) {
            if (ret >= 0)
                ret = AVERROR_INVALIDDATA;
            free(primed.samples);
            goto done;
        }
        printf("Mode 1 seek: primed %zu frames from in-band BOS/header pages\n",
               primed.frames);
        free(primed.samples);
    }

    for (i = 0; i < (int)(sizeof(seek_order) / sizeof(seek_order[0])); i++) {
        const int seconds = seek_order[i];
        const int64_t timestamp = av_rescale_q(
            seconds, (AVRational){ 1, 1 }, stream->time_base);
        PcmBuffer actual = { 0 };

        actual.channels = reference.channels;
        ret = av_seek_frame(format, stream_index, timestamp,
                            AVSEEK_FLAG_BACKWARD);
        if (ret < 0) {
            print_error("av_seek_frame", ret);
            free(actual.samples);
            failed = 1;
            break;
        }
        /*
         * The first seek starts with a newly opened decoder, matching FFmpeg
         * CLI input-side seeking (which seeks before opening/feeding a decoder).
         * Subsequent seeks must flush and reuse the already-active decoder.
         */
        if (i > 0 || prime_mode1_headers)
            avcodec_flush_buffers(decoder);

        /* Capture enough output to include up to one second of preroll. */
        ret = decode_packets(format, decoder, stream_index, &actual,
                             (size_t)sample_rate * 2);
        if (ret < 0) {
            free(actual.samples);
            failed = 1;
            break;
        }
        if (compare_seek_window(&reference, &actual, sample_rate, seconds)) {
            char actual_path[64];
            if (write_pcm_wav("seek-in-process-reference.wav",
                              &reference, sample_rate) < 0)
                fprintf(stderr, "could not write sequential PCM diagnostic\n");
            snprintf(actual_path, sizeof(actual_path),
                     "seek-in-process-actual-%d.wav", seconds);
            if (write_pcm_wav(actual_path, &actual, sample_rate) < 0)
                fprintf(stderr, "could not write seek PCM diagnostic\n");
            failed = 1;
        }
        free(actual.samples);
        if (failed)
            break;
    }

done:
    if (ret < 0)
        print_error("same-context seek test", ret);
    free(reference.samples);
    avcodec_free_context(&reference_decoder);
    avformat_close_input(&reference_format);
    avcodec_free_context(&decoder);
    avformat_close_input(&format);
    return failed || ret < 0 ? 1 : 0;
}
