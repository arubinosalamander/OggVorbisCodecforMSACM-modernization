#include "mode3_candidate_assessment.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

namespace {
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
Mode3ProfileCandidate candidate(std::uint64_t distance) {
    Mode3ProfileCandidate value;
    value.sample_rate = 44100;
    value.channels = 2;
    value.average_distance = distance;
    return value;
}
Mode3DecodeResult decoded(bool success, bool granule, bool fact) {
    Mode3DecodeResult value;
    value.success = success;
    value.matches_terminal_granule = granule;
    value.matches_fact_sample_count = fact;
    value.decoded_sample_count = success ? 1024U : 0U;
    return value;
}
void test_unique_best_is_not_proof() {
    const std::vector<Mode3ProfileCandidate> candidates{
        candidate(0), candidate(100)};
    const std::vector<Mode3DecodeResult> results{
        decoded(true, true, true), decoded(true, true, false)};
    const auto ranked = rank_mode3_candidate_results(candidates, results);
    check(ranked.structurally_consistent_indices.size() == 2U,
          "both decodable candidates remain structurally consistent");
    check(ranked.ambiguous && !ranked.exact_profile_proven,
          "duration clues do not rank a profile as the exact identity");
}
void test_equal_evidence_is_ambiguous() {
    const std::vector<Mode3ProfileCandidate> candidates{
        candidate(50), candidate(50)};
    const std::vector<Mode3DecodeResult> results{
        decoded(true, true, false), decoded(true, true, false)};
    const auto ranked = rank_mode3_candidate_results(candidates, results);
    check(ranked.ambiguous && ranked.structurally_consistent_indices.size() == 2U,
          "equally supported candidates remain ambiguous");
}
void test_granule_mismatch_is_not_eligible() {
    const std::vector<Mode3ProfileCandidate> candidates{candidate(0)};
    const std::vector<Mode3DecodeResult> results{decoded(true, false, true)};
    const auto ranked = rank_mode3_candidate_results(candidates, results);
    check(ranked.structurally_consistent_indices.empty() &&
          !ranked.candidates[0].structurally_consistent,
          "decode success without terminal-granule agreement is not eligible");
}
}
int main() {
    try {
        test_unique_best_is_not_proof();
        test_equal_evidence_is_ambiguous();
        test_granule_mismatch_is_not_eligible();
        std::cout << "Repair Mode 3 candidate assessment tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 candidate assessment tests failed: "
                  << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
