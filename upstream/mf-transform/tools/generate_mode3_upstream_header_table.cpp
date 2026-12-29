#include "decoder.h"

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef OVCM_UPSTREAM_VORBIS_VERSION
#define OVCM_UPSTREAM_VORBIS_VERSION "unknown"
#endif

namespace {
using namespace vorbis_mf;
struct Profile { unsigned rate; unsigned channels; uint32_t average; uint32_t size; size_t blob; };

std::string base64(const Bytes& bytes) {
    static constexpr char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((bytes.size() + 2) / 3 * 4);
    for (size_t i = 0; i < bytes.size(); i += 3) {
        const uint32_t a = bytes[i];
        const uint32_t b = i + 1 < bytes.size() ? bytes[i + 1] : 0;
        const uint32_t c = i + 2 < bytes.size() ? bytes[i + 2] : 0;
        const uint32_t value = (a << 16) | (b << 8) | c;
        out.push_back(alphabet[(value >> 18) & 63]);
        out.push_back(alphabet[(value >> 12) & 63]);
        out.push_back(i + 1 < bytes.size() ? alphabet[(value >> 6) & 63] : '=');
        out.push_back(i + 2 < bytes.size() ? alphabet[value & 63] : '=');
    }
    return out;
}

void emit(const std::string& path, const std::vector<Profile>& profiles,
          const std::vector<Bytes>& blobs) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot create generated upstream Mode 3 table");
    out << "#pragma once\n"
        << "// Generated from vendored libvorbis " << OVCM_UPSTREAM_VORBIS_VERSION
        << " by mode3_upstream_header_table_generator.cpp.\n"
        << "#include <cstddef>\n#include <cstdint>\n#include <vector>\n"
        << "namespace vorbis_mf {\n"
        << "inline constexpr const char mode3_header_vorbis_version[] = \""
        << OVCM_UPSTREAM_VORBIS_VERSION << "\";\n"
        << "struct Mode3HeaderProfile { unsigned rate; unsigned channels; "
           "uint32_t average_bytes_per_second; uint32_t byte_size; uint16_t blob_index; };\n";
    for (size_t i = 0; i < blobs.size(); ++i) {
        std::ostringstream name;
        name << "mode3_header_blob_" << std::setw(2) << std::setfill('0') << i;
        const std::string encoded = base64(blobs[i]);
        out << "inline constexpr char " << name.str() << "[] =\n";
        for (size_t offset = 0; offset < encoded.size(); offset += 96)
            out << "    \"" << encoded.substr(offset, 96) << "\"\n";
        out << "    ;\n";
    }
    out << "inline constexpr const char* mode3_header_blobs[] = {\n";
    for (size_t i = 0; i < blobs.size(); ++i)
        out << "    mode3_header_blob_" << std::setw(2) << std::setfill('0') << i
            << (i + 1 == blobs.size() ? "\n" : ",\n");
    out << "};\ninline constexpr Mode3HeaderProfile mode3_header_profiles[] = {\n";
    for (const auto& p : profiles)
        out << "    {" << p.rate << "u, " << p.channels << "u, " << p.average
            << "u, " << p.size << "u, " << p.blob << "u},\n";
    out << "};\n"
        << "inline constexpr size_t mode3_header_profile_count = sizeof(mode3_header_profiles) / sizeof(mode3_header_profiles[0]);\n"
        << "inline constexpr size_t mode3_header_blob_count = sizeof(mode3_header_blobs) / sizeof(mode3_header_blobs[0]);\n"
        << "inline int mode3_base64_value(unsigned char c) {\n"
        << " if(c>='A'&&c<='Z')return c-'A'; if(c>='a'&&c<='z')return c-'a'+26;\n"
        << " if(c>='0'&&c<='9')return c-'0'+52; if(c=='+')return 62; if(c=='/')return 63; return -1; }\n"
        << "inline std::vector<uint8_t> mode3_decode_base64(const char* s) {\n"
        << " std::vector<uint8_t> out; uint32_t acc=0; unsigned bits=0;\n"
        << " for(const auto*p=reinterpret_cast<const unsigned char*>(s);*p;++p){if(*p=='=')break;int v=mode3_base64_value(*p);if(v<0)continue;acc=(acc<<6)|uint32_t(v);bits+=6;if(bits>=8){bits-=8;out.push_back(uint8_t((acc>>bits)&255));}} return out; }\n"
        << "inline std::vector<uint8_t> mode3_headers_for_profile(unsigned r,unsigned c,uint32_t a){\n"
        << " for(const auto&p:mode3_header_profiles)if(p.rate==r&&p.channels==c&&p.average_bytes_per_second==a){auto h=mode3_decode_base64(mode3_header_blobs[p.blob_index]);if(h.size()!=p.byte_size)return {};return h;}return {}; }\n"
        << "} // namespace vorbis_mf\n";
    if (!out) throw std::runtime_error("failed writing generated upstream table");
}
}

int main(int argc, char** argv) {
    using namespace vorbis_mf;
    try {
        if (argc != 2) {
            std::cerr << "usage: mode3_upstream_header_table_generator <output-header>\n";
            return 2;
        }
        const Mode* mode = find_mode(0x6751);
        require(mode != nullptr, "Mode 3 mode descriptor missing");
        std::vector<Profile> profiles;
        std::vector<Bytes> blobs;
        for (unsigned rate : rates) {
            for (unsigned channels : {1u, 2u}) {
                const int r = row(rate, channels);
                require(r >= 0, "unsupported profile row");
                for (unsigned q = 0; q < 11; ++q) {
                    const uint32_t average = bytes_per_sec[r][q];
                    Encoder encoder(rate, channels, average, *mode);
                    const Bytes& headers = encoder.headers;
                    require(!headers.empty(), "upstream encoder produced empty headers");
                    Decoder decoder(rate, channels, headers);
                    decoder.finish();
                    size_t index = 0;
                    while (index < blobs.size() && blobs[index] != headers) ++index;
                    if (index == blobs.size()) blobs.push_back(headers);
                    profiles.push_back({rate, channels, average,
                        static_cast<uint32_t>(headers.size()), index});
                }
            }
        }
        require(profiles.size() == 88, "did not generate all 88 upstream profiles");
        emit(argv[1], profiles, blobs);
        std::cout << "Generated " << profiles.size() << " Mode 3 profiles from libvorbis "
                  << OVCM_UPSTREAM_VORBIS_VERSION << " (" << blobs.size()
                  << " unique setup-header blobs) -> " << argv[1] << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
