#include "mode3_profile_decode.hpp"
#include "encoder.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

int main() {
    try {
        constexpr unsigned rate = 44100;
        constexpr unsigned channels = 2;
        constexpr unsigned frames = 8192;
        const auto* mode = vorbis_mf::find_mode(0x6751);
        if (!mode) throw std::runtime_error("upstream Mode 3 tag not found");
        const std::uint32_t average = 56000;
        vorbis_mf::Encoder encoder(rate, channels, average, *mode);
        Bytes pcm;
        pcm.reserve(static_cast<std::size_t>(frames) * channels * 2U);
        for (unsigned i = 0; i < frames; ++i) {
            const double phase = 2.0 * 3.14159265358979323846 * 440.0 *
                                 static_cast<double>(i) / rate;
            const auto sample = static_cast<std::int16_t>(12000.0 * std::sin(phase));
            const auto value = static_cast<std::uint16_t>(sample);
            for (unsigned channel = 0; channel < channels; ++channel) {
                pcm.push_back(static_cast<std::uint8_t>(value));
                pcm.push_back(static_cast<std::uint8_t>(value >> 8U));
            }
        }
        const Bytes compressed = encoder.push(pcm.data(), pcm.size(), true);
        if (compressed.empty()) throw std::runtime_error("upstream encoder produced no Mode 3 data");

        Mode3WaveInput input;
        input.tag = 0x6751;
        input.channels = channels;
        input.sample_rate = rate;
        input.average_bytes_per_second = average;
        input.ogg_data = compressed;
        input.terminal_granule = frames;
        input.fact_sample_count = frames;

        Mode3ProfileCandidate candidate;
        candidate.sample_rate = rate;
        candidate.channels = channels;
        candidate.bundle = encoder.headers;
        const auto decoded = decode_mode3_candidate(input, candidate);
        if (!decoded.success)
            throw std::runtime_error("candidate decode failed: " + decoded.error);
        if (decoded.decoded_sample_count == 0U)
            throw std::runtime_error("candidate decode returned no PCM");
        std::cout << "Repair Mode 3 candidate decode test passed; decoded "
                  << decoded.decoded_sample_count << " samples\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 candidate decode test failed: "
                  << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
