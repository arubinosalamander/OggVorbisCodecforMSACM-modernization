#pragma once

#include "decoder.h"
#include "legacy_mode3_headers.h"
#include "legacy_mode3_headers_generated.h"

#include <cstring>

namespace vorbis_mf {

inline void put32(Bytes& bytes, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(uint8_t(value >> (8 * i)));
}

// WAVEFORMATEX followed by two little-endian version DWORDs and optional pages.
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
                             const uint8_t *extra, size_t extra_size,
                             bool allow_legacy_fixed_headers = true) {
    require(extra && extra_size >= 8, "missing Vorbis format extra");
    // Mode 1 carries its authoritative RC3 Vorbis headers in-band.
    // Never replace them with headers synthesized by the active encoder:
    // upstream setup templates differ from RC3 and corrupt Mode 1 decoding.
    // Decoder parses the original headers from the stream and retains setup
    // across seeks.
    if (mode.number == 1) {
        // This isolated experiment links the preserved RC3 encoder. Recreate
        // its exact setup pages so AVI splitters may begin at audio page 2
        // without delivering the original in-band BOS/header pages. Decoder
        // skips duplicate in-band headers when a complete stream is present.
        Encoder encoder(rate, channels, average_bytes_per_second, mode);
        return encoder.headers;
    }
    if (mode.number == 2) {
        require(extra_size > 8, "missing mode 2 headers");
        // cbSize is word-aligned; the final alignment byte is not an Ogg page.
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
        // Legacy Mode 3 stores no headers in the WAVEFORMATEX extension.
        // Reconstruct them using the original mode-specific encoder rules.
        if (allow_legacy_fixed_headers) {
            const int profile_row = row(rate, channels);
            if (profile_row >= 0) {
                const int profile = quality_index(
                    rate, channels, average_bytes_per_second);
                if (profile >= 0) {
                    const uint32_t canonical_average =
                        bytes_per_sec[profile_row][profile];
                    const LegacyMode3HeaderView fixed = find_legacy_mode3_header(
                        rate, channels, canonical_average, mode.plus);
                    if (fixed.data && fixed.size)
                        return Bytes(fixed.data, fixed.data + fixed.size);
                }
            }
        }
    }
    Encoder encoder(rate, channels, average_bytes_per_second, mode);
    return encoder.headers;
}

inline bool valid_pcm(unsigned rate, unsigned channels, unsigned bits) {
    return bits == 16 && row(rate, channels) >= 0;
}

} // namespace vorbis_mf
