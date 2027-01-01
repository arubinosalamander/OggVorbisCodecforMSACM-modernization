#pragma once
#include "ogg/ogg.hpp"
#include <optional>
namespace ovcm::repair {
struct VorbisHeaders {
    Bytes bundle;
    Bytes audio_pages;
    Bytes data_pages;
    // Exact packet payloads for Identification, Comment, and Setup. Profile
    // identity compares these payloads, not Ogg serial/sequence/CRC framing.
    std::vector<Bytes> header_packets;
    std::size_t header_page_count = 0;
    std::uint32_t serial = 0;
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    bool has_audio_page = false;
    std::size_t audio_offset = 0;
    bool has_terminal_granule = false;
    std::uint64_t terminal_granule = 0;
};
VorbisHeaders parse_vorbis_headers(const Bytes& bytes,
                                   bool require_audio = false,
                                   std::size_t maximum_bundle_bytes = 1024U * 1024U,
                                   bool allow_container_terminated_stream = false);
// Returns headers only when the first Ogg packet has the Vorbis
// Identification Header signature. A malformed matching header is rejected.
std::optional<VorbisHeaders> parse_leading_vorbis_headers_if_present(
    const Bytes& bytes, std::size_t maximum_bundle_bytes = 1024U * 1024U);
} // namespace ovcm::repair
