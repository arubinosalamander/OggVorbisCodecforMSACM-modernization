#pragma once

#include "mode3_profile_catalog.hpp"
#include "mode3_wave.hpp"

#include <cstdint>
#include <string>

namespace ovcm::repair {

#ifdef OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE
struct Mode3DecodeResult {
    bool success = false;
    std::uint64_t decoded_sample_count = 0;
    bool matches_terminal_granule = false;
    bool matches_fact_sample_count = false;
    std::string error;
};

// Decodes the complete audio data with the vendored upstream libvorbis
// decoder and a candidate's external three-header profile bundle.
Mode3DecodeResult decode_mode3_candidate(
    const Mode3WaveInput& input, const Mode3ProfileCandidate& candidate);
#endif

} // namespace ovcm::repair
