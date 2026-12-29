#include "legacy_wave_format.h"

#include <iostream>
#include <cstring>
#include <stdexcept>

int main() {
    using namespace vorbis_mf;
    try {
        if (mode3_header_profile_count != 88)
            throw std::runtime_error("expected all 88 current-upstream Mode 3 profiles");
        if (mode3_header_blob_count == 0)
            throw std::runtime_error("current-upstream Mode 3 header blob table is empty");
        const Mode* mode3 = find_mode(0x6751);
        if (!mode3)
            throw std::runtime_error("Mode 3 WAVE tag lookup failed");

        for (const Mode3HeaderProfile& profile : mode3_header_profiles) {
            const Bytes headers = mode3_headers_for_profile(
                profile.rate, profile.channels, profile.average_bytes_per_second);
            if (headers.empty() || headers.size() != profile.byte_size)
                throw std::runtime_error("Mode 3 profile lookup returned invalid header bytes");
            Encoder dynamic_encoder(profile.rate, profile.channels,
                profile.average_bytes_per_second, *mode3);
            if (headers != dynamic_encoder.headers)
                throw std::runtime_error("fixed table differs from current upstream encoder output");
            Decoder decoder(profile.rate, profile.channels, headers);
            decoder.finish();
        }
        if (!mode3_headers_for_profile(44100, 2, 56251).empty())
            throw std::runtime_error("unknown Mode 3 profile unexpectedly resolved");

        uint8_t seek_fixture_extra[16] = {};
        std::memcpy(seek_fixture_extra + 8, "OVM3", 4);
        seek_fixture_extra[12] = static_cast<uint8_t>(56250 & 0xff);
        seek_fixture_extra[13] = static_cast<uint8_t>((56250 >> 8) & 0xff);
        seek_fixture_extra[14] = static_cast<uint8_t>((56250 >> 16) & 0xff);
        seek_fixture_extra[15] = static_cast<uint8_t>((56250 >> 24) & 0xff);
        const Bytes normalized_headers = decoder_headers(
            *mode3, 44100, 2, 14104, seek_fixture_extra,
            sizeof(seek_fixture_extra));
        const Bytes original_headers = mode3_headers_for_profile(44100, 2, 56250);
        if (normalized_headers != original_headers)
            throw std::runtime_error("normalized seek average lost the original upstream Mode 3 profile");
        const Mode* mode3plus = find_mode(0x6771);
        if (!mode3plus || decoder_headers(*mode3plus, 44100, 2, 13815,
                seek_fixture_extra, sizeof(seek_fixture_extra)) != original_headers)
            throw std::runtime_error("Mode 3-plus normalized seek profile was not preserved");
        std::cout << "Upstream libvorbis " << mode3_header_vorbis_version
                  << ": generated and validated " << mode3_header_profile_count
                  << " Mode 3 profiles (" << mode3_header_blob_count
                  << " unique setup-header blobs)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
