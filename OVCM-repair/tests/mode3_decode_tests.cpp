#include "mode3_profile_decode.hpp"
#include "mode3_candidate_assessment.hpp"
#include "encoder.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

namespace {
void four(Bytes& bytes, const char* value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value[i]));
}
void u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void append_chunk(Bytes& out, const char* id, const Bytes& payload) {
    four(out, id); u32(out, static_cast<std::uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0) out.push_back(0);
}
Bytes wrap_mode3_wave(const Bytes& audio, unsigned rate, unsigned channels,
                      std::uint32_t average) {
    Bytes fmt;
    u16(fmt, 0x6751); u16(fmt, static_cast<std::uint16_t>(channels));
    u32(fmt, rate); u32(fmt, average); u16(fmt, 1); u16(fmt, 16); u16(fmt, 8);
    u32(fmt, 0x20020201); u32(fmt, 0x20011231);
    Bytes wave;
    four(wave, "RIFF"); u32(wave, 0); four(wave, "WAVE");
    append_chunk(wave, "fmt ", fmt);
    append_chunk(wave, "data", audio);
    const auto size = static_cast<std::uint32_t>(wave.size() - 8U);
    for (unsigned i = 0; i < 4; ++i)
        wave[4 + i] = static_cast<std::uint8_t>(size >> (8U * i));
    return wave;
}
}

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

        const auto wave_bytes = wrap_mode3_wave(compressed, rate, channels, average);
        const Mode3WaveInput input = parse_mode3_wave(wave_bytes);
        if (input.terminal_granule == 0U)
            throw std::runtime_error("Mode 3 parser did not recover the terminal granule");

        Mode3ProfileCandidate candidate;
        candidate.sample_rate = rate;
        candidate.channels = channels;
        candidate.bundle = encoder.headers;
        const auto decoded = decode_mode3_candidate(input, candidate);
        if (!decoded.success)
            throw std::runtime_error("candidate decode failed: " + decoded.error);
        if (decoded.decoded_sample_count == 0U)
            throw std::runtime_error("candidate decode returned no PCM");
        if (!decoded.matches_terminal_granule)
            throw std::runtime_error("decoded PCM sample count differs from the Ogg terminal granule");

        Mode3ProfileCatalog catalog;
        Mode3ProfileRecord record;
        record.family = Mode3ProfileFamily::UpstreamLibvorbis;
        record.sample_rate = rate;
        record.channels = static_cast<std::uint8_t>(channels);
        record.average_bytes_per_second = average;
        record.bundle = encoder.headers;
        catalog.add(record);
        const auto candidates = catalog.find(rate, channels, average, 0U);
        const auto assessment = assess_mode3_candidates(input, candidates);
        if (assessment.structurally_consistent_indices.size() != 1U ||
            assessment.structurally_consistent_indices.front() != 0U ||
            assessment.exact_profile_proven)
            throw std::runtime_error("end-to-end candidate assessment did not identify one structurally consistent profile");

        std::cout << "Repair Mode 3 candidate decode test passed; decoded " 
                  << decoded.decoded_sample_count << " samples\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 candidate decode test failed: "
                  << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
