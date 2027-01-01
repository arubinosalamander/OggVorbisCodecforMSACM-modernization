#include "mode3_input_adapter.hpp"

#include "mode3/mode3_wave.hpp"
#include "mode2/mode2.hpp"

namespace ovcm::repair::mode_converter {

Mode2ProfileIdentification identify_mode3_wave_with_profile(
    const Bytes& mode3_wave, const Bytes& profile_bundle,
    const std::vector<profile::HeaderProfile>& catalog) {
    const Mode3WaveInput parsed = parse_mode3_wave(mode3_wave);
    Mode2ProfileIdentification result;
    result.input.format_tag = parsed.tag == 0x6751U ? 0x6750U : 0x6770U;
    result.input.channels = parsed.channels;
    result.input.sample_rate = parsed.sample_rate;
    result.input.average_bytes_per_second = parsed.average_bytes_per_second;
    result.input.version_prefix = parsed.version_prefix;
    result.input.ogg_audio_pages = parsed.ogg_data;
    result.input.ancillary_chunks = parsed.ancillary_chunks;
    result.input.fact_sample_count = parsed.fact_sample_count;

    if (!profile_bundle.empty()) {
        const VorbisHeaders sidecar_headers = parse_vorbis_headers(profile_bundle, false);
        if (sidecar_headers.bundle != profile_bundle ||
            !sidecar_headers.audio_pages.empty() ||
            !sidecar_headers.data_pages.empty() ||
            sidecar_headers.header_packets.size() != 3U ||
            sidecar_headers.sample_rate != parsed.sample_rate ||
            sidecar_headers.channels != parsed.channels)
            throw FormatError("sidecar is not a compatible canonical three-header profile");
        if (parsed.inband_profile_bundle) {
            const VorbisHeaders inband_headers =
                parse_vorbis_headers(*parsed.inband_profile_bundle, false);
            if (inband_headers.header_packets != sidecar_headers.header_packets)
                throw FormatError("Mode 3 in-band headers do not match the supplied profile sidecar");
        }
        result.input.profile_bundle = profile_bundle;
        result.matches = profile::identify_header_profile(profile_bundle, catalog);
        if (result.matches.empty())
            throw FormatError("sidecar profile does not match an enabled profile table");
    } else if (parsed.inband_profile_bundle) {
        result.input.profile_bundle = *parsed.inband_profile_bundle;
        result.matches = profile::identify_header_profile(
            *parsed.inband_profile_bundle, catalog);
    } else {
        // Legacy Mode 3 stores the profile selector in nAvgBytesPerSec.
        for (const auto& candidate : catalog) {
            if (candidate.sample_rate == parsed.sample_rate &&
                candidate.channels == parsed.channels &&
                candidate.average_bytes_per_second ==
                    parsed.average_bytes_per_second) {
                result.matches.push_back(profile::HeaderProfileMatch{
                    candidate.table_id, candidate.table_index,
                    candidate.sample_rate, candidate.channels,
                    candidate.average_bytes_per_second});
            }
        }
    }

    if (result.matches.empty())
        throw FormatError("Mode 3 profile could not be resolved from headers or legacy average-byte-rate selector");
    return result;
}

Bytes build_mode2_wave_from_mode3(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile) {
    validate_mode2_profile_selection(identified, selected_profile);
    (void)validate_ogg_audio_pages(identified.input.ogg_audio_pages);
    Mode2WaveSpec spec;
    spec.output_tag = identified.input.format_tag;
    spec.channels = identified.input.channels;
    spec.sample_rate = identified.input.sample_rate;
    spec.average_bytes_per_second = selected_profile.average_bytes_per_second;
    spec.version_prefix = identified.input.version_prefix;
    // Preserve the exact in-band header pages when present. The selected
    // catalog profile is used only when the Mode 3 WAVE has no in-band bundle.
    spec.profile_bundle = identified.input.profile_bundle.empty()
        ? selected_profile.bundle : identified.input.profile_bundle;
    spec.ogg_data = identified.input.ogg_audio_pages;
    spec.ancillary_chunks = identified.input.ancillary_chunks;
    spec.add_fact_if_missing = identified.input.fact_sample_count.has_value();
    return build_mode2_wave_common(spec);
}

} // namespace ovcm::repair::mode_converter