#include "legacy_wave_format.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <initializer_list>
#include <stdexcept>
#include <string>

namespace {
using namespace vorbis_mf;

Bytes make_pcm(unsigned frames, unsigned rate) {
    Bytes pcm;
    pcm.reserve(size_t(frames) * 2);
    uint32_t noise_state = 0x91e10da5u ^ (rate * 33u);
    for (unsigned i = 0; i < frames; ++i) {
        const double t = double(i) / rate;
        noise_state = noise_state * 1664525u + 1013904223u;
        const int noise = int((noise_state >> 16) & 0x7fffu) - 16384;
        int value = int(7000.0 * std::sin(2.0 * 3.14159265358979323846 * 440.0 * t) +
                        3000.0 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * t) +
                        1600.0 * std::sin(2.0 * 3.14159265358979323846 * 6131.0 * t) +
                        noise / 5);
        if (i % 997u == 0u)
            value += 15000;
        value = std::max(-30000, std::min(30000, value));
        const uint16_t sample = uint16_t(int16_t(value));
        pcm.push_back(uint8_t(sample));
        pcm.push_back(uint8_t(sample >> 8));
    }
    return pcm;
}

Bytes decode(const Bytes& headers, const Bytes& compressed) {
    Decoder decoder(22050, 1, headers);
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
        // The original ACM dump contains 88 Mode 2 and 88 Mode 2+ profiles.
        // Mode 3 reconstruction uses the corresponding Mode 2/2+ setup pages.
        constexpr unsigned rate = 22050;
        constexpr unsigned channels = 1;
        constexpr uint32_t average = 21000;
        const Mode* mode = find_mode(0x6771);
        require(mode != nullptr, "Mode 3+ tag not found");

        unsigned profiles_checked = 0;
        for (const Mode* profile_mode : {find_mode(0x6751), find_mode(0x6771)}) {
            require(profile_mode != nullptr, "Mode 3 profile tag not found");
            for (unsigned profile_rate : rates) {
                for (unsigned profile_channels : {2u, 1u}) {
                    const int profile_row = row(profile_rate, profile_channels);
                    require(profile_row >= 0, "invalid profile row");
                    for (unsigned quality = 0; quality < 11; ++quality) {
                        const uint32_t profile_average =
                            bytes_per_sec[profile_row][quality];
                        const Bytes profile_extra = make_extra(
                            *profile_mode, profile_rate, profile_channels,
                            profile_average);
                        const LegacyMode3HeaderView fixed_view =
                            find_legacy_mode3_header(profile_rate, profile_channels,
                                profile_average, profile_mode->plus);
                        require(fixed_view.data && fixed_view.size,
                                "fixed table entry missing for a legacy profile");
                        const Bytes fixed_table(
                            fixed_view.data, fixed_view.data + fixed_view.size);
                        const Bytes fixed = decoder_headers(
                            *profile_mode, profile_rate, profile_channels,
                            profile_average, profile_extra.data(),
                            profile_extra.size(), true);
                        require(fixed == fixed_table,
                                "decoder did not select the fixed table entry");
                        const Bytes generated = decoder_headers(
                            *profile_mode, profile_rate, profile_channels,
                            profile_average, profile_extra.data(),
                            profile_extra.size(), false);
                        Encoder profile_encoder(profile_rate, profile_channels,
                                                 profile_average, *profile_mode);
                        const Bytes inband_headers =
                            profile_encoder.push(nullptr, 0, false);
                        require(inband_headers == fixed_table,
                                "Mode 3 encoder did not emit the original headers in-band");
                        if (fixed_table != generated) {
                            throw std::runtime_error(
                                "fixed/generated Setup Header mismatch: tag=" +
                                std::to_string(profile_mode->tag) +
                                " rate=" + std::to_string(profile_rate) +
                                " channels=" + std::to_string(profile_channels) +
                                " average=" + std::to_string(profile_average));
                        }
                        ++profiles_checked;
                    }
                }
            }
        }
        require(profiles_checked == 176, "did not check all 176 Mode 3 profiles");

        const Bytes extra = make_extra(*mode, rate, channels, average);
        const Bytes fixed_headers = decoder_headers(
            *mode, rate, channels, average, extra.data(), extra.size(), true);
        const Bytes generated_headers = decoder_headers(
            *mode, rate, channels, average, extra.data(), extra.size(), false);
        require(fixed_headers.size() == sizeof(mode3plus_mono_22050_21000_headers),
                "fixed Mode 3+ header size changed");
        require(std::equal(fixed_headers.begin(), fixed_headers.end(),
                           mode3plus_mono_22050_21000_headers),
                "full fixed table differs from the preserved sample header");
        require(!generated_headers.empty(), "generated Mode 3+ headers are empty");

        Encoder encoder(rate, channels, average, *mode);
        const Bytes inband_headers = encoder.push(nullptr, 0, false);
        require(inband_headers == fixed_headers,
                "representative Mode 3+ stream omitted its in-band headers");
        const Bytes input = make_pcm(22050 * 2, rate);
        const Bytes audio = encoder.push(input.data(), input.size(), true);
        require(!audio.empty(), "Mode 3+ encoder produced no audio pages");
        Bytes compressed = inband_headers;
        append(compressed, audio.data(), audio.size());

        const Bytes fixed_pcm = decode(fixed_headers, compressed);
        const Bytes generated_pcm = decode(generated_headers, compressed);
        require(!fixed_pcm.empty() && !generated_pcm.empty(),
                "one of the Mode 3+ decode paths produced no PCM");
        require(fixed_pcm.size() == generated_pcm.size(),
                "fixed-header and generated-header PCM lengths differ");
        require(fixed_pcm == generated_pcm,
                "fixed-header and generated-header PCM samples differ");
        require(fixed_headers == generated_headers,
                "fixed and generated Mode 3+ setup headers are not byte-identical");
        require(std::any_of(fixed_pcm.begin(), fixed_pcm.end(),
                            [](uint8_t value) { return value != 0; }),
                "Mode 3+ decode produced only zero PCM");

        std::cout << "Mode 3+ table ON/OFF: fixed_header_bytes="
                  << fixed_headers.size()
                  << " generated_header_bytes=" << generated_headers.size()
                  << " headers_byte_identical=yes"
                  << " profiles_checked=" << profiles_checked
                  << " decoded_pcm_bytes=" << fixed_pcm.size()
                  << " pcm_identical=yes\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
