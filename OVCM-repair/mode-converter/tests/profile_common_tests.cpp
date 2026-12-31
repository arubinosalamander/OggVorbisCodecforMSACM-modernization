#include "profile/header_generation.hpp"
#include "profile/header_profile.hpp"
#include "profile/profile_bundle_set.hpp"
#include "ogg/ogg.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
using ovcm::repair::Bytes;

void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i) {
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
    }
}
void overwrite_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i) {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
    }
}
Bytes make_page(const Bytes& packet, std::uint8_t flags,
                std::uint32_t serial, std::uint32_t sequence) {
    Bytes page{'O','g','g','S',0U,flags};
    for (unsigned i = 0; i < 8U; ++i) page.push_back(0U);
    append_u32(page, serial);
    append_u32(page, sequence);
    append_u32(page, 0U);
    page.push_back(1U);
    page.push_back(static_cast<std::uint8_t>(packet.size()));
    page.insert(page.end(), packet.begin(), packet.end());
    overwrite_u32(page, 22U, ovcm::repair::ogg_crc(page.data(), page.size()));
    return page;
}
Bytes make_bundle(std::uint32_t rate, std::uint8_t channels,
                  std::uint32_t serial) {
    Bytes identification(30U, 0U);
    identification[0] = 1U;
    const char signature[] = "vorbis";
    for (std::size_t i = 0; i < 6U; ++i)
        identification[1U + i] = static_cast<std::uint8_t>(signature[i]);
    identification[11U] = channels;
    identification[12U] = static_cast<std::uint8_t>(rate);
    identification[13U] = static_cast<std::uint8_t>(rate >> 8U);
    identification[14U] = static_cast<std::uint8_t>(rate >> 16U);
    identification[15U] = static_cast<std::uint8_t>(rate >> 24U);
    identification[29U] = 1U;
    Bytes comment{3U,'v','o','r','b','i','s',0U};
    Bytes setup{5U,'v','o','r','b','i','s',0U};
    Bytes bundle = make_page(identification, 0x02U, serial, 0U);
    const Bytes second = make_page(comment, 0U, serial, 1U);
    const Bytes third = make_page(setup, 0U, serial, 2U);
    bundle.insert(bundle.end(), second.begin(), second.end());
    bundle.insert(bundle.end(), third.begin(), third.end());
    return bundle;
}
std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}
bool check(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
} // namespace

int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::profile;
    unsigned failures = 0U;

    const Bytes stored_bundle = make_bundle(44100U, 2U, 0x12345678U);
    const Bytes candidate_bundle = make_bundle(44100U, 2U, 0x87654321U);
    HeaderProfile profile{"ACM/V1", 42U, 44100U, 2U, 176400U, stored_bundle};
    const std::vector<HeaderProfile> catalog{profile};

    const auto matches = identify_header_profile(candidate_bundle, catalog);
    failures += check(matches.size() == 1U, "packet identity ignores Ogg serial/CRC framing") ? 0U : 1U;
    failures += check(matches.size() == 1U &&
                       matches[0].table_id == "ACM/V1" && matches[0].table_index == 42U,
                       "exact table identity is returned") ? 0U : 1U;

    HeaderProfile duplicate = profile;
    duplicate.table_id = "upstream/V2";
    duplicate.table_index = 7U;
    const auto ambiguous = identify_header_profile(candidate_bundle, {profile, duplicate});
    failures += check(ambiguous.size() == 2U, "duplicate exact profiles remain explicitly ambiguous") ? 0U : 1U;
    const std::vector<Bytes> repeated_bundles{stored_bundle, stored_bundle};
    const auto duplicate_index = find_profile_bundle(repeated_bundles, candidate_bundle);
    failures += check(duplicate_index && *duplicate_index == 0U,
                       "shared candidate identity collapses byte-identical profile bundles") ? 0U : 1U;

    const Bytes wrong_rate = make_bundle(48000U, 2U, 0x87654321U);
    failures += check(identify_header_profile(wrong_rate, catalog).empty(),
                       "different sample rate does not match") ? 0U : 1U;

    const Bytes generated = generate_header_pages(profile, 0x10203040U);
    const VorbisHeaders parsed = parse_vorbis_headers(generated, false);
    failures += check(parsed.serial == 0x10203040U && parsed.header_packets.size() == 3U,
                       "generated pages use target serial and retain all three packets") ? 0U : 1U;
    failures += check(parsed.header_packets == parse_vorbis_headers(stored_bundle).header_packets,
                       "header generation preserves exact packet payloads") ? 0U : 1U;

    HeaderProfile bad = profile;
    bad.bundle.back() ^= 0x01U;
    bool rejected = false;
    try { (void)generate_header_pages(bad, 0x10203040U); }
    catch (const FormatError&) { rejected = true; }
    failures += check(rejected, "invalid profile CRC is rejected") ? 0U : 1U;

    if (failures != 0U) {
        std::cerr << failures << " profile-common test(s) failed\n";
        return 1;
    }
    std::cout << "All profile-common tests passed\n";
    return 0;
}
