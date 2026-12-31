#pragma once
#include "repair_format.hpp"
namespace ovcm::repair {
struct Mode1Wave {
    std::uint16_t tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    std::uint16_t block_align = 0;
    std::uint16_t bits_per_sample = 0;
    Bytes version_prefix;
    Bytes profile_bundle;
    // Primary Vorbis audio pages only.
    Bytes audio_pages;
    // Container data pages in original order, including auxiliary padding pages.
    Bytes data_pages;
    std::vector<Bytes> ancillary_chunks;
};
bool is_supported_mode1_sample_rate(std::uint32_t sample_rate) noexcept;
Mode1Wave parse_mode1_wave(const Bytes& bytes);
Bytes build_mode2_wave(const Mode1Wave& source);
} // namespace ovcm::repair
