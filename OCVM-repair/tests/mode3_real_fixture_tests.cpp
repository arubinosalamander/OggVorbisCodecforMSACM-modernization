#include "mode3_candidate_assessment.hpp"
#include "mode3_profile_tables.hpp"
#include "mode3_wave.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace ovcm::repair;

namespace {
Bytes read_fixture(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot open real Mode 3 WAVE fixture");
    Bytes bytes(std::istreambuf_iterator<char>(file), {});
    file.close();
    return bytes;
}

void verify_fixture(const std::filesystem::path& path,
                    const Mode3ProfileCatalog& catalog) {
    const Bytes source = read_fixture(path);
    const auto input = parse_mode3_wave(source);
    const std::uint32_t requested_average =
        input.embedded_profile_average_bytes_per_second.value_or(
            input.average_bytes_per_second);
    const std::uint32_t maximum_distance = requested_average == 0U
        ? std::numeric_limits<std::uint32_t>::max() : 10000U;

    auto candidates = catalog.find(input.sample_rate, input.channels,
                                   requested_average, maximum_distance);
    if (candidates.empty())
        throw std::runtime_error(path.filename().string() + ": no profile candidates");
    auto assessment = assess_mode3_candidates(input, candidates);

    const bool exact_tier = std::any_of(candidates.begin(), candidates.end(),
        [](const Mode3ProfileCandidate& candidate) {
            return candidate.average_distance == 0U;
        });
    if (assessment.best_candidate_indices.empty() && exact_tier) {
        auto neighbors = catalog.find(input.sample_rate, input.channels,
                                      requested_average, maximum_distance, true);
        if (!neighbors.empty()) {
            candidates = std::move(neighbors);
            assessment = assess_mode3_candidates(input, candidates);
        }
    }
    if (assessment.best_candidate_indices.empty())
        throw std::runtime_error(path.filename().string() +
            ": no candidate passes full decode/granule checks");
    const auto selected = assessment.best_candidate_indices.front();
    const auto& candidate = candidates[selected];
    if (!assessment.results[selected].decode.success ||
        !assessment.results[selected].decode.matches_terminal_granule)
        throw std::runtime_error(path.filename().string() + ": selected profile lacks full decode evidence");

    const Bytes mode2 = build_mode2_wave_from_mode3(input, candidate);
    validate_mode2_wave(mode2);
    const auto riff = RiffDocument::parse(mode2, "WAVE");
    bool audio_preserved = false;
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "data" &&
            chunk.payload_size == input.ogg_data.size() &&
            std::equal(input.ogg_data.begin(), input.ogg_data.end(),
                mode2.begin() + static_cast<std::ptrdiff_t>(chunk.payload_offset)))
            audio_preserved = true;
    }
    if (!audio_preserved)
        throw std::runtime_error(path.filename().string() + ": Mode 2 conversion changed compressed audio bytes");

    std::cout << path.filename().string() << ": "
              << input.sample_rate << " Hz, " << input.channels << " ch, "
              << candidates.size() << " candidate(s), best set "
              << assessment.best_candidate_indices.size() << ", selected average "
              << candidate.nearest_average_bytes_per_second << ", "
              << assessment.results[selected].decode.decoded_sample_count
              << " decoded sample frames.\n";
}
}

int main() {
    try {
        Mode3ProfileCatalog catalog;
        for (auto& profile : load_product_rc3_mode3_profiles())
            catalog.add(std::move(profile));
        for (auto& profile : load_upstream_mode3_profiles())
            catalog.add(std::move(profile));
        const auto root = std::filesystem::path(OVCM_REPAIR_REPO_ROOT);
        verify_fixture(root / "test-data" / "wav" / "ovcm-6751.wav", catalog);
        verify_fixture(root / "test-data" / "wav" / "ovcm-6771.wav", catalog);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 real fixture test failed: " << error.what() << '\n';
        return 1;
    }
}
