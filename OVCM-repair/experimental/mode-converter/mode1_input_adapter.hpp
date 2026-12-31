#pragma once

#include "mode2/mode2.hpp"
#include "mode2_profile_adapter.hpp"

namespace ovcm::repair::mode_converter {

struct Mode1WaveExtraction {
    std::uint16_t format_tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    std::uint16_t block_align = 1;
    std::uint16_t bits_per_sample = 16;
    Bytes version_prefix;
    Bytes profile_bundle;
    Bytes ogg_data;
    std::vector<Bytes> ancillary_chunks;
};

Mode1WaveExtraction extract_mode1_wave(const Bytes& mode1_wave);
Bytes build_mode2_wave_from_mode1(const Mode1WaveExtraction& input);
Mode2ProfileIdentification identify_mode1_wave(
    const Bytes& mode1_wave,
    const std::vector<profile::HeaderProfile>& catalog);

} // namespace ovcm::repair::mode_converter
