// Keep container/streaming integration validation tied to the current shared decoder contract.
#include "ovcm_ffmpeg_bridge.h"

#include "legacy_wave_format.h"

#include <cstdlib>
#include <cstring>
#include <exception>
#include <memory>
#include <new>
#include <string>
#include <utility>

using namespace vorbis_mf;

struct ovcm_decoder {
    std::unique_ptr<Decoder> value;
};

struct ovcm_encoder {
    std::unique_ptr<Encoder> value;
    Mode mode{};
    unsigned sample_rate = 0;
    unsigned channels = 0;
    uint32_t average_bytes_per_second = 0;
};

namespace {
thread_local std::string last_error;

void clear_error() { last_error.clear(); }

int fail(const char *message) {
    last_error = message ? message : "unknown OVCM bridge error";
    return -1;
}

int fail(const std::exception& e) {
    return fail(e.what());
}

int copy_bytes(const Bytes& source, uint8_t **destination, size_t *size) {
    if (!destination || !size)
        return fail("null output argument");
    *destination = nullptr;
    *size = 0;
    if (source.empty())
        return 0;
    void *memory = std::malloc(source.size());
    if (!memory)
        return fail("out of memory");
    std::memcpy(memory, source.data(), source.size());
    *destination = static_cast<uint8_t *>(memory);
    *size = source.size();
    return 0;
}

const Mode *checked_mode(uint32_t tag) {
    if (tag > UINT16_MAX)
        return nullptr;
    return find_mode(static_cast<uint16_t>(tag));
}
}

