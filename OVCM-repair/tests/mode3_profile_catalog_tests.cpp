#include "mode3_profile_catalog.hpp"

#include <cstdlib>
#include <iostream>
#include <limits>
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
void u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
Bytes packet(std::uint8_t type) {
    Bytes value{type, 'v', 'o', 'r', 'b', 'i', 's'};
    value.resize(type == 1U ? 30U : type == 3U ? 16U : 8U, 0);
    if (type == 1U) {
        value[11] = 2; value[12] = 0x44; value[13] = 0xac; value[29] = 1;
    }
    if (type == 3U) value[15] = 1;
    return value;
}
Bytes page(const Bytes& value, std::uint8_t flags, std::uint32_t sequence,
           std::uint32_t serial) {
    Bytes result;
    four(result, "OggS"); result.push_back(0); result.push_back(flags);
    for (unsigned i = 0; i < 8; ++i) result.push_back(0);
    u32(result, serial); u32(result, sequence); u32(result, 0);
    result.push_back(1U); // one lacing segment for this test packet
    result.push_back(static_cast<std::uint8_t>(value.size()));
    result.insert(result.end(), value.begin(), value.end());
    const auto crc = ogg_crc(result.data(), result.size());
    for (unsigned i = 0; i < 4; ++i)
        result[22 + i] = static_cast<std::uint8_t>(crc >> (8U * i));
    return result;
}
Bytes bundle(std::uint32_t serial) {
    Bytes result;
    for (unsigned i = 0; i < 3; ++i) {
        const auto value = packet(i == 0 ? 1U : i == 1 ? 3U : 5U);
        const auto encoded = page(value, i == 0 ? 0x02U : 0U, i, serial);
        result.insert(result.end(), encoded.begin(), encoded.end());
    }
    return result;
}
void test_exact_precedence_and_deduplication() {
    Mode3ProfileCatalog catalog;
    const Bytes same = bundle(0x11223344U);
    catalog.add({Mode3ProfileFamily::ProductRc3, 44100, 2, 56000, same});
    catalog.add({Mode3ProfileFamily::UpstreamLibvorbis, 44100, 2, 56000, same});
    catalog.add({Mode3ProfileFamily::ProductRc3, 44100, 2, 60000, bundle(0x55667788U)});
    const auto exact = catalog.find(44100, 2, 56000, 10000);
    check(exact.size() == 1, "identical exact profiles deduplicated");
    check(exact[0].origins.size() == 2, "deduplicated profile retains both table origins");
    check(exact[0].average_distance == 0, "exact candidate has zero distance");
    const auto fallback = catalog.find(44100, 2, 56000, 5000, true);
    check(fallback.size() == 1U && fallback[0].average_distance == 4000U,
          "neighbor-only fallback excludes exact candidates after exact decode failure");
}
void test_neighbor_search_is_bounded_and_deterministic() {
    Mode3ProfileCatalog catalog;
    catalog.add({Mode3ProfileFamily::ProductRc3, 44100, 2, 50000, bundle(1)});
    catalog.add({Mode3ProfileFamily::UpstreamLibvorbis, 44100, 2, 60000, bundle(2)});
    const auto neighbors = catalog.find(44100, 2, 55000, 5000);
    check(neighbors.size() == 2, "bounded neighbor search returns both equidistant profiles");
    check(neighbors[0].average_distance == 5000 &&
          neighbors[1].average_distance == 5000, "neighbor distances recorded");
    check(catalog.find(44100, 2, 55000, 4999).empty(),
          "neighbor outside configured bound rejected");
    check(catalog.find(44100, 2, 0, std::numeric_limits<std::uint32_t>::max()).size() == 2U,
          "unknown average rate searches all profiles within matching format");
}
void test_format_and_bundle_validation() {
    Mode3ProfileCatalog catalog;
    bool bad_rate = false;
    try { catalog.add({Mode3ProfileFamily::ProductRc3, 8000, 2, 56000, bundle(3)}); }
    catch (const FormatError&) { bad_rate = true; }
    check(bad_rate, "unsupported sample rate rejected");
    bool bad_bundle = false;
    try { catalog.add({Mode3ProfileFamily::ProductRc3, 44100, 2, 56000, Bytes{1,2,3}}); }
    catch (const FormatError&) { bad_bundle = true; }
    check(bad_bundle, "malformed header bundle rejected");
    bool bad_format = false;
    try { catalog.add({Mode3ProfileFamily::ProductRc3, 44100, 1, 56000, bundle(4)}); }
    catch (const FormatError&) { bad_format = true; }
    check(bad_format, "bundle sample-rate/channel metadata mismatch rejected");
}
}

int main() {
    try {
        test_exact_precedence_and_deduplication();
        test_neighbor_search_is_bounded_and_deterministic();
        test_format_and_bundle_validation();
        std::cout << "Repair Mode 3 catalog tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 catalog tests failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
