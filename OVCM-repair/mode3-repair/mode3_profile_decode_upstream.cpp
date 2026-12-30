#include "mode3_profile_decode.hpp"

#include "decoder.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace ovcm::repair {

Mode3DecodeResult decode_mode3_candidate(
    const Mode3WaveInput& input, const Mode3ProfileCandidate& candidate) {
    Mode3DecodeResult result;
    try {
        if (candidate.sample_rate != input.sample_rate ||
            candidate.channels != input.channels)
            throw FormatError("candidate profile format does not match Mode 3 WAVE metadata");
        const auto headers = parse_vorbis_headers(candidate.bundle, false);
        if (headers.bundle != candidate.bundle || headers.has_audio_page ||
            headers.sample_rate != input.sample_rate || headers.channels != input.channels)
            throw FormatError("candidate does not contain a matching complete Vorbis header bundle");
        if (input.ogg_data.empty())
            throw FormatError("Mode 3 WAVE audio data is empty");

        vorbis_mf::Decoder decoder(input.sample_rate, input.channels, candidate.bundle);
        const std::size_t frame_bytes = static_cast<std::size_t>(input.channels) * 2U;
        for (std::size_t offset = 0; offset < input.ogg_data.size();) {
            const std::size_t count = std::min<std::size_t>(
                16384U, input.ogg_data.size() - offset);
            const auto pcm = decoder.push(input.ogg_data.data() + offset, count);
            if (pcm.size() % frame_bytes != 0U)
                throw FormatError("upstream decoder returned a partial PCM frame");
            const std::uint64_t frames = static_cast<std::uint64_t>(pcm.size() / frame_bytes);
            if (frames > std::numeric_limits<std::uint64_t>::max() -
                         result.decoded_sample_count)
                throw FormatError("decoded PCM sample count overflow");
            result.decoded_sample_count += frames;
            offset += count;
        }
        decoder.finish();
        if (result.decoded_sample_count == 0U)
            throw FormatError("candidate decoded no PCM samples");
        result.matches_terminal_granule =
            result.decoded_sample_count == input.terminal_granule;
        result.matches_fact_sample_count = input.fact_sample_count.has_value() &&
            result.decoded_sample_count == *input.fact_sample_count;
        result.success = true;
    } catch (const std::exception& error) {
        result.error = error.what();
    } catch (...) {
        result.error = "unknown upstream Vorbis decoder failure";
    }
    return result;
}

} // namespace ovcm::repair
