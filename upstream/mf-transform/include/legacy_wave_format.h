#pragma once

#include "decoder.h"
#include "legacy_mode3_headers.generated.h"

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

inline uint32_t mode3_profile_average_bytes_per_second(
    uint32_t average_bytes_per_second, const uint8_t* extra,
    size_t extra_size) {
    if (extra && extra_size >= 16 && std::memcmp(extra + 8, "OVM3", 4) == 0) {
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
                             bool reconstruct_mode1_for_headerless_input = false) {
    require(extra && extra_size >= 8, "missing Vorbis format extra");
    // Mode 1's in-band pages are the authoritative legacy setup. Do not
    // synthesize replacement headers with the active encoder: upstream
    // libvorbis selects different setup templates from RC3, which makes
    // otherwise valid RC3 Mode-1 audio decode as noise. The Decoder parses
    // these pages from the data stream and retains the setup across seeks.
    if (mode.number == 1 && !reconstruct_mode1_for_headerless_input)
        return {};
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
        // Mode 3/3p contain no setup pages in-band or in WAVEFORMATEX.
        // Reuse the exact RC3 setup profile; upstream-generated templates
        // differ and decode RC3 packets to unrelated PCM.
        // The DirectShow seek-fixture generator normalizes nAvgBytesPerSec
        // for WAVE Parser byte seeking. Its private OVM3 extension preserves
        // the original RC3 profile rate separately from that parser hint.
        const uint32_t profile_average =
            mode3_profile_average_bytes_per_second(
                average_bytes_per_second, extra, extra_size);
        Bytes headers = mode3_headers_for_profile(
            rate, channels, profile_average);
        require(!headers.empty(),
                "no RC3 Mode 3 setup header for this WAVE profile");
        return headers;
    }
    Encoder encoder(rate, channels, average_bytes_per_second, mode);
    return encoder.headers;
}

inline bool valid_pcm(unsigned rate, unsigned channels, unsigned bits) {
    return bits == 16 && row(rate, channels) >= 0;
}

} // namespace vorbis_mf
