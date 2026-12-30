#include "legacy_wave_format.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace vorbis_mf;

Bytes make_pcm(unsigned frames, unsigned rate, unsigned channels) {
    Bytes pcm;
    pcm.reserve(size_t(frames) * channels * 2);
    uint32_t noise_state = 0x91e10da5u ^ (rate * 33u) ^ (channels * 0x9e3779b9u);
    for (unsigned i = 0; i < frames; ++i) {
        const double t = double(i) / rate;
        for (unsigned channel = 0; channel < channels; ++channel) {
            noise_state = noise_state * 1664525u + 1013904223u;
            const int noise = int((noise_state >> 16) & 0x7fffu) - 16384;
            const double phase = channel ? 0.41 : 0.0;
            int value = int(7000.0 * std::sin(2.0 * 3.14159265358979323846 * 440.0 * t + phase) +
                            3000.0 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * t + phase * 0.5) +
                            1600.0 * std::sin(2.0 * 3.14159265358979323846 * 6131.0 * t) +
                            noise / 5);
            if (i % 997u == 0u)
                value += channel ? -15000 : 15000;
            value = std::max(-30000, std::min(30000, value));
            const uint16_t sample = uint16_t(int16_t(value));
            pcm.push_back(uint8_t(sample));
            pcm.push_back(uint8_t(sample >> 8));
        }
    }
    return pcm;
}

Bytes decode(const Bytes& headers, const Bytes& compressed,
             unsigned rate, unsigned channels) {
    Decoder decoder(rate, channels, headers);
    Bytes pcm;
    for (size_t offset = 0; offset < compressed.size();) {
        const size_t count = std::min<size_t>(113, compressed.size() - offset);
        Bytes part = decoder.push(compressed.data() + offset, count);
        if (!part.empty())
            append(pcm, part.data(), part.size());
        offset += count;
    }
    decoder.finish();
    return pcm;
}
}

int main() {
    try {
        unsigned profiles_checked = 0;
        for (const Mode* mode : {find_mode(0x6751), find_mode(0x6771)}) {
            require(mode != nullptr, "Mode 3 profile tag not found");
            for (unsigned rate : rates) {
                for (unsigned channels : {1u, 2u}) {
                    const int profile_row = row(rate, channels);
                    require(profile_row >= 0, "invalid Mode 3 profile row");
                    for (unsigned quality = 0; quality < 11; ++quality) {
                        const uint32_t average = bytes_per_sec[profile_row][quality];
                        const Bytes extra = make_extra(*mode, rate, channels, average);
                        const LegacyMode3HeaderView reference_view =
                            find_legacy_mode3_header(rate, channels, average, mode->plus);
                        require(reference_view.data && reference_view.size,
                                "original ACM reference entry missing");
                        const Bytes reference(reference_view.data,
                                               reference_view.data + reference_view.size);
                        const Bytes fixed = decoder_headers(*mode, rate, channels,
                            average, extra.data(), extra.size(), false);
                        const Bytes dynamic = decoder_headers(*mode, rate, channels,
                            average, extra.data(), extra.size(), true);
                        const Bytes default_headers = decoder_headers(*mode, rate,
                            channels, average, extra.data(), extra.size());
                        require(fixed == reference,
                                "fixed product table differs from original ACM dump");
                        if (dynamic != reference) {
                            throw std::runtime_error(
                                "dynamic/reference header mismatch: tag=" +
                                std::to_string(mode->tag) + " rate=" +
                                std::to_string(rate) + " channels=" +
                                std::to_string(channels) + " average=" +
                                std::to_string(average));
                        }
#if OVCM_MODE3_USE_DYNAMIC_HEADERS
                        require(default_headers == dynamic,
                                "dynamic-option default did not select generated headers");
#else
                        require(default_headers == fixed,
                                "default product build did not select fixed table");
#endif
                        const Bytes input = make_pcm(8192, rate, channels);
                        Encoder encoder(rate, channels, average, *mode);
                        const Bytes inband_headers = encoder.push(nullptr, 0, false);
                        require(inband_headers == reference,
                                "Mode 3 encoder did not emit the original headers in-band");
                        const Bytes audio = encoder.push(input.data(), input.size(), true);
                        require(!audio.empty(), "profile encoder produced no compressed audio");
                        Bytes compressed = inband_headers;
                        append(compressed, audio.data(), audio.size());
                        const Bytes reference_pcm = decode(reference, compressed, rate, channels);
                        const Bytes fixed_pcm = decode(fixed, compressed, rate, channels);
                        const Bytes dynamic_pcm = decode(dynamic, compressed, rate, channels);
                        require(!reference_pcm.empty() && !fixed_pcm.empty() && !dynamic_pcm.empty(),
                                "profile decode produced no PCM");
                        require(reference_pcm == fixed_pcm,
                                "fixed table decoded PCM differs from original ACM reference");
                        require(reference_pcm == dynamic_pcm,
                                "dynamic decoded PCM differs from original ACM reference");
                        ++profiles_checked;
                    }
                }
            }
        }
        require(profiles_checked == 176, "did not validate all 176 Mode 3/3+ profiles");
#if OVCM_MODE3_USE_DYNAMIC_HEADERS
        constexpr const char* default_mode = "dynamic";
#else
        constexpr const char* default_mode = "fixed-table";
#endif
        std::cout << "Mode 3 RC3 comparison: profiles_checked=" << profiles_checked
                  << " fixed_headers_match_dump=yes dynamic_headers_match_dump=yes"
                  << " decoded_pcm_matches=yes configured_default=" << default_mode << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
