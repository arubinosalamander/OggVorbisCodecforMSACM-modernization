#pragma once

#include "mode3_profile_decode.hpp"

#include <cstddef>
#include <vector>

namespace ovcm::repair {

#ifdef OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE
struct Mode3CandidateAssessment {
    std::size_t candidate_index = 0;
    Mode3DecodeResult decode;
    unsigned evidence_score = 0;
    bool eligible = false;
};

struct Mode3CandidateSetAssessment {
    std::vector<Mode3CandidateAssessment> candidates;
    std::vector<std::size_t> best_candidate_indices;
    bool ambiguous = false;
    // Decoder acceptance and matching duration clues cannot prove exact
    // setup identity for packet streams without an independent fingerprint.
    bool exact_profile_proven = false;
};

Mode3CandidateSetAssessment rank_mode3_candidate_results(
    const std::vector<Mode3ProfileCandidate>& candidates,
    const std::vector<Mode3DecodeResult>& decode_results);

Mode3CandidateSetAssessment assess_mode3_candidates(
    const Mode3WaveInput& input,
    const std::vector<Mode3ProfileCandidate>& candidates);
#endif

} // namespace ovcm::repair
