#include "repair_format.hpp"
#include <algorithm>
#include <limits>
namespace ovcm::repair {
namespace {
std::uint32_t read_u32(const Bytes& b, std::size_t p) {
 if (p > b.size() || b.size()-p < 4) throw FormatError("truncated 32-bit field");
 return static_cast<std::uint32_t>(b[p]) | (static_cast<std::uint32_t>(b[p+1])<<8U) | (static_cast<std::uint32_t>(b[p+2])<<16U) | (static_cast<std::uint32_t>(b[p+3])<<24U);
}
std::uint64_t checked_add(std::uint64_t a,std::uint64_t b,const char* what) { if(b>std::numeric_limits<std::uint64_t>::max()-a) throw FormatError(std::string("integer overflow in ")+what); return a+b; }
bool equal4(const std::uint8_t* p,const char* s) { return p[0]==static_cast<std::uint8_t>(s[0]) && p[1]==static_cast<std::uint8_t>(s[1]) && p[2]==static_cast<std::uint8_t>(s[2]) && p[3]==static_cast<std::uint8_t>(s[3]); }
void parse_chunks(const Bytes& bytes, std::uint64_t begin, std::uint64_t end,
                  std::size_t parent, unsigned depth, RiffDocument& doc) {
    if (depth > 16) throw FormatError("RIFF LIST nesting exceeds 16 levels");
    std::uint64_t pos = begin;
    while (pos < end) {
        if (end - pos < 8) throw FormatError("truncated RIFF chunk header");
        const auto h = static_cast<std::size_t>(pos);
        RiffChunk chunk;
        for (std::size_t i = 0; i < 4; ++i) chunk.id[i] = static_cast<char>(bytes[h + i]);
        const std::uint32_t size = read_u32(bytes, h + 4);
        chunk.header_offset = pos;
        chunk.payload_offset = checked_add(pos, 8, "RIFF payload offset");
        chunk.payload_size = size;
        const std::uint64_t payload_end = checked_add(chunk.payload_offset, size, "RIFF chunk size");
        chunk.padded_end = checked_add(payload_end, size & 1U, "RIFF pad byte");
        if (chunk.padded_end > end) throw FormatError("RIFF chunk exceeds parent boundary");
        chunk.parent = parent;
        if (chunk.is_list()) {
            if (size < 4) throw FormatError("LIST chunk is shorter than its list type");
            const auto p = static_cast<std::size_t>(chunk.payload_offset);
            for (std::size_t i = 0; i < 4; ++i) chunk.list_type[i] = static_cast<char>(bytes[p + i]);
        }
        const std::size_t index = doc.chunks.size();
        doc.chunks.push_back(chunk);
        if (chunk.is_list()) {
            parse_chunks(bytes, chunk.payload_offset + 4, payload_end, index, depth + 1, doc);
        }
        pos = chunk.padded_end;
    }
    if (pos != end) throw FormatError("RIFF chunk traversal did not end on parent boundary");
}
}
bool RiffChunk::is_list() const noexcept {
    return id == std::array<char, 4>{'L', 'I', 'S', 'T'};
}
std::string RiffChunk::id_string() const { return std::string(id.begin(), id.end()); }
std::string RiffChunk::list_type_string() const { return std::string(list_type.begin(), list_type.end()); }

RiffDocument RiffDocument::parse(const Bytes& bytes, const std::string& expected_form) {
    if (bytes.size() < 12) throw FormatError("file is shorter than RIFF header");
    if (!equal4(bytes.data(), "RIFF")) throw FormatError("not a RIFF file");
    const std::uint64_t end = checked_add(8, read_u32(bytes, 4), "RIFF declared size");
    if (end != bytes.size()) throw FormatError("RIFF declared size does not match file length");
    if (end < 12) throw FormatError("RIFF form header is truncated");
    RiffDocument doc;
    for (std::size_t i = 0; i < 4; ++i) doc.form[i] = static_cast<char>(bytes[8 + i]);
    if (!expected_form.empty() &&
        (expected_form.size() != 4 || std::string(doc.form.begin(), doc.form.end()) != expected_form))
        throw FormatError("unexpected RIFF form type");
    doc.declared_end = end;
    parse_chunks(bytes, 12, end, static_cast<std::size_t>(-1), 0, doc);
    return doc;
}

std::vector<std::size_t> RiffDocument::children_of(std::size_t parent) const {
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < chunks.size(); ++i)
        if (chunks[i].parent == parent) result.push_back(i);
    return result;
}




} // namespace ovcm::repair
