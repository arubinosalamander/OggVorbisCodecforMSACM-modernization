#pragma once

#include "decoder.h"
#include "legacy_mode3_headers.h"

#ifndef OVCM_MODE3_USE_DYNAMIC_HEADERS
#define OVCM_MODE3_USE_DYNAMIC_HEADERS 0
#endif

#include <cstring>

namespace vorbis_mf {

inline void put32(Bytes& bytes, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(uint8_t(value >> (8 * i)));
}

inline Bytes make_extra(Mode mode, unsigned rate, unsigned channels,
                        uint32_t average_bytes_per_second) {
    Bytes extra;
    put32(extra, acm_version);
    put32(extra, vorbis_version);
    if (mode.number == 2) {
        Encoder encoder(rate, channels, average_bytes_per_second, mode);
        append(extra, encoder.headers.data(), encoder.headers.size());
        if (extra.size() & 1)
            extra.push_back(0);
    } else if (mode.number == 3) {
        // The WAVE average byte rate may be normalized to the completed VBR
        // payload duration. Preserve the legacy profile selector separately.
        append(extra, "OVM3", 4);
        put32(extra, average_bytes_per_second);
    }
    require(extra.size() <= 65535, "extra too large");
    return extra;
}

inline uint32_t mode3_profile_average_bytes_per_second(
    uint32_t average_bytes_per_second, const uint8_t* extra,
    size_t extra_size) {
    if (extra && extra_size >= 10 &&
        extra[8] == 'O' && extra[9] == 'V') {
        require(extra_size >= 16 &&
                std::memcmp(extra + 8, "OVM3", 4) == 0,
                "truncated or invalid Mode 3 profile metadata");
        return uint32_t(extra[12]) |
            (uint32_t(extra[13]) << 8) |
            (uint32_t(extra[14]) << 16) |
            (uint32_t(extra[15]) << 24);
    }
    return average_bytes_per_second;
}

inline Bytes decoder_headers(Mode mode, unsigned rate, unsigned channels,
                             uint32_t average_bytes_per_second,
                             const uint8_t *extra, size_t extra_size,
                             bool use_dynamic_mode3_headers =
                                 (OVCM_MODE3_USE_DYNAMIC_HEADERS != 0)) {
    require(extra && extra_size >= 8, "missing Vorbis format extra");
    // Mode 1's authoritative RC3 Vorbis headers are carried in-band.
    if (mode.number == 1)
        return {};
    if (mode.number == 2) {
        require(extra_size > 8, "missing mode 2 headers");
        size_t pos = 8;
        while (pos + 27 <= extra_size &&
               std::memcmp(extra + pos, "OggS", 4) == 0) {
            size_t segments = extra[pos + 26];
            require(pos + 27 + segments <= extra_size, "truncated Ogg lacing");
            size_t body = 0;
            for (size_t i = 0; i < segments; ++i)
                body += extra[pos + 27 + i];
            require(body <= extra_size - (pos + 27 + segments),
                    "truncated Ogg page");
            pos += 27 + segments + body;
        }
        require(pos > 8 &&
                (pos == extra_size ||
                 (pos + 1 == extra_size && extra[pos] == 0)),
                "invalid header pages");
        return Bytes(extra + 8, extra + pos);
    }
    if (mode.number == 3) {
        // Fixed RC3 dump.inl table is the shipping default. Dynamic RC3
        // generation is retained as an explicit comparison option.
        const uint32_t profile_average =
            mode3_profile_average_bytes_per_second(
                average_bytes_per_second, extra, extra_size);
        if (!use_dynamic_mode3_headers) {
            const LegacyMode3HeaderView view = find_legacy_mode3_header(
                rate, channels, profile_average, mode.plus);
            require(view.data && view.size,
                    "no fixed RC3 Mode 3 setup header for this WAVE profile");
            return Bytes(view.data, view.data + view.size);
        }
        Encoder encoder(rate, channels, profile_average, mode);
        return encoder.headers;
    }
    Encoder encoder(rate, channels, average_bytes_per_second, mode);
    return encoder.headers;
}

inline bool valid_pcm(unsigned rate, unsigned channels, unsigned bits) {
    return bits == 16 && row(rate, channels) >= 0;
}

} // namespace vorbis_mf
