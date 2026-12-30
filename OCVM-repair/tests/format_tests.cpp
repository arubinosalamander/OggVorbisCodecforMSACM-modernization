#include "repair_format.hpp"

#include <cstdlib>
#include <iostream>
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
Bytes make_riff() {
    Bytes b;
    put_four(b, "RIFF"); put32(b, 14); put_four(b, "WAVE");
    put_four(b, "JUNK"); put32(b, 1); b.push_back(0x42); b.push_back(0);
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

int main() {
    try {
        test_riff();
        test_ogg_headers();
        std::cout << "Repair format tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& e) {
        std::cerr << "Repair format tests failed: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
