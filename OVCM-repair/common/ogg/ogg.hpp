#pragma once
#include "types.hpp"
namespace ovcm::repair {
struct OggAudioStreamInfo {
    std::uint32_t serial = 0;
    std::uint64_t terminal_granule = 0;
    std::size_t page_count = 0;
};
OggAudioStreamInfo validate_ogg_audio_pages(const Bytes& data,
                                            std::uint32_t padding_serial = 0xffffffffU,
                                            bool allow_container_termination = false);
std::uint32_t ogg_crc(const std::uint8_t* data, std::size_t size);
} // namespace ovcm::repair
