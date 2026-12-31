#include "profile/header_profile.hpp"

namespace ovcm::repair::profile {

std::vector<HeaderProfileMatch> identify_header_profile(
    const Bytes& candidate_bundle,
    const std::vector<HeaderProfile>& catalog) {
    const VorbisHeaders candidate = parse_vorbis_headers(candidate_bundle, false);
    if (candidate.bundle.size() != candidate_bundle.size() ||
        !candidate.audio_pages.empty() || !candidate.data_pages.empty() ||
        candidate.header_packets.size() != 3U) {
        throw FormatError("profile identification input must contain only the three Vorbis header packets");
    }

    std::vector<HeaderProfileMatch> matches;
    for (const HeaderProfile& profile : catalog) {
        if (profile.bundle.empty()) {
            throw FormatError("profile catalog contains an empty header bundle");
        }
        if (profile.sample_rate != candidate.sample_rate ||
            profile.channels != candidate.channels) {
            continue;
        }

        const VorbisHeaders stored = parse_vorbis_headers(profile.bundle, false);
        if (stored.bundle.size() != profile.bundle.size() ||
            !stored.audio_pages.empty() || !stored.data_pages.empty() ||
            stored.header_packets.size() != 3U) {
            throw FormatError("profile catalog entry is not a canonical three-header bundle");
        }
        if (stored.sample_rate != profile.sample_rate ||
            stored.channels != profile.channels) {
            throw FormatError("profile catalog metadata does not match its Identification Header");
        }

        if (stored.header_packets == candidate.header_packets) {
            matches.push_back({profile.table_id, profile.table_index,
                               profile.sample_rate, profile.channels,
                               profile.average_bytes_per_second});
        }
    }
    return matches;
}

} // namespace ovcm::repair::profile
