#pragma once

#include "repair_format.hpp"

#include <cstdint>
#include <vector>

namespace ovcm::repair {

enum class Mode3ProfileFamily {
    ProductRc3,
    UpstreamLibvorbis
};

struct Mode3ProfileRecord {
    Mode3ProfileFamily family = Mode3ProfileFamily::ProductRc3;
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    std::uint32_t average_bytes_per_second = 0;
    Bytes bundle;
};

struct Mode3ProfileOrigin {
    Mode3ProfileFamily family = Mode3ProfileFamily::ProductRc3;
    std::uint32_t average_bytes_per_second = 0;
};

struct Mode3ProfileCandidate {
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    Bytes bundle;
    std::uint32_t nearest_average_bytes_per_second = 0;
    std::uint64_t average_distance = 0;
    std::vector<Mode3ProfileOrigin> origins;
};

// A validated, deterministic in-memory catalog. Table loading and decoder
// qualification are deliberately separate responsibilities.
class Mode3ProfileCatalog {
public:
    void add(Mode3ProfileRecord record);

    // Exact average-byte-rate matches take precedence. Neighboring records
    // are returned only when no exact match exists and are bounded by
    // maximum_average_distance. Set neighboring_only after exact candidates
    // fail full decode/granule checks to search the fallback tier.
    std::vector<Mode3ProfileCandidate> find(
        std::uint32_t sample_rate, std::uint8_t channels,
        std::uint32_t requested_average_bytes_per_second,
        std::uint32_t maximum_average_distance,
        bool neighboring_only = false) const;

    std::size_t size() const noexcept { return records_.size(); }
    // Provider insertion order is the stable, zero-based table candidate index.
    const std::vector<Mode3ProfileRecord>& records() const noexcept { return records_; }

private:
    std::vector<Mode3ProfileRecord> records_;
};

} // namespace ovcm::repair
