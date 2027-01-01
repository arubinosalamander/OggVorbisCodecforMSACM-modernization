#include "mode3_wave.hpp"
#include "mode2.hpp"

namespace ovcm::repair {
Bytes build_mode2_wave_from_mode3(const Mode3WaveInput& input,
                                  const Mode3ProfileCandidate& candidate) {
    if (candidate.sample_rate != input.sample_rate ||
        candidate.channels != input.channels)
        throw FormatError("selected Mode 3 profile is incompatible with input WAVE");
    const auto audio = validate_ogg_audio_pages(input.ogg_data);
    if (audio.serial != input.audio_serial ||
        audio.terminal_granule != input.terminal_granule)
        throw FormatError("Mode 3 audio stream changed after input validation");
    Mode2WaveSpec spec;
    spec.output_tag = input.tag == 0x6751U ? 0x6750U : 0x6770U;
    spec.channels = input.channels;
    spec.sample_rate = input.sample_rate;
    spec.average_bytes_per_second = candidate.nearest_average_bytes_per_second;
    spec.version_prefix = input.version_prefix;
    spec.profile_bundle = candidate.bundle;
    spec.ogg_data = input.ogg_data;
    spec.ancillary_chunks = input.ancillary_chunks;
    spec.add_fact_if_missing = input.fact_sample_count.has_value();
    return build_mode2_wave_common(spec);
}

} // namespace ovcm::repair
