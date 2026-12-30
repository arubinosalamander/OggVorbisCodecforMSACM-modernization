#include "legacy_wave_format.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using namespace vorbis_mf;

void check(bool condition, const std::string& message) {
    if (!condition)
        throw std::runtime_error(message);
}
}

int main() {
    try {
        unsigned profiles_checked = 0;
        for (const auto& tags : {
                 std::pair<uint16_t, uint16_t>{0x674f, 0x6750},
                 std::pair<uint16_t, uint16_t>{0x676f, 0x6770}}) {
            const Mode* mode1 = find_mode(tags.first);
            const Mode* mode2 = find_mode(tags.second);
            check(mode1 && mode2, "Mode 1/2 tag pair is not registered");

            for (unsigned rate : rates) {
                for (unsigned channels : {1u, 2u}) {
                    const int profile_row = row(rate, channels);
                    check(profile_row >= 0, "invalid legacy profile row");
                    for (unsigned quality = 0; quality < 11; ++quality) {
                        const uint32_t average =
                            bytes_per_sec[profile_row][quality];
                        const LegacyMode3HeaderView fixed =
                            find_legacy_mode3_header(
                                rate, channels, average, mode2->plus);
                        check(fixed.data && fixed.size,
                              "original ACM fixed-header oracle entry is missing");
                        const Bytes expected(fixed.data,
                                             fixed.data + fixed.size);

                        // Mode 1 and Mode 2 share the same RC3 codec setup.
                        // Their difference is where the header pages are stored.
                        Encoder mode1_encoder(rate, channels, average, *mode1);
                        Encoder mode2_encoder(rate, channels, average, *mode2);
                        check(mode1_encoder.headers == expected,
                              "Mode 1 generated headers differ from original ACM dump");
                        check(mode2_encoder.headers == expected,
                              "Mode 2 generated headers differ from original ACM dump");

                        // Mode 1 emits the original setup pages once, in-band.
                        const Bytes first_mode1_output =
                            mode1_encoder.push(nullptr, 0, false);
                        check(first_mode1_output == expected,
                              "Mode 1 did not emit the exact setup pages at stream start");
                        check(mode1_encoder.push(nullptr, 0, false).empty(),
                              "Mode 1 emitted its setup pages more than once");

                        // Mode 2 keeps those same pages in WAVEFORMATEX extra data.
                        const Bytes mode2_extra =
                            make_extra(*mode2, rate, channels, average);
                        check(mode2_extra.size() >= 8 + expected.size(),
                              "Mode 2 WAVEFORMATEX extra data is too short");
                        check(std::memcmp(mode2_extra.data() + 8,
                                          expected.data(), expected.size()) == 0,
                              "Mode 2 extra data differs from original ACM header pages");
                        const size_t trailing =
                            mode2_extra.size() - 8 - expected.size();
                        check(trailing <= 1 &&
                                  (trailing == 0 || mode2_extra.back() == 0),
                              "Mode 2 extra data has invalid alignment padding");
                        const Bytes first_mode2_output =
                            mode2_encoder.push(nullptr, 0, false);
                        check(first_mode2_output == expected,
                              "Mode 2 did not retain the original in-band header pages");
                        check(mode2_encoder.push(nullptr, 0, false).empty(),
                              "Mode 2 emitted its in-band headers more than once");

                        ++profiles_checked;
                    }
                }
            }
        }
        check(profiles_checked == 176,
              "did not verify all 176 original Mode 2/2+ profiles");

        std::cout << "Mode 1/2 header oracle: profiles=" << profiles_checked
                  << " mode1_in_band=byte-identical"
                  << " mode2_extra=byte-identical"
                  << " header_emission=once"
                  << " result=PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
