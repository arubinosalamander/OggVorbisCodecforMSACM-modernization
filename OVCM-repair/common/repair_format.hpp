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
    // Primary Vorbis audio pages only, for decoder-facing use.
    Bytes audio_pages;
    // All non-header pages in original order, including validated auxiliary padding pages.
    Bytes data_pages;
    std::size_t header_page_count = 0;
    std::uint32_t serial = 0;
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    bool has_audio_page = false;
    std::size_t audio_offset = 0;
    bool has_terminal_granule = false;
    std::uint64_t terminal_granule = 0;
};

struct OggAudioStreamInfo {
    std::uint32_t serial = 0;
    std::uint64_t terminal_granule = 0;
    std::size_t page_count = 0;
};



// Parses one primary Vorbis logical stream plus the legacy auxiliary padding
// stream (serial 0xffffffff), whose pages each carry one zero-length packet.
// Padding pages must begin with BOS/sequence 0 and then continue sequentially.
// The returned bundle contains exact primary-stream pages carrying the three
// ordered Vorbis headers. A page mixing header and audio packets is rejected.
VorbisHeaders parse_vorbis_headers(const Bytes& bytes,
                                   bool require_audio = false,
                                   std::size_t maximum_bundle_bytes = 1024U * 1024U);

bool is_supported_mode1_sample_rate(std::uint32_t sample_rate) noexcept;
void validate_mode2_wave(const Bytes& bytes);

OggAudioStreamInfo validate_ogg_audio_pages(const Bytes& data,
                                            std::uint32_t padding_serial = 0xffffffffU);
std::uint32_t ogg_crc(const std::uint8_t* data, std::size_t size);

} // namespace ovcm::repair
