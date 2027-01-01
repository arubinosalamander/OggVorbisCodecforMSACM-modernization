#include "mode1_repair.hpp"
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
        const auto stream = parse_vorbis_headers(complete, true, 1024U * 1024U, true);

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
        const auto plus_riff = RiffDocument::parse(plus_bytes, "WAVE");
        const auto no_parent = static_cast<std::size_t>(-1);
        std::size_t plus_data_index = no_parent;
        for (std::size_t i = 0; i < plus_riff.chunks.size(); ++i) {
            if (plus_riff.chunks[i].parent == no_parent &&
                plus_riff.chunks[i].id_string() == "data") {
                if (plus_data_index != no_parent)
                    throw std::runtime_error("real Mode 1+ WAVE has multiple data chunks");
                plus_data_index = i;
            }
        }
        if (plus_data_index == no_parent)
            throw std::runtime_error("real Mode 1+ WAVE has no data chunk");
        const auto& plus_data = plus_riff.chunks[plus_data_index];
        const auto plus_begin = static_cast<std::size_t>(plus_data.payload_offset);
        const auto plus_end = static_cast<std::size_t>(plus_data.payload_offset + plus_data.payload_size);
        const Bytes plus_ogg(plus_bytes.begin() + static_cast<std::ptrdiff_t>(plus_begin),
                             plus_bytes.begin() + static_cast<std::ptrdiff_t>(plus_end));
        const auto plus_stream = parse_vorbis_headers(plus_ogg, true);
        const auto repaired_plus = parse_mode1_wave(plus_bytes);
        if (repaired_plus.tag != 0x676fU ||
            repaired_plus.audio_pages != plus_stream.audio_pages ||
            repaired_plus.profile_bundle != plus_stream.bundle)
            throw std::runtime_error("Mode 1+ WAVE parser did not isolate the primary stream");
        const auto plus_mode2 = build_mode2_wave(repaired_plus);
        validate_mode2_wave(plus_mode2);
        const auto plus_mode2_riff = RiffDocument::parse(plus_mode2, "WAVE");
        bool normalized_fact = false;
        for (const auto index : plus_mode2_riff.children_of(no_parent)) {
            const auto& chunk = plus_mode2_riff.chunks[index];
            if (chunk.id_string() != "fact") continue;
            const auto fp = static_cast<std::size_t>(chunk.payload_offset);
            const std::uint32_t fact_count =
                static_cast<std::uint32_t>(plus_mode2[fp]) |
                (static_cast<std::uint32_t>(plus_mode2[fp + 1U]) << 8U) |
                (static_cast<std::uint32_t>(plus_mode2[fp + 2U]) << 16U) |
                (static_cast<std::uint32_t>(plus_mode2[fp + 3U]) << 24U);
            normalized_fact = fact_count == plus_stream.terminal_granule;
        }
        if (!normalized_fact)
            throw std::runtime_error("Mode 1+ Mode 2 output fact was not normalized to primary EOS granule");
        if (plus_stream.audio_pages.size() >= plus_ogg.size())
            throw std::runtime_error("real Mode 1+ auxiliary padding pages were not filtered");

        Mode3WaveInput plus_input;
        plus_input.sample_rate = plus_stream.sample_rate;
        plus_input.channels = plus_stream.channels;
        plus_input.audio_serial = plus_stream.serial;
        plus_input.terminal_granule = plus_stream.terminal_granule;
        plus_input.ogg_data = plus_stream.data_pages;

        Mode3ProfileCandidate plus_candidate;
        plus_candidate.sample_rate = plus_stream.sample_rate;
        plus_candidate.channels = plus_stream.channels;
        plus_candidate.bundle = plus_stream.bundle;

        const auto plus_decoded = decode_mode3_candidate(plus_input, plus_candidate);
        if (!plus_decoded.success)
            throw std::runtime_error("real Mode 1+ WAVE primary stream did not decode: " + plus_decoded.error);
        if (!plus_decoded.matches_terminal_granule)
            throw std::runtime_error("real Mode 1+ WAVE decoded sample count differs from terminal granule");
        std::cout << "Real Mode 1+ WAVE external-profile decode passed; decoded "
                  << plus_decoded.decoded_sample_count << " sample frames.\n";

        const Bytes plus_avi_bytes = read_fixture(root / "test-data" / "avi" / "ovcm-676f.avi");
        const auto plus_avi = parse_mode1_avi(plus_avi_bytes);
        const auto plus_avi_mode2 = build_mode2_wave(plus_avi);
        validate_mode2_wave(plus_avi_mode2);
        const auto plus_avi_mode2_riff = RiffDocument::parse(plus_avi_mode2, "WAVE");
        bool plus_avi_data_preserved = false;
        for (const auto index : plus_avi_mode2_riff.children_of(static_cast<std::size_t>(-1))) {
            const auto& chunk = plus_avi_mode2_riff.chunks[index];
            if (chunk.id_string() != "data") continue;
            const auto offset = static_cast<std::size_t>(chunk.payload_offset);
            const auto end = offset + static_cast<std::size_t>(chunk.payload_size);
            plus_avi_data_preserved =
                Bytes(plus_avi_mode2.begin() + static_cast<std::ptrdiff_t>(offset),
                      plus_avi_mode2.begin() + static_cast<std::ptrdiff_t>(end)) ==
                plus_avi.data_pages;
        }
        if (!plus_avi_data_preserved)
            throw std::runtime_error("real Mode 1+ AVI Mode 2 output did not preserve data pages");
        Bytes plus_avi_complete = plus_avi.profile_bundle;
        plus_avi_complete.insert(plus_avi_complete.end(),
                                 plus_avi.data_pages.begin(), plus_avi.data_pages.end());
        const auto plus_avi_stream = parse_vorbis_headers(plus_avi_complete, true, 1024U * 1024U, true);
        Mode3WaveInput plus_avi_input;
        plus_avi_input.sample_rate = plus_avi.sample_rate;
        plus_avi_input.channels = plus_avi.channels;
        plus_avi_input.audio_serial = plus_avi_stream.serial;
        plus_avi_input.terminal_granule = plus_avi_stream.terminal_granule;
        plus_avi_input.ogg_data = plus_avi.data_pages;
        Mode3ProfileCandidate plus_avi_candidate;
        plus_avi_candidate.sample_rate = plus_avi.sample_rate;
        plus_avi_candidate.channels = static_cast<std::uint8_t>(plus_avi.channels);
        plus_avi_candidate.bundle = plus_avi.profile_bundle;
        const auto plus_avi_decoded = decode_mode3_candidate(plus_avi_input, plus_avi_candidate);
        if (!plus_avi_decoded.success)
            throw std::runtime_error("real Mode 1+ AVI did not decode: " + plus_avi_decoded.error);
        if (!plus_avi_decoded.matches_terminal_granule)
            throw std::runtime_error("real Mode 1+ AVI decoded sample count differs from terminal granule");
        std::cout << "Real Mode 1+ AVI external-profile decode passed; decoded "
                  << plus_avi_decoded.decoded_sample_count << " sample frames.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 1 AVI decode test failed: " << error.what() << '\n';
        return 1;
    }
}
