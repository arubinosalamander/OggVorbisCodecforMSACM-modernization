#pragma once
#include "riff/riff.hpp"
#include "vorbis/vorbis.hpp"
#include <vector>
namespace ovcm::repair {
bool is_supported_mode1_sample_rate(std::uint32_t sample_rate) noexcept;
void validate_mode2_wave(const Bytes& bytes);
struct Mode2WaveSpec {
    std::uint16_t output_tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    std::uint16_t block_align = 1;
    std::uint16_t bits_per_sample = 16;
    Bytes version_prefix;
    Bytes profile_bundle;
    Bytes ogg_data;
    std::vector<Bytes> ancillary_chunks;
    bool add_fact_if_missing = false;
};
Bytes build_mode2_wave_common(const Mode2WaveSpec& spec);
} // namespace ovcm::repair
