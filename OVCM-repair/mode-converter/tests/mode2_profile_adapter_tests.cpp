#include "mode2/mode2.hpp"
#include "repair_io.hpp"
#include "mode2_profile_adapter.hpp"
#include "mode1_wave_adapter.hpp"
#include "profile/header_generation.hpp"
#include "profile_catalog_adapter.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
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
Bytes make_audio_page() {
    Bytes page{'O','g','g','S',0U,0x04U};
    for (unsigned i = 0; i < 8U; ++i) page.push_back(0U);
    append_u32(page, 0x10203040U);
    append_u32(page, 0U);
    append_u32(page, 0U);
    page.push_back(1U);
    page.push_back(1U);
    page.push_back(0U);
    overwrite_u32(page, 22U, ovcm::repair::ogg_crc(page.data(), page.size()));
    return page;
}
bool check(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
bool has_match(const std::vector<ovcm::repair::profile::HeaderProfileMatch>& matches,
               const ovcm::repair::profile::HeaderProfile& profile) {
    return std::any_of(matches.begin(), matches.end(),
        [&](const auto& match) {
            return match.table_id == profile.table_id &&
                   match.table_index == profile.table_index;
        });
}
} // namespace

int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    unsigned failures = 0U;

    const auto catalog = load_header_profile_catalog();
    std::size_t rc3_count = 0U;
    std::size_t upstream_count = 0U;
    const profile::HeaderProfile* rc3 = nullptr;
    const profile::HeaderProfile* upstream = nullptr;
    for (const auto& entry : catalog) {
        if (entry.table_id == "ACM/V1") {
            ++rc3_count;
            if (rc3 == nullptr) rc3 = &entry;
        } else if (entry.table_id == "upstream V2") {
            ++upstream_count;
            if (upstream == nullptr) upstream = &entry;
        }
    }
    failures += check(rc3_count == 176U, "catalog exposes all 176 ACM/V1 profiles") ? 0U : 1U;
    failures += check(upstream_count == 88U, "catalog exposes all 88 upstream V2 profiles") ? 0U : 1U;
    if (rc3 == nullptr || upstream == nullptr) {
        std::cerr << "profile table provider catalog is incomplete\n";
        return 1;
    }

    const Bytes audio = make_audio_page();
    const Bytes version_prefix{0x01U,0x02U,0x02U,0x20U,0x31U,0x12U,0x01U,0x20U};
    for (const auto* selected : {rc3, upstream}) {
        Mode2WaveSpec spec;
        spec.output_tag = 0x6750U;
        spec.channels = selected->channels;
        spec.sample_rate = selected->sample_rate;
        spec.average_bytes_per_second = selected->average_bytes_per_second;
        spec.version_prefix = version_prefix;
        spec.profile_bundle = selected->bundle;
        spec.ogg_data = audio;
        const Bytes wave = build_mode2_wave_common(spec);

        const Mode2ProfileExtraction extracted = extract_mode2_profile(wave);
        failures += check(extracted.profile_bundle == selected->bundle,
                          "Mode 2 adapter extracts the raw header bundle without legacy prefix") ? 0U : 1U;
        failures += check(extracted.ogg_audio_pages == audio &&
                          extracted.sample_rate == selected->sample_rate &&
                          extracted.channels == selected->channels,
                          "Mode 2 adapter preserves audio pages and format metadata") ? 0U : 1U;

        // Reproduce the original ACM layout: the three header pages are
        // present in data as well as duplicated in WAVEFORMATEX extra.
        Bytes inband = profile::generate_header_pages(*selected, 0x10203040U);
        const VorbisHeaders inband_info = parse_vorbis_headers(inband, false);
        Bytes inband_audio = audio;
        overwrite_u32(inband_audio, 14U, inband_info.serial);
        overwrite_u32(inband_audio, 18U, static_cast<std::uint32_t>(inband_info.header_page_count));
        overwrite_u32(inband_audio, 22U, 0U);
        overwrite_u32(inband_audio, 22U, ogg_crc(inband_audio.data(), inband_audio.size()));
        inband.insert(inband.end(), inband_audio.begin(), inband_audio.end());
        spec.ogg_data = inband;
        const Bytes original_acm_wave = build_mode2_wave_common(spec);
        const Mode2ProfileExtraction original_extracted = extract_mode2_profile(original_acm_wave);
        failures += check(original_extracted.ogg_audio_pages == inband_audio,
                          "original ACM in-band headers are validated and stripped exactly once") ? 0U : 1;
        const auto original_identified = identify_mode2_header_profile(original_acm_wave, catalog);
        failures += check(has_match(original_identified.matches, *selected),
                          "original ACM in-band profile matches the duplicated WAVEFORMATEX profile") ? 0U : 1;

        const auto conflicting = std::find_if(catalog.begin(), catalog.end(),
            [&](const profile::HeaderProfile& item) {
                return item.sample_rate == selected->sample_rate &&
                       item.channels == selected->channels &&
                       item.bundle != selected->bundle;
            });
        if (conflicting != catalog.end()) {
            Mode2WaveSpec mismatch = spec;
            mismatch.average_bytes_per_second = conflicting->average_bytes_per_second;
            mismatch.profile_bundle = conflicting->bundle;
            mismatch.ogg_data = inband;
            bool mismatch_rejected = false;
            try { (void)build_mode2_wave_common(mismatch); }
            catch (const FormatError&) { mismatch_rejected = true; }
            failures += check(mismatch_rejected,
                              "mismatched in-band headers are rejected rather than duplicated") ? 0U : 1U;
        }

        const Mode2ProfileIdentification identified =
            identify_mode2_header_profile(wave, catalog);
        failures += check(has_match(identified.matches, *selected),
                          "Mode 2 header profile resolves to its source table/index") ? 0U : 1U;

        // The embedded three-header bundle is authoritative even when it
        // is absent from the enabled profile catalog.
        const std::vector<profile::HeaderProfile> empty_catalog;
        const auto embedded_only = identify_mode2_header_profile(wave, empty_catalog);
        profile::HeaderProfile embedded_profile = *selected;
        embedded_profile.table_id = "embedded";
        const Bytes mode1_without_catalog =
            build_mode1_wave_from_mode2(embedded_only, embedded_profile);
        failures += check(!mode1_without_catalog.empty(),
            "Mode 2 to Mode 1 conversion does not require profile-table membership") ? 0U : 1;

        const Bytes generated = profile::generate_header_pages(*selected, 0x55667788U);
        const VorbisHeaders generated_headers = parse_vorbis_headers(generated, false);
        failures += check(generated_headers.serial == 0x55667788U &&
                          generated_headers.header_packets.size() == 3U,
                          "selected table profile generates a valid target header stream") ? 0U : 1U;
    }

    const Bytes real_mode2_plus_fixture = read_wave_file(
        std::filesystem::path(OVCM_REPAIR_REPO_ROOT) /
        "test-data/wav/ovcm-6770.wav");
    validate_mode2_wave(real_mode2_plus_fixture);

    // Mode 2+ fact is advisory legacy metadata: accept 9,792 even when
    // the Ogg EOS granule differs. Base Mode 2 retains the equality check.
    Mode2WaveSpec fact_spec;
    fact_spec.output_tag = 0x6770U;
    fact_spec.channels = rc3->channels;
    fact_spec.sample_rate = rc3->sample_rate;
    fact_spec.average_bytes_per_second = rc3->average_bytes_per_second;
    fact_spec.version_prefix = version_prefix;
    fact_spec.profile_bundle = rc3->bundle;
    fact_spec.ogg_data = audio;
    Bytes plus_fact_wave = build_mode2_wave_common(fact_spec);
    const Bytes fact_signature{'f','a','c','t'};
    const auto plus_fact = std::search(plus_fact_wave.begin(), plus_fact_wave.end(),
        fact_signature.begin(), fact_signature.end());
    if (plus_fact == plus_fact_wave.end())
        throw std::runtime_error("Mode 2+ regression fixture has no fact chunk");
    overwrite_u32(plus_fact_wave,
        static_cast<std::size_t>(std::distance(plus_fact_wave.begin(), plus_fact)) + 8U,
        9792U);
    try {
        validate_mode2_wave(plus_fact_wave);
    } catch (const FormatError& error) {
        std::cerr << "Mode 2+ advisory fact regression failed: " << error.what() << '\n';
        ++failures;
    }

    fact_spec.output_tag = 0x6750U;
    fact_spec.add_fact_if_missing = true;
    Bytes base_fact_wave = build_mode2_wave_common(fact_spec);
    const auto base_fact = std::search(base_fact_wave.begin(), base_fact_wave.end(),
        fact_signature.begin(), fact_signature.end());
    if (base_fact == base_fact_wave.end())
        throw std::runtime_error("base Mode 2 regression fixture has no fact chunk");
    overwrite_u32(base_fact_wave,
        static_cast<std::size_t>(std::distance(base_fact_wave.begin(), base_fact)) + 8U,
        9792U);
    bool base_fact_rejected = false;
    try { validate_mode2_wave(base_fact_wave); }
    catch (const FormatError&) { base_fact_rejected = true; }
    failures += check(base_fact_rejected,
        "base Mode 2 still rejects a fact count that differs from Ogg EOS") ? 0U : 1;

    if (failures != 0U) {
        std::cerr << failures << " Mode 2 profile adapter test(s) failed\n";
        return 1;
    }
    std::cout << "All Mode 2 profile adapter tests passed\n";
    return 0;
}
