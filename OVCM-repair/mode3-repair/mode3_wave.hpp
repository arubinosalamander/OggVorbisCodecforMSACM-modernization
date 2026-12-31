#pragma once

#include "mode3_profile_catalog.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace ovcm::repair {

struct Mode3WaveInput {
    std::uint16_t tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    std::optional<std::uint32_t> embedded_profile_average_bytes_per_second;
    Bytes version_prefix;
    // Historical ACM Mode 3 files may carry their exact setup headers in-band.
    // When present, these pages are validated against the selected profile and
    // removed from ogg_data before decode or Mode 2 reconstruction.
    std::optional<Bytes> inband_profile_bundle;
    Bytes ogg_data;
    std::vector<Bytes> ancillary_chunks;
    std::uint32_t audio_serial = 0;
    std::uint64_t terminal_granule = 0;
    std::optional<std::uint32_t> fact_sample_count;
    bool fact_matches_terminal_granule = false;
};

// Parses legacy Mode 3/3+ WAVE metadata and validates the multiplexed Ogg
// page stream. If the original ACM stored setup headers in-band, they are
// retained separately and removed from ogg_data after validation.
Mode3WaveInput parse_mode3_wave(const Bytes& bytes);
// The caller must pass a candidate that has already passed full decode and
// terminal-granule assessment; this writer preserves packets but does not decode.
Bytes build_mode2_wave_from_mode3(const Mode3WaveInput& input,
                                  const Mode3ProfileCandidate& candidate);

} // namespace ovcm::repair
