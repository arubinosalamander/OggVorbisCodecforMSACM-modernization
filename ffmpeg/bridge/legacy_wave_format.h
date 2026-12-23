#pragma once

/*
 * Platform-neutral copy of the OVCM-M WAVEFORMATEX interpretation used by
 * the FFmpeg bridge. Keep these rules aligned with mf-transform/include/
 * wave_format.h; the bridge must not depend on Windows Media Foundation
 * headers just to expose the same legacy codec contract on other hosts.
 */
#include "../../mf-transform/include/decoder.h"
#include "../../mf-transform/include/legacy_mode3_headers.h"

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
    }
    require(extra.size() <= 65535, "extra too large");
    return extra;
}

inline Bytes decoder_headers(Mode mode, unsigned rate, unsigned channels,
                             uint32_t average_bytes_per_second,
                             const uint8_t *extra, size_t extra_size) {
    require(extra && extra_size >= 8, "missing Vorbis format extra");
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
        if (mode.plus && rate == 22050 && channels == 1 &&
            average_bytes_per_second == 21000) {
            return Bytes(mode3plus_mono_22050_21000_headers,
                mode3plus_mono_22050_21000_headers +
                sizeof(mode3plus_mono_22050_21000_headers));
        }
    }
    Encoder encoder(rate, channels, average_bytes_per_second, mode);
    return encoder.headers;
}

} // namespace vorbis_mf
