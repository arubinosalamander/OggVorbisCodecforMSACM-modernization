#include "mode3_wave.hpp"
#include "vorbis/vorbis.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

namespace {
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
void four(Bytes& bytes, const char* value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value[i]));
}
void u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
std::uint16_t get_u16(const Bytes& bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset] |
        (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U));
}
std::uint32_t get_u32(const Bytes& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}
Bytes page(std::uint32_t serial, std::uint32_t sequence, std::uint8_t flags,
           std::uint64_t granule, const Bytes& packet) {
    Bytes result;
    four(result, "OggS"); result.push_back(0); result.push_back(flags);
    for (unsigned i = 0; i < 8; ++i)
        result.push_back(static_cast<std::uint8_t>(granule >> (8U * i)));
    u32(result, serial); u32(result, sequence); u32(result, 0);
    result.push_back(1); result.push_back(static_cast<std::uint8_t>(packet.size()));
    result.insert(result.end(), packet.begin(), packet.end());
    const auto crc = ogg_crc(result.data(), result.size());
    for (unsigned i = 0; i < 4; ++i)
        result[22 + i] = static_cast<std::uint8_t>(crc >> (8U * i));
    return result;
}
void append_chunk(Bytes& out, const char* id, const Bytes& payload) {
    four(out, id); u32(out, static_cast<std::uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0) out.push_back(0);
}
Bytes vorbis_header_packet(std::uint8_t type) {
    Bytes value{type, 'v', 'o', 'r', 'b', 'i', 's'};
    value.resize(type == 1U ? 30U : type == 3U ? 16U : 8U, 0);
    if (type == 1U) {
        value[11] = 2; value[12] = 0x44; value[13] = 0xac; value[29] = 1;
    }
    if (type == 3U) value[15] = 1;
    return value;
}
Bytes profile_bundle(std::uint32_t serial = 0x11223344U) {
    Bytes bundle;
    for (unsigned i = 0; i < 3; ++i) {
        const auto packet = vorbis_header_packet(i == 0U ? 1U : i == 1U ? 3U : 5U);
        const auto header = page(serial, i, i == 0U ? 0x02U : 0U, 0, packet);
        bundle.insert(bundle.end(), header.begin(), header.end());
    }
    return bundle;
}
Bytes mode3_wave(bool matching_fact, bool embedded_profile = false, std::uint32_t average = 56000U, bool with_padding = false, bool with_inband_headers = false) {
    Bytes fmt;
    u16(fmt, 0x6751); u16(fmt, 2); u32(fmt, 44100); u32(fmt, average);
    u16(fmt, 1); u16(fmt, 16); u16(fmt, embedded_profile ? 16U : 8U);
    u32(fmt, 0x20020201); u32(fmt, 0x20011231);
    if (embedded_profile) { four(fmt, "OVM3"); u32(fmt, 58000U); }
    Bytes audio;
    if (with_padding) {
        const Bytes padding = page(0xffffffffU, 0, 0, 0, Bytes{0});
        audio.insert(audio.end(), padding.begin(), padding.end());
    }
    const Bytes target = page(0x44332211, 3, 0x04, 1024, Bytes{0,1,2,3});
    if (with_inband_headers) {
        const Bytes headers = profile_bundle(0x44332211U);
        audio.insert(audio.end(), headers.begin(), headers.end());
    }
    audio.insert(audio.end(), target.begin(), target.end());
    Bytes out;
    four(out, "RIFF"); u32(out, 0); four(out, "WAVE");
    append_chunk(out, "fmt ", fmt);
    append_chunk(out, "JUNK", Bytes{0x31, 0x32, 0x33});
    Bytes fact; u32(fact, matching_fact ? 1024U : 999U);
    append_chunk(out, "fact", fact);
    // Split a physical Ogg page over two RIFF data chunks; concatenation
    // must restore the exact page stream while ignoring RIFF pad bytes.
    const std::size_t split = 19;
    append_chunk(out, "data", Bytes(audio.begin(), audio.begin() + static_cast<std::ptrdiff_t>(split)));
    append_chunk(out, "data", Bytes(audio.begin() + static_cast<std::ptrdiff_t>(split), audio.end()));
    const auto size = static_cast<std::uint32_t>(out.size() - 8U);
    for (unsigned i = 0; i < 4; ++i)
        out[4 + i] = static_cast<std::uint8_t>(size >> (8U * i));
    return out;
}
void test_parse_and_fact_clue() {
    const auto parsed = parse_mode3_wave(mode3_wave(true));
    check(parsed.tag == 0x6751 && parsed.sample_rate == 44100 &&
          parsed.channels == 2 && parsed.average_bytes_per_second == 56000,
          "Mode 3 WAVE metadata parsed");
    check(parsed.audio_serial == 0x44332211 && parsed.terminal_granule == 1024,
          "audio logical stream and terminal granule extracted");
    check(parsed.fact_sample_count && parsed.fact_matches_terminal_granule,
          "matching fact sample count recorded");
    check(parsed.ancillary_chunks.size() == 1U,
          "unknown top-level ancillary chunks are retained for conversion");
    const auto mismatch = parse_mode3_wave(mode3_wave(false));
    check(mismatch.fact_sample_count && !mismatch.fact_matches_terminal_granule,
          "stale fact is retained as a candidate clue rather than silently trusted");
    const auto embedded = parse_mode3_wave(mode3_wave(true, true));
    check(embedded.embedded_profile_average_bytes_per_second &&
          *embedded.embedded_profile_average_bytes_per_second == 58000U,
          "OVM3 extension preserves the original profile average separately from the WAVE byte rate");
    const auto unknown_rate = parse_mode3_wave(mode3_wave(true, false, 0U));
    check(unknown_rate.average_bytes_per_second == 0U,
          "zero WAVE average rate is retained as missing evidence rather than rejected");
    const auto with_padding = parse_mode3_wave(mode3_wave(true, false, 56000U, true));
    check(with_padding.audio_serial == 0x44332211U &&
          with_padding.terminal_granule == 1024U,
          "legacy serial-0xffffffff padding pages are ignored while locating the audio stream");
}
void test_parse_inband_headers_once() {
    const auto input = parse_mode3_wave(mode3_wave(true, false, 56000U, false, true));
    check(input.inband_profile_bundle.has_value(),
          "original Mode 3 in-band profile bundle is identified");
    check(input.inband_profile_bundle &&
          parse_vorbis_headers(*input.inband_profile_bundle, false).header_packets.size() == 3U,
          "original Mode 3 in-band bundle contains all three headers");
    check(input.ogg_data.size() == page(0x44332211U, 3U, 0x04U, 1024U,
                                      Bytes{0,1,2,3}).size() &&
          input.ogg_data == page(0x44332211U, 3U, 0x04U, 1024U, Bytes{0,1,2,3}),
          "Mode 3 parser removes header pages once and preserves audio pages");
    Mode3ProfileCandidate candidate;
    candidate.sample_rate = input.sample_rate;
    candidate.channels = static_cast<std::uint8_t>(input.channels);
    candidate.nearest_average_bytes_per_second = input.average_bytes_per_second;
    candidate.bundle = *input.inband_profile_bundle;
    const Bytes output = build_mode2_wave_from_mode3(input, candidate);
    const auto riff = RiffDocument::parse(output, "WAVE");
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() != "data") continue;
        const auto begin = static_cast<std::size_t>(chunk.payload_offset);
        const auto end = begin + static_cast<std::size_t>(chunk.payload_size);
        const Bytes data(output.begin() + static_cast<std::ptrdiff_t>(begin),
                         output.begin() + static_cast<std::ptrdiff_t>(end));
        check(data == input.ogg_data,
              "Repair Mode 3 to Mode 2 output does not duplicate in-band headers");
    }
}
void test_mode3_to_mode2_conversion_preserves_packets() {
    const auto input = parse_mode3_wave(mode3_wave(false));
    Mode3ProfileCandidate candidate;
    candidate.sample_rate = input.sample_rate;
    candidate.channels = static_cast<std::uint8_t>(input.channels);
    candidate.nearest_average_bytes_per_second = 58000U;
    candidate.bundle = profile_bundle();
    const auto output = build_mode2_wave_from_mode3(input, candidate);
    validate_mode2_wave(output);
    const auto riff = RiffDocument::parse(output, "WAVE");
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::size_t data_index = static_cast<std::size_t>(-1);
    std::size_t fact_index = static_cast<std::size_t>(-1);
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") fmt_index = index;
        if (chunk.id_string() == "data") data_index = index;
        if (chunk.id_string() == "fact") fact_index = index;
    }
    check(fmt_index != static_cast<std::size_t>(-1) &&
          data_index != static_cast<std::size_t>(-1) &&
          fact_index != static_cast<std::size_t>(-1),
          "Mode 3 conversion emits Mode 2 fmt/data and corrected fact");
    const auto& fmt = riff.chunks[fmt_index];
    const auto fp = static_cast<std::size_t>(fmt.payload_offset);
    check(get_u16(output, fp) == 0x6750U && get_u32(output, fp + 8U) == 58000U,
          "Mode 3 conversion writes Mode 2 tag and selected canonical average");
    const auto& data = riff.chunks[data_index];
    check(data.payload_size == input.ogg_data.size() &&
          std::equal(input.ogg_data.begin(), input.ogg_data.end(),
              output.begin() + static_cast<std::ptrdiff_t>(data.payload_offset)),
          "Mode 3 to Mode 2 conversion preserves every Ogg audio byte");
    const auto& fact = riff.chunks[fact_index];
    check(get_u32(output, static_cast<std::size_t>(fact.payload_offset)) == 1024U,
          "stale Mode 3 fact is corrected from the terminal granule");
    bool junk_preserved = false;
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "JUNK") junk_preserved = true;
    }
    check(junk_preserved, "Mode 3 to Mode 2 conversion preserves ancillary RIFF chunks");
}
void test_ogg_continued_packet_validation() {
    const std::uint32_t serial = 0x10203040U;
    const Bytes first = page(serial, 3, 0, 0, Bytes(255U, 0x55U));
    const Bytes second = page(serial, 4, 0x05U, 1024U, Bytes{1,2,3});
    Bytes joined = first;
    joined.insert(joined.end(), second.begin(), second.end());
    const auto info = validate_ogg_audio_pages(joined);
    check(info.serial == serial && info.terminal_granule == 1024U &&
          info.page_count == 2U,
          "continued packet is accepted only when the next page flag matches");

    const Bytes bad_second = page(serial, 4, 0x04U, 1024U, Bytes{1,2,3});
    Bytes bad = first;
    bad.insert(bad.end(), bad_second.begin(), bad_second.end());
    bool rejected = false;
    try { (void)validate_ogg_audio_pages(bad); }
    catch (const FormatError&) { rejected = true; }
    check(rejected, "missing continued-packet flag is rejected");

    const Bytes page_a = page(serial, 3, 0, 0, Bytes{1});
    const Bytes page_gap = page(serial, 5, 0x04U, 1024U, Bytes{2});
    Bytes gap = page_a;
    gap.insert(gap.end(), page_gap.begin(), page_gap.end());
    rejected = false;
    try { (void)validate_ogg_audio_pages(gap); }
    catch (const FormatError&) { rejected = true; }
    check(rejected, "discontinuous Ogg page sequence is rejected");

    const Bytes other_stream = page(0x50607080U, 4, 0x04U, 1024U, Bytes{2});
    Bytes multiplexed = page_a;
    multiplexed.insert(multiplexed.end(), other_stream.begin(), other_stream.end());
    rejected = false;
    try { (void)validate_ogg_audio_pages(multiplexed); }
    catch (const FormatError&) { rejected = true; }
    check(rejected, "unexpected second non-padding logical stream is rejected");
}
void test_bad_ogg_crc_rejected() {
    auto bytes = mode3_wave(true);
    const auto riff = RiffDocument::parse(bytes, "WAVE");
    std::size_t corrupted_offset = 0;
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "data" && chunk.payload_size != 0U)
            corrupted_offset = static_cast<std::size_t>(chunk.payload_offset + chunk.payload_size - 1U);
    }
    check(corrupted_offset != 0U, "fixture has a data byte to corrupt");
    bytes[corrupted_offset] ^= 1U;
    bool rejected = false;
    try { (void)parse_mode3_wave(bytes); } catch (const FormatError&) { rejected = true; }
    check(rejected, "Mode 3 Ogg CRC corruption rejected");
}
}
int main() {
    try {
        test_parse_and_fact_clue();
        test_mode3_to_mode2_conversion_preserves_packets();
        test_parse_inband_headers_once();
        test_ogg_continued_packet_validation();
        test_bad_ogg_crc_rejected();
        std::cout << "Repair Mode 3 WAVE tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 WAVE tests failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
