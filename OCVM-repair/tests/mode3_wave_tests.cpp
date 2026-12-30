#include "mode3_wave.hpp"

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
Bytes mode3_wave(bool matching_fact, bool embedded_profile = false, std::uint32_t average = 56000U, bool with_padding = false) {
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
    audio.insert(audio.end(), target.begin(), target.end());
    Bytes out;
    four(out, "RIFF"); u32(out, 0); four(out, "WAVE");
    append_chunk(out, "fmt ", fmt);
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
void test_bad_ogg_crc_rejected() {
    auto bytes = mode3_wave(true);
    bytes[bytes.size() - 1] ^= 1U;
    bool rejected = false;
    try { (void)parse_mode3_wave(bytes); } catch (const FormatError&) { rejected = true; }
    check(rejected, "Mode 3 Ogg CRC corruption rejected");
}
}
int main() {
    try {
        test_parse_and_fact_clue();
        test_bad_ogg_crc_rejected();
        std::cout << "Repair Mode 3 WAVE tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 WAVE tests failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
