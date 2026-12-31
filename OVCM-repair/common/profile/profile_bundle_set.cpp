#include "profile_bundle_set.hpp"

#include "vorbis/vorbis.hpp"

namespace ovcm::repair {

std::optional<std::size_t> find_profile_bundle(
    const std::vector<Bytes>& bundles, const Bytes& candidate) {
    const VorbisHeaders parsed_candidate = parse_vorbis_headers(candidate, false);
    if (parsed_candidate.bundle != candidate || parsed_candidate.has_audio_page ||
        parsed_candidate.has_terminal_granule || parsed_candidate.header_packets.size() != 3U)
        throw FormatError("candidate profile is not a canonical three-header bundle");
    for (std::size_t index = 0; index < bundles.size(); ++index) {
        const VorbisHeaders parsed_existing = parse_vorbis_headers(bundles[index], false);
        if (parsed_existing.bundle != bundles[index] || parsed_existing.has_audio_page ||
            parsed_existing.has_terminal_granule || parsed_existing.header_packets.size() != 3U)
            throw FormatError("stored candidate profile is not a canonical three-header bundle");
        if (parsed_existing.header_packets == parsed_candidate.header_packets)
            return index;
    }
    return std::nullopt;
}

} // namespace ovcm::repair