extern "C" {

const char *ovcm_bridge_last_error(void) {
    return last_error.c_str();
}

void ovcm_bridge_free(void *memory) {
    std::free(memory);
}

int ovcm_decoder_create_with_profile(uint32_t format_tag,
                        unsigned sample_rate, unsigned channels,
                        uint32_t average_bytes_per_second,
                        const uint8_t *format_extra, size_t format_extra_size,
                        const uint8_t *external_profile,
                        size_t external_profile_size,
                        ovcm_decoder **decoder) {
    clear_error();
    if (!decoder)
        return fail("null decoder output");
    *decoder = nullptr;
    if (!format_extra || format_extra_size < 8)
        return fail("missing WAVEFORMATEX extra data");
    const Mode *mode = checked_mode(format_tag);
    if (!mode)
        return fail("unsupported legacy WAVE format tag");
    try {
        Bytes initial_headers;
        if (external_profile || external_profile_size) {
            constexpr size_t max_profile_size = 1024 * 1024;
            if (mode->number != 3)
                return fail("external profiles are supported only for Mode 3/3+");
            if (!external_profile || !external_profile_size)
                return fail("empty or null external profile data");
            if (external_profile_size > max_profile_size)
                return fail("external profile exceeds 1 MiB limit");
            initial_headers.assign(external_profile,
                external_profile + external_profile_size);
        } else {
            // Mode 1 uses in-band BOS headers; Modes 2/3 use their legacy
            // WAVEFORMATEX or fixed-table setup path.
            initial_headers = decoder_headers(*mode, sample_rate, channels,
                average_bytes_per_second, format_extra, format_extra_size);
        }
        std::unique_ptr<ovcm_decoder> result(new ovcm_decoder);
        result->value.reset(new Decoder(sample_rate, channels, initial_headers));
        *decoder = result.release();
        return 0;
    } catch (const std::exception& e) {
        return fail(e);
    } catch (...) {
        return fail("decoder initialization failed");
    }
}

int ovcm_decoder_create(uint32_t format_tag, unsigned sample_rate,
                        unsigned channels, uint32_t average_bytes_per_second,
                        const uint8_t *format_extra, size_t format_extra_size,
                        ovcm_decoder **decoder) {
    return ovcm_decoder_create_with_profile(format_tag, sample_rate, channels,
        average_bytes_per_second, format_extra, format_extra_size,
        nullptr, 0, decoder);
}

int ovcm_decoder_push(ovcm_decoder *decoder, const uint8_t *data, size_t size,
                      uint8_t **pcm, size_t *pcm_size,
                      int64_t *first_pcm_sample) {
    clear_error();
    if (!decoder || !decoder->value || !pcm || !pcm_size || !first_pcm_sample)
        return fail("invalid decoder push arguments");
    *pcm = nullptr;
    *pcm_size = 0;
    *first_pcm_sample = -1;
    try {
        Bytes output = decoder->value->push(data, size);
        *first_pcm_sample = decoder->value->last_pcm_start_sample();
        return copy_bytes(output, pcm, pcm_size);
    } catch (const std::exception& e) {
        return fail(e);
    } catch (...) {
        return fail("decoder push failed");
    }
}

int ovcm_decoder_finish(ovcm_decoder *decoder) {
    clear_error();
    if (!decoder || !decoder->value)
        return fail("invalid decoder");
    try {
        decoder->value->finish();
        return 0;
    } catch (const std::exception& e) {
        return fail(e);
    } catch (...) {
        return fail("decoder finish failed");
    }
}

int ovcm_decoder_reset(ovcm_decoder *decoder, int seek_preroll) {
    clear_error();
    if (!decoder || !decoder->value)
        return fail("invalid decoder");
    try {
        decoder->value->reset_for_seek(seek_preroll != 0);
        return 0;
    } catch (const std::exception& e) {
        return fail(e);
    } catch (...) {
        return fail("decoder reset failed");
    }
}

void ovcm_decoder_destroy(ovcm_decoder *decoder) {
    delete decoder;
}

int ovcm_encoder_create(uint32_t format_tag, unsigned sample_rate,
                        unsigned channels, uint32_t average_bytes_per_second,
                        ovcm_encoder **encoder, uint8_t **format_extra,
                        size_t *format_extra_size) {
    clear_error();
    if (!encoder || !format_extra || !format_extra_size)
        return fail("null encoder output");
    *encoder = nullptr;
    *format_extra = nullptr;
    *format_extra_size = 0;
    const Mode *mode = checked_mode(format_tag);
    if (!mode)
        return fail("unsupported legacy WAVE format tag");
    try {
        std::unique_ptr<ovcm_encoder> result(new ovcm_encoder);
        result->mode = *mode;
        result->sample_rate = sample_rate;
        result->channels = channels;
        result->value.reset(new Encoder(sample_rate, channels,
            average_bytes_per_second, *mode));
        result->average_bytes_per_second = average_bytes_per_second;
        if (mode->number == 3) {
            const uint32_t canonical = canonical_average_bytes_per_second(
                sample_rate, channels, average_bytes_per_second);
            if (!canonical)
                return fail("could not select a canonical Mode 3 profile rate");
            result->average_bytes_per_second = canonical;
        }
        Bytes extra = make_extra(*mode, sample_rate, channels,
            result->average_bytes_per_second);
        if (copy_bytes(extra, format_extra, format_extra_size) < 0)
            return -1;
        *encoder = result.release();
        return 0;
    } catch (const std::exception& e) {
        ovcm_bridge_free(*format_extra);
        *format_extra = nullptr;
        *format_extra_size = 0;
        return fail(e);
    } catch (...) {
        ovcm_bridge_free(*format_extra);
        *format_extra = nullptr;
        *format_extra_size = 0;
        return fail("encoder initialization failed");
    }
}

int ovcm_encoder_get_profile(ovcm_encoder *encoder,
                            uint8_t **profile, size_t *profile_size) {
    clear_error();
    if (!encoder || !encoder->value || !profile || !profile_size)
        return fail("invalid encoder profile arguments");
    *profile = nullptr;
    *profile_size = 0;
    if (encoder->mode.number != 3)
        return fail("profile export is supported only for Mode 3/3+");
    return copy_bytes(encoder->value->headers, profile, profile_size);
}

int ovcm_encoder_get_average_bytes_per_second(
    ovcm_encoder *encoder, uint32_t *average_bytes_per_second) {
    clear_error();
    if (!encoder || !encoder->value || !average_bytes_per_second)
        return fail("invalid encoder average-rate arguments");
    *average_bytes_per_second = encoder->average_bytes_per_second;
    return 0;
}

int ovcm_encoder_push(ovcm_encoder *encoder, const uint8_t *interleaved_s16le,
                      size_t pcm_size, int end_of_input,
                      uint8_t **compressed, size_t *compressed_size) {
    clear_error();
    if (!encoder || !encoder->value || !compressed || !compressed_size)
        return fail("invalid encoder push arguments");
    *compressed = nullptr;
    *compressed_size = 0;
    try {
        Bytes output = encoder->value->push(interleaved_s16le, pcm_size,
            end_of_input != 0);
        return copy_bytes(output, compressed, compressed_size);
    } catch (const std::exception& e) {
        return fail(e);
    } catch (...) {
        return fail("encoder push failed");
    }
}

int ovcm_encoder_pad_to_rate(ovcm_encoder *encoder,
                             uint32_t pcm_bytes_per_second,
                             uint32_t compressed_bytes_per_second,
                             size_t output_capacity, int end_of_stream,
                             uint8_t **compressed, size_t *compressed_size) {
    clear_error();
    if (!encoder || !encoder->value || !compressed || !compressed_size)
        return fail("invalid encoder padding arguments");
    *compressed = nullptr;
    *compressed_size = 0;
    try {
        Bytes output = encoder->value->pad_to_rate(pcm_bytes_per_second,
            compressed_bytes_per_second, output_capacity,
            end_of_stream != 0);
        if (output.size() > output_capacity)
            return fail("legacy padding exceeded output capacity");
        return copy_bytes(output, compressed, compressed_size);
    } catch (const std::exception& e) {
        return fail(e);
    } catch (...) {
        return fail("encoder padding failed");
    }
}

void ovcm_encoder_destroy(ovcm_encoder *encoder) {
    delete encoder;
}

}
