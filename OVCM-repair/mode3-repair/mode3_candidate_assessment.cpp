#include "mode3_candidate_assessment.hpp"

#include <utility>

namespace ovcm::repair {

Mode3CandidateSetAssessment rank_mode3_candidate_results(
    const std::vector<Mode3ProfileCandidate>& candidates,
    const std::vector<Mode3DecodeResult>& decode_results) {
    if (candidates.size() != decode_results.size())
        throw FormatError("Mode 3 candidate/result count mismatch");

    Mode3CandidateSetAssessment assessment;
    assessment.candidates.reserve(candidates.size());
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        Mode3CandidateAssessment item;
        item.candidate_index = i;
        item.decode = decode_results[i];
        item.structurally_consistent =
            item.decode.success && item.decode.matches_terminal_granule;
        if (item.structurally_consistent)
            assessment.structurally_consistent_indices.push_back(i);
        assessment.candidates.push_back(std::move(item));
    }
    assessment.ambiguous = assessment.structurally_consistent_indices.size() > 1U;
    // Successful decode and duration agreement cannot identify a setup header.
    assessment.exact_profile_proven = false;
    return assessment;
}

Mode3CandidateSetAssessment assess_mode3_candidates(
    const Mode3WaveInput& input,
    const std::vector<Mode3ProfileCandidate>& candidates) {
    std::vector<Mode3DecodeResult> results;
    results.reserve(candidates.size());
    for (const auto& candidate : candidates)
        results.push_back(decode_mode3_candidate(input, candidate));
    return rank_mode3_candidate_results(candidates, results);
}

} // namespace ovcm::repair
