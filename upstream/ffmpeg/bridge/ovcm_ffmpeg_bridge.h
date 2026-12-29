#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(OVCM_FFMPEG_BRIDGE_SHARED)
# if defined(OVCM_FFMPEG_BRIDGE_BUILD)
#  define OVCM_BRIDGE_API __declspec(dllexport)
# else
#  define OVCM_BRIDGE_API __declspec(dllimport)
# endif
#else
# define OVCM_BRIDGE_API
#endif

typedef struct ovcm_decoder ovcm_decoder;
typedef struct ovcm_encoder ovcm_encoder;

/* All functions return 0 on success and a negative value on failure.
 * Error text is thread-local and remains valid until the next bridge call
 * on the same thread. No C++ exception crosses this ABI.
 */
OVCM_BRIDGE_API const char *ovcm_bridge_last_error(void);
OVCM_BRIDGE_API void ovcm_bridge_free(void *memory);

OVCM_BRIDGE_API int ovcm_decoder_create(
    uint32_t format_tag, unsigned sample_rate, unsigned channels,
    uint32_t average_bytes_per_second,
    const uint8_t *format_extra, size_t format_extra_size,
    ovcm_decoder **decoder);

// Explicit fallback for a Mode-1 stream whose initial BOS/header pages are
// absent from the first delivered packet (for example, a demuxer seek).
OVCM_BRIDGE_API int ovcm_decoder_create_headerless_mode1(
    uint32_t format_tag, unsigned sample_rate, unsigned channels,
    uint32_t average_bytes_per_second,
    const uint8_t *format_extra, size_t format_extra_size,
    ovcm_decoder **decoder);
// Test-only decoder setup matching a stream emitted by the active upstream
// encoder. Production Mode 3 decoding must use ovcm_decoder_create().
OVCM_BRIDGE_API int ovcm_decoder_create_upstream_mode3_for_test(
    uint32_t format_tag, unsigned sample_rate, unsigned channels,
    uint32_t average_bytes_per_second,
    const uint8_t *format_extra, size_t format_extra_size,
    ovcm_decoder **decoder);
OVCM_BRIDGE_API int ovcm_decoder_push(
    ovcm_decoder *decoder, const uint8_t *data, size_t size,
    uint8_t **pcm, size_t *pcm_size, int64_t *first_pcm_sample);
OVCM_BRIDGE_API int ovcm_decoder_finish(ovcm_decoder *decoder);
OVCM_BRIDGE_API int ovcm_decoder_reset(ovcm_decoder *decoder, int seek_preroll);
OVCM_BRIDGE_API void ovcm_decoder_destroy(ovcm_decoder *decoder);

OVCM_BRIDGE_API int ovcm_encoder_create(
    uint32_t format_tag, unsigned sample_rate, unsigned channels,
    uint32_t average_bytes_per_second,
    ovcm_encoder **encoder,
    uint8_t **format_extra, size_t *format_extra_size);
OVCM_BRIDGE_API int ovcm_encoder_push(
    ovcm_encoder *encoder, const uint8_t *interleaved_s16le,
    size_t pcm_size, int end_of_input,
    uint8_t **compressed, size_t *compressed_size);
OVCM_BRIDGE_API int ovcm_encoder_pad_to_rate(
    ovcm_encoder *encoder, uint32_t pcm_bytes_per_second,
    uint32_t compressed_bytes_per_second, size_t output_capacity,
    int end_of_stream, uint8_t **compressed, size_t *compressed_size);
OVCM_BRIDGE_API void ovcm_encoder_destroy(ovcm_encoder *encoder);

#ifdef __cplusplus
}
#endif
