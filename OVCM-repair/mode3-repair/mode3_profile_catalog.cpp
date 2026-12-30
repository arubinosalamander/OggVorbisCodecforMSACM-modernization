#include "mode3_profile_catalog.hpp"

#include <algorithm>
#include <limits>
#include <tuple>
#include <utility>

namespace ovcm::repair {
namespace {
bool same_origin(const Mode3ProfileOrigin& a, const Mode3ProfileOrigin& b) {
    return a.family == b.family &&
           a.average_bytes_per_second == b.average_bytes_per_second;
}

bool candidate_less(const Mode3ProfileCandidate& a,
                    const Mode3ProfileCandidate& b) {
    if (a.average_distance != b.average_distance)
        return a.average_distance < b.average_distance;
    if (a.nearest_average_bytes_per_second != b.nearest_average_bytes_per_second)
        return a.nearest_average_bytes_per_second < b.nearest_average_bytes_per_second;
    return a.bundle < b.bundle;
}
}

void Mode3ProfileCatalog::add(Mode3ProfileRecord record) {
    if (!is_supported_mode1_sample_rate(record.sample_rate) ||
        (record.channels != 1U && record.channels != 2U) ||
        record.average_bytes_per_second == 0U)
        throw FormatError("Mode 3 profile record has unsupported format metadata");
    if (record.bundle.empty() || record.bundle.size() > 1024U * 1024U)
        throw FormatError("Mode 3 profile bundle is empty or exceeds 1 MiB");

    const auto parsed = parse_vorbis_headers(record.bundle, false);
    if (parsed.bundle != record.bundle || parsed.has_audio_page ||
        parsed.has_terminal_granule || parsed.sample_rate != record.sample_rate ||
        parsed.channels != record.channels)
        throw FormatError("Mode 3 profile bundle does not match its catalog metadata");

    records_.push_back(std::move(record));
}

std::vector<Mode3ProfileCandidate> Mode3ProfileCatalog::find(
    std::uint32_t sample_rate, std::uint8_t channels,
    std::uint32_t requested_average_bytes_per_second,
    std::uint32_t maximum_average_distance,
    bool neighboring_only) const {
    if (!is_supported_mode1_sample_rate(sample_rate) ||
        (channels != 1U && channels != 2U))
        throw FormatError("Mode 3 profile search has unsupported format metadata");

    bool has_exact = false;
    for (const auto& record : records_) {
        if (record.sample_rate == sample_rate && record.channels == channels &&
            record.average_bytes_per_second == requested_average_bytes_per_second) {
            has_exact = true;
            break;
        }
    }

    std::vector<Mode3ProfileCandidate> candidates;
    for (const auto& record : records_) {
        if (record.sample_rate != sample_rate || record.channels != channels)
            continue;
        const std::uint64_t distance = record.average_bytes_per_second >
                requested_average_bytes_per_second
            ? static_cast<std::uint64_t>(record.average_bytes_per_second) -
                  requested_average_bytes_per_second
            : static_cast<std::uint64_t>(requested_average_bytes_per_second) -
                  record.average_bytes_per_second;
        if (neighboring_only) {
            if (distance == 0U || distance > maximum_average_distance) continue;
        } else if (has_exact ? distance != 0U : distance > maximum_average_distance) {
            continue;
        }

        auto found = std::find_if(candidates.begin(), candidates.end(),
            [&](const Mode3ProfileCandidate& candidate) {
                return candidate.bundle == record.bundle;
            });
        const Mode3ProfileOrigin origin{record.family, record.average_bytes_per_second};
        if (found == candidates.end()) {
            Mode3ProfileCandidate candidate;
            candidate.sample_rate = record.sample_rate;
            candidate.channels = record.channels;
            candidate.bundle = record.bundle;
            candidate.nearest_average_bytes_per_second = record.average_bytes_per_second;
            candidate.average_distance = distance;
            candidate.origins.push_back(origin);
            candidates.push_back(std::move(candidate));
        } else {
            if (distance < found->average_distance) {
                found->average_distance = distance;
                found->nearest_average_bytes_per_second = record.average_bytes_per_second;
            }
            if (std::none_of(found->origins.begin(), found->origins.end(),
                    [&](const Mode3ProfileOrigin& existing) {
                        return same_origin(existing, origin);
                    }))
                found->origins.push_back(origin);
        }
    }

    for (auto& candidate : candidates) {
        std::sort(candidate.origins.begin(), candidate.origins.end(),
            [](const Mode3ProfileOrigin& a, const Mode3ProfileOrigin& b) {
                return std::tie(a.family, a.average_bytes_per_second) <
                       std::tie(b.family, b.average_bytes_per_second);
            });
    }
    std::sort(candidates.begin(), candidates.end(), candidate_less);
    return candidates;
}

} // namespace ovcm::repair
