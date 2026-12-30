#include "avi_repair.hpp"
#include "mode3_profile_decode.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

namespace {
Bytes read_fixture(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot open canonical Mode 1 fixture");
    Bytes bytes(std::istreambuf_iterator<char>(file), {});
    file.close();
    return bytes;
}
}

int main() {
    try {
        const auto root = std::filesystem::path(OVCM_REPAIR_REPO_ROOT);
        const Bytes avi_bytes = read_fixture(root / "test-data" / "avi" / "ovcm-674f.avi");
        const auto recovered = parse_mode1_avi(avi_bytes);
        Bytes complete = recovered.profile_bundle;
        complete.insert(complete.end(), recovered.audio_pages.begin(), recovered.audio_pages.end());
        const auto stream = parse_vorbis_headers(complete, true);

        Mode3WaveInput input;
        input.sample_rate = recovered.sample_rate;
        input.channels = recovered.channels;
        input.audio_serial = stream.serial;
        input.terminal_granule = stream.terminal_granule;
        input.ogg_data = recovered.audio_pages;

        Mode3ProfileCandidate candidate;
        candidate.sample_rate = recovered.sample_rate;
        candidate.channels = static_cast<std::uint8_t>(recovered.channels);
        candidate.bundle = recovered.profile_bundle;

        const auto decoded = decode_mode3_candidate(input, candidate);
        if (!decoded.success)
            throw std::runtime_error("canonical AVI recovered stream did not decode: " + decoded.error);
        if (!decoded.matches_terminal_granule)
            throw std::runtime_error("canonical AVI decoded sample count differs from terminal granule");

        std::cout << "Canonical Mode 1 AVI external-profile decode passed; decoded "
                  << decoded.decoded_sample_count << " sample frames.\n";
        const Bytes plus_bytes = read_fixture(root / "test-data" / "wav" / "ovcm-676f.wav");
        const auto plus = parse_mode1_wave(plus_bytes);
        Bytes plus_complete = plus.profile_bundle;
        plus_complete.insert(plus_complete.end(), plus.audio_pages.begin(), plus.audio_pages.end());
        const auto plus_stream = parse_vorbis_headers(plus_complete, true);

        Mode3WaveInput plus_input;
        plus_input.sample_rate = plus.sample_rate;
        plus_input.channels = plus.channels;
        plus_input.audio_serial = plus_stream.serial;
        plus_input.terminal_granule = plus_stream.terminal_granule;
        plus_input.ogg_data = plus.audio_pages;

        Mode3ProfileCandidate plus_candidate;
        plus_candidate.sample_rate = plus.sample_rate;
        plus_candidate.channels = static_cast<std::uint8_t>(plus.channels);
        plus_candidate.bundle = plus.profile_bundle;

        const auto plus_decoded = decode_mode3_candidate(plus_input, plus_candidate);
        if (!plus_decoded.success)
            throw std::runtime_error("real Mode 1+ WAVE primary stream did not decode: " + plus_decoded.error);
        if (!plus_decoded.matches_terminal_granule)
            throw std::runtime_error("real Mode 1+ WAVE decoded sample count differs from terminal granule");
        std::cout << "Real Mode 1+ WAVE external-profile decode passed; decoded "
                  << plus_decoded.decoded_sample_count << " sample frames.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 1 AVI decode test failed: " << error.what() << '\n';
        return 1;
    }
}
