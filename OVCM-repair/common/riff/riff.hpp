#pragma once
#include "types.hpp"
#include <array>
#include <string>
#include <vector>
namespace ovcm::repair {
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
    static RiffDocument parse(const Bytes& bytes, const std::string& expected_form = std::string());
    std::vector<std::size_t> children_of(std::size_t parent) const;
};
} // namespace ovcm::repair
