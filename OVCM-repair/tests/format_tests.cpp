#include "repair_format.hpp"
#include "repair_io.hpp"
#include "mode1_repair.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace ovcm::repair;

namespace {
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
void put32(Bytes& b, std::uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8U * i)));
}
void put_four(Bytes& b, const char* s) {
    for (unsigned i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(s[i]));
}
std::uint32_t read32(const Bytes& b, std::size_t p) {
    return static_cast<std::uint32_t>(b[p]) |
           (static_cast<std::uint32_t>(b[p + 1]) << 8U) |
           (static_cast<std::uint32_t>(b[p + 2]) << 16U) |
           (static_cast<std::uint32_t>(b[p + 3]) << 24U);
}
Bytes make_ogg_page(const Bytes& packet, std::uint8_t flags, std::uint32_t seq);
Bytes make_padding_bos_page();
Bytes header_packet(std::uint8_t type);
void append_chunk(Bytes& b, const char* id, const Bytes& payload) {
    put_four(b, id); put32(b, static_cast<std::uint32_t>(payload.size()));
    b.insert(b.end(), payload.begin(), payload.end());
    if (payload.size() & 1U) b.push_back(0);
}
Bytes make_riff() {
    Bytes b;
    put_four(b, "RIFF"); put32(b, 14); put_four(b, "WAVE");
    put_four(b, "JUNK"); put32(b, 1); b.push_back(0x42); b.push_back(0);
    return b;
}
Bytes make_nested_riff(bool malformed) {
    Bytes child;
    put_four(child, "INAM"); put32(child, malformed ? 100U : 1U);
    child.push_back('x');
    if (!malformed) child.push_back(0);
    Bytes list_payload;
    put_four(list_payload, "INFO");
    list_payload.insert(list_payload.end(), child.begin(), child.end());
    Bytes b;
    put_four(b, "RIFF"); put32(b, 0); put_four(b, "WAVE");
    append_chunk(b, "LIST", list_payload);
    const auto size = static_cast<std::uint32_t>(b.size() - 8U);
    for (unsigned i = 0; i < 4; ++i) b[4 + i] = static_cast<std::uint8_t>(size >> (8U * i));
    return b;
}
Bytes make_mode1_wave() {
    Bytes stream;
    for (unsigned i = 0; i < 3; ++i) {
        const auto page = make_ogg_page(header_packet(i == 0 ? 1U : i == 1 ? 3U : 5U),
                                        i == 0 ? 0x02U : 0U, i);
        stream.insert(stream.end(), page.begin(), page.end());
    }
    const auto padding = make_padding_bos_page();
    stream.insert(stream.end(), padding.begin(), padding.end());
    const auto audio = make_ogg_page(Bytes{0,1,2}, 0x04U, 3U);
    stream.insert(stream.end(), audio.begin(), audio.end());
    Bytes fmt;
    put32(fmt, 0x674fU); // lower 16 bits are the format tag
    fmt.resize(2);
    fmt.push_back(2); fmt.push_back(0);
    put32(fmt, 44100); put32(fmt, 16000);
    fmt.push_back(1); fmt.push_back(0); // block align
    fmt.push_back(16); fmt.push_back(0); // bits
    fmt.push_back(8); fmt.push_back(0); // cbSize
    put32(fmt, 0x20020201U); put32(fmt, 0x20011231U);
    Bytes b;
    put_four(b, "RIFF"); put32(b, 0); put_four(b, "WAVE");
    append_chunk(b, "fmt ", fmt);
    append_chunk(b, "fact", Bytes{0,0,0,0});
    append_chunk(b, "data", stream);
    const auto size = static_cast<std::uint32_t>(b.size() - 8U);
    for (unsigned i = 0; i < 4; ++i) b[4 + i] = static_cast<std::uint8_t>(size >> (8U * i));
    return b;
}
Bytes make_ogg_page(const Bytes& packet, std::uint8_t flags, std::uint32_t seq) {
    check(packet.size() < 255, "test packet too large");
    Bytes b;
    put_four(b, "OggS"); b.push_back(0); b.push_back(flags);
    for (unsigned i = 0; i < 8; ++i) b.push_back(0);
    b.push_back(0x11); b.push_back(0x22); b.push_back(0x33); b.push_back(0x44);
    for (unsigned i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(seq >> (8U * i)));
    for (unsigned i = 0; i < 4; ++i) b.push_back(0);
    b.push_back(1); b.push_back(static_cast<std::uint8_t>(packet.size()));
    b.insert(b.end(), packet.begin(), packet.end());
    const auto crc = ogg_crc(b.data(), b.size());
    for (unsigned i = 0; i < 4; ++i) b[22 + i] = static_cast<std::uint8_t>(crc >> (8U * i));
    return b;
}
Bytes make_padding_bos_page() {
    Bytes b;
    put_four(b, "OggS"); b.push_back(0); b.push_back(0x02U);
    for (unsigned i = 0; i < 8; ++i) b.push_back(0);
    put32(b, 0xffffffffU); put32(b, 0U); put32(b, 0U);
    b.push_back(1U); b.push_back(0U); // One zero-length padding packet.
    const auto crc = ogg_crc(b.data(), b.size());
    for (unsigned i = 0; i < 4; ++i)
        b[22U + i] = static_cast<std::uint8_t>(crc >> (8U * i));
    return b;
}
Bytes header_packet(std::uint8_t type) {
    Bytes p{type, 'v','o','r','b','i','s'};
    p.resize(type == 1 ? 30U : type == 3 ? 16U : 8U, 0);
    if (type == 1) { p[11] = 2; p[12] = 0x44; p[13] = 0xac; p[29] = 1; }
    if (type == 3) p[15] = 1;
    return p;
}
void test_riff() {
    auto b = make_riff();
    const auto doc = RiffDocument::parse(b, "WAVE");
    check(doc.chunks.size() == 1, "RIFF chunk count");
    check(doc.chunks[0].id_string() == "JUNK", "RIFF chunk id");
    check(doc.chunks[0].payload_size == 1, "RIFF payload size");
    b[4] = 0xff;
    bool rejected = false;
    try { (void)RiffDocument::parse(b, "WAVE"); } catch (const FormatError&) { rejected = true; }
    check(rejected, "RIFF overflow/declared-size rejection");
    const auto nested = RiffDocument::parse(make_nested_riff(false), "WAVE");
    check(nested.chunks.size() == 2 && nested.chunks[0].is_list() &&
          nested.chunks[1].parent == 0 && nested.chunks[1].id_string() == "INAM",
          "nested LIST traversal");
    bool nested_rejected = false;
    try { (void)RiffDocument::parse(make_nested_riff(true), "WAVE"); }
    catch (const FormatError&) { nested_rejected = true; }
    check(nested_rejected, "nested LIST parent-boundary rejection");
}
void test_mode1_wave_to_mode2() {
    const Bytes source_bytes = make_mode1_wave();
    const Mode1Wave source = parse_mode1_wave(source_bytes);
    check(source.tag == 0x674f && source.profile_bundle.size() != 0,
          "Mode 1 WAVE profile extraction");
    const Bytes expected_primary_audio = make_ogg_page(Bytes{0,1,2}, 0x04U, 3U);
    check(source.audio_pages == expected_primary_audio,
          "auxiliary padding BOS page is excluded from primary audio output");
    Bytes bad_fact = source_bytes;
    const std::array<std::uint8_t,4> fact_signature{'f','a','c','t'};
    const auto fact_pos = std::search(bad_fact.begin(), bad_fact.end(),
        fact_signature.begin(), fact_signature.end());
    check(fact_pos != bad_fact.end(), "test fact chunk exists");
    *(fact_pos + 8) = 1;
    bool fact_rejected = false;
    try { (void)parse_mode1_wave(bad_fact); }
    catch (const FormatError&) { fact_rejected = true; }
    check(fact_rejected, "stale fact sample count rejection");
    const Bytes output = build_mode2_wave(source);
    validate_mode2_wave(output);
    const auto riff = RiffDocument::parse(output, "WAVE");
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::size_t data_index = static_cast<std::size_t>(-1);
    for (std::size_t i = 0; i < riff.chunks.size(); ++i) {
        if (riff.chunks[i].parent != static_cast<std::size_t>(-1)) continue;
        if (riff.chunks[i].id_string() == "fmt ") fmt_index = i;
        if (riff.chunks[i].id_string() == "data") data_index = i;
    }
    check(fmt_index != static_cast<std::size_t>(-1) &&
          data_index != static_cast<std::size_t>(-1), "Mode 2 WAVE chunks");
    const auto& fmt = riff.chunks[fmt_index];
    const auto fp = static_cast<std::size_t>(fmt.payload_offset);
    check((static_cast<unsigned>(output[fp]) |
          (static_cast<unsigned>(output[fp + 1]) << 8U)) == 0x6750U,
          "Mode 2 output tag");
    check(read32(output, fp + 4) == 44100, "Mode 2 sample rate");
    const auto cb = static_cast<unsigned>(output[fp + 16]) |
                    (static_cast<unsigned>(output[fp + 17]) << 8U);
    check(cb >= 8U + source.profile_bundle.size(), "Mode 2 extension contains header bundle");
    check(std::equal(source.profile_bundle.begin(), source.profile_bundle.end(),
          output.begin() + static_cast<std::ptrdiff_t>(fp + 26U)),
          "Mode 2 embedded profile bundle is byte-identical");
    const auto& data = riff.chunks[data_index];
    const Bytes expected_audio = source.data_pages.empty()
        ? source.audio_pages : source.data_pages;
    check(data.payload_size == expected_audio.size() &&
          std::equal(expected_audio.begin(), expected_audio.end(),
          output.begin() + static_cast<std::ptrdiff_t>(data.payload_offset)),
          "Mode 2 audio pages are preserved");
    Bytes different_serial = output;
    const auto data_begin = static_cast<std::size_t>(data.payload_offset);
    const auto data_end = data_begin + static_cast<std::size_t>(data.payload_size);
    std::size_t audio_page = data_begin;
    while (audio_page < data_end) {
        check(data_end - audio_page >= 27U, "Mode 2 data page header is bounded");
        const std::uint32_t serial = read32(different_serial, audio_page + 14U);
        const std::size_t segments = different_serial[audio_page + 26U];
        std::size_t body = 0;
        for (std::size_t i = 0; i < segments; ++i)
            body += different_serial[audio_page + 27U + i];
        const std::size_t page_size = 27U + segments + body;
        check(page_size <= data_end - audio_page, "Mode 2 data page body is bounded");
        if (serial != 0xffffffffU) break;
        audio_page += page_size;
    }
    check(audio_page < data_end, "Mode 2 primary audio page exists after auxiliary padding");
    const std::size_t audio_segments = different_serial[audio_page + 26U];
    std::size_t audio_body = 0;
    for (std::size_t i = 0; i < audio_segments; ++i)
        audio_body += different_serial[audio_page + 27U + i];
    const std::size_t audio_page_size = 27U + audio_segments + audio_body;
    different_serial[audio_page + 14U] = 0x55;
    different_serial[audio_page + 15U] = 0x66;
    different_serial[audio_page + 16U] = 0x77;
    different_serial[audio_page + 17U] = 0x88;
    std::fill(different_serial.begin() + static_cast<std::ptrdiff_t>(audio_page + 22U),
              different_serial.begin() + static_cast<std::ptrdiff_t>(audio_page + 26U), 0);
    const auto page_crc = ogg_crc(different_serial.data() + audio_page, audio_page_size);
    for (unsigned i = 0; i < 4; ++i)
        different_serial[audio_page + 22U + i] =
            static_cast<std::uint8_t>(page_crc >> (8U * i));
    validate_mode2_wave(different_serial);
}
void test_atomic_file_repair() {
    const auto unique = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto dir = std::filesystem::temp_directory_path() / ("ovcm-repair-" + unique);
    std::filesystem::create_directories(dir);
    const auto input = dir / "source.wav";
    const auto output = dir / "repaired.wav";
    const Bytes source = make_mode1_wave();
    {
        std::ofstream file(input, std::ios::binary);
        file.write(reinterpret_cast<const char*>(source.data()),
                   static_cast<std::streamsize>(source.size()));
        check(static_cast<bool>(file), "write temporary Mode 1 source");
    }
    {
        std::ofstream file(output, std::ios::binary);
        file << "replace-me";
    }
    const auto profile_path = dir / "profile.vorbis";
    const auto blocked_output = dir / "blocked-repaired.wav";
    const auto existing_profile = dir / "existing-profile.vorbis";
    const Bytes profile_sentinel{'k', 'e', 'e', 'p'};
    {
        std::ofstream file(existing_profile, std::ios::binary);
        file.write(reinterpret_cast<const char*>(profile_sentinel.data()),
                   static_cast<std::streamsize>(profile_sentinel.size()));
    }
    bool existing_profile_rejected = false;
    try { repair_mode1_wave_file(input, blocked_output, existing_profile); }
    catch (const FormatError&) { existing_profile_rejected = true; }
    check(existing_profile_rejected, "existing profile destination is rejected before Mode 2 output");
    check(!std::filesystem::exists(blocked_output),
          "Mode 2 output is not created when the profile destination already exists");
    {
        std::ifstream file(existing_profile, std::ios::binary);
        const Bytes preserved(std::istreambuf_iterator<char>(file), {});
        check(preserved == profile_sentinel, "existing profile destination remains unchanged");
    }
    const auto profile_directory = dir / "profile-directory";
    std::filesystem::create_directory(profile_directory);
    const auto blocked_directory_output = dir / "blocked-directory-repaired.wav";
    bool directory_profile_rejected = false;
    try { repair_mode1_wave_file(input, blocked_directory_output, profile_directory); }
    catch (const FormatError&) { directory_profile_rejected = true; }
    check(directory_profile_rejected, "directory sidecar destination is rejected during preflight");
    check(!std::filesystem::exists(blocked_directory_output),
          "directory sidecar rejection happens before Mode 2 output creation");
    bool existing_output_rejected = false;
    try { repair_mode1_wave_file(input, output, profile_path); }
    catch (const FormatError&) { existing_output_rejected = true; }
    check(existing_output_rejected, "existing destination is always rejected");
    const auto repaired_output = dir / "repaired-no-clobber.wav";
    repair_mode1_wave_file(input, repaired_output, profile_path);
    std::ifstream input_file(input, std::ios::binary);
    const Bytes unchanged(std::istreambuf_iterator<char>(input_file), {});
    input_file.close();
    check(unchanged == source, "source file remains unchanged");
    std::ifstream output_file(repaired_output, std::ios::binary);
    const Bytes repaired(std::istreambuf_iterator<char>(output_file), {});
    output_file.close();
    validate_mode2_wave(repaired);
    const auto parsed_source = parse_mode1_wave(source);
    std::ifstream profile_file(profile_path, std::ios::binary);
    const Bytes sidecar(std::istreambuf_iterator<char>(profile_file), {});
    profile_file.close();
    check(sidecar == parsed_source.profile_bundle,
          "profile sidecar is byte-identical to canonical three-header bundle");
    bool same_output_path_rejected = false;
    try { repair_mode1_wave_file(input, output, output); }
    catch (const FormatError&) { same_output_path_rejected = true; }
    check(same_output_path_rejected, "Mode 1 profile sidecar path cannot alias Mode 2 output");
    bool audio_in_sidecar_rejected = false;
    Bytes invalid_sidecar = parsed_source.profile_bundle;
    invalid_sidecar.insert(invalid_sidecar.end(), parsed_source.audio_pages.begin(),
                           parsed_source.audio_pages.end());
    try { write_profile_sidecar_file(dir / "invalid.vorbis", invalid_sidecar); }
    catch (const FormatError&) { audio_in_sidecar_rejected = true; }
    check(audio_in_sidecar_rejected, "profile sidecar rejects audio pages");
    bool same_path_rejected = false;
    try { repair_mode1_wave_file(input, input); }
    catch (const FormatError&) { same_path_rejected = true; }
    check(same_path_rejected, "same input/output path rejection");
    std::filesystem::remove_all(dir);
}
void test_ogg_headers() {
    Bytes stream;
    for (unsigned i = 0; i < 3; ++i) {
        const auto page = make_ogg_page(header_packet(i == 0 ? 1U : i == 1 ? 3U : 5U),
                                        i == 0 ? 0x02U : 0U, i);
        stream.insert(stream.end(), page.begin(), page.end());
    }
    const auto parsed = parse_vorbis_headers(stream);
    check(parsed.header_page_count == 3, "Ogg header page count");
    check(parsed.bundle == stream, "Ogg exact header bundle");
    check(parsed.sample_rate == 44100 && parsed.channels == 2, "Vorbis identification fields");
    Bytes with_audio = stream;
    const Bytes audio_packet{0x00, 0x01, 0x02};
    const auto audio_page = make_ogg_page(audio_packet, 0U, 3U);
    with_audio.insert(with_audio.end(), audio_page.begin(), audio_page.end());
    const auto with_audio_result = parse_vorbis_headers(with_audio, true);
    check(with_audio_result.has_audio_page && with_audio_result.audio_offset == stream.size(),
          "Ogg first audio page offset");
    stream[stream.size() - 1] ^= 1U;
    bool rejected = false;
    try { (void)parse_vorbis_headers(stream); } catch (const FormatError&) { rejected = true; }
    check(rejected, "Ogg CRC rejection");
}
}

void test_supported_sample_rates() {
    check(is_supported_mode1_sample_rate(11025U), "11025 Hz Mode 1 rate accepted");
    check(is_supported_mode1_sample_rate(22050U), "22050 Hz Mode 1 rate accepted");
    check(is_supported_mode1_sample_rate(44100U), "44100 Hz Mode 1 rate accepted");
    check(is_supported_mode1_sample_rate(48000U), "48000 Hz Mode 1 rate accepted");
    check(!is_supported_mode1_sample_rate(8000U), "8000 Hz Mode 1 rate rejected");
    check(!is_supported_mode1_sample_rate(96000U), "96000 Hz Mode 1 rate rejected");
    check(!is_supported_mode1_sample_rate(0U), "zero Mode 1 rate rejected");
}

int main() {
    try {
        test_riff();
        test_ogg_headers();
        test_mode1_wave_to_mode2();
        test_atomic_file_repair();
        test_supported_sample_rates();
        std::cout << "Repair format tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& e) {
        std::cerr << "Repair format tests failed: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
