#pragma once

#include "repair_format.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace ovcm::repair {

struct Mode3WaveInput {
    std::uint16_t tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    Bytes version_prefix;
    std::optional<Bytes> inband_profile_bundle;
    Bytes ogg_data;
    std::vector<Bytes> ancillary_chunks;
    std::uint32_t audio_serial = 0;
    std::uint64_t terminal_granule = 0;
    std::optional<std::uint32_t> fact_sample_count;
    bool fact_matches_terminal_granule = false;
};

Mode3WaveInput parse_mode3_wave(const Bytes& bytes);

} // namespace ovcm::repair
