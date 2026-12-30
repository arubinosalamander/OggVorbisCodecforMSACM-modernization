#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace ovcm::repair {

using Bytes = std::vector<std::uint8_t>;

class FormatError : public std::runtime_error {
public:
    explicit FormatError(const std::string& message) : std::runtime_error(message) {}
};

struct RiffChunk {
    std::array<char, 4> id{};
    std::array<char, 4> list_type{};
    std::uint64_t header_offset = 0;
    std::uint64_t payload_offset = 0;
    std::uint64_t payload_size = 0;
    std::uint64_t padded_end = 0;
    std::size_t parent = static_cast<std::size_t>(-1);

    bool is_list() const noexcept;
    std::string id_string() const;
    std::string list_type_string() const;
};

struct RiffDocument {
    std::array<char, 4> form{};
    std::uint64_t declared_end = 0;
    std::vector<RiffChunk> chunks;

    static RiffDocument parse(const Bytes& bytes,
                              const std::string& expected_form = std::string());
    std::vector<std::size_t> children_of(std::size_t parent) const;
};

struct VorbisHeaders {
    Bytes bundle;
    std::size_t header_page_count = 0;
    std::uint32_t serial = 0;
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    bool has_audio_page = false;
    std::size_t audio_offset = 0;
};

// Parses a single, non-multiplexed Ogg logical stream. The returned bundle
// contains exact complete Ogg pages carrying the three ordered Vorbis
// headers. A page that mixes header and audio packets is rejected.
VorbisHeaders parse_vorbis_headers(const Bytes& bytes,
                                   bool require_audio = false,
                                   std::size_t maximum_bundle_bytes = 1024U * 1024U);

std::uint32_t ogg_crc(const std::uint8_t* data, std::size_t size);

} // namespace ovcm::repair
