#include "mode1_input_adapter.hpp"

#include "mode1/mode1_wave.hpp"

namespace ovcm::repair::mode_converter {

Mode1WaveExtraction extract_mode1_wave(const Bytes& mode1_wave) {
    const Mode1Wave source = parse_mode1_wave(mode1_wave);
    Mode1WaveExtraction result;
    result.format_tag = source.tag;
    result.channels = source.channels;
    result.sample_rate = source.sample_rate;
    result.average_bytes_per_second = source.average_bytes_per_second;
    result.block_align = source.block_align;
    result.bits_per_sample = source.bits_per_sample;
    result.version_prefix = source.version_prefix;
    result.profile_bundle = source.profile_bundle;
    result.ogg_data = source.data_pages.empty()
        ? source.audio_pages : source.data_pages;
    result.ancillary_chunks = source.ancillary_chunks;
    return result;
}

Bytes build_mode2_wave_from_mode1(const Mode1WaveExtraction& input) {
    Mode1Wave source;
    source.tag = input.format_tag;
    source.channels = input.channels;
    source.sample_rate = input.sample_rate;
    source.average_bytes_per_second = input.average_bytes_per_second;
    source.block_align = input.block_align;
    source.bits_per_sample = input.bits_per_sample;
    source.version_prefix = input.version_prefix;
    source.profile_bundle = input.profile_bundle;
    source.data_pages = input.ogg_data;
    source.ancillary_chunks = input.ancillary_chunks;
    return build_mode2_wave(source);
}

Mode2ProfileIdentification identify_mode1_wave(
    const Bytes& mode1_wave,
    const std::vector<profile::HeaderProfile>& catalog) {
    const Mode1WaveExtraction extracted = extract_mode1_wave(mode1_wave);
    Mode2ProfileIdentification result;
    result.input.format_tag = extracted.format_tag == 0x674fU ? 0x6750U : 0x6770U;
    result.input.channels = extracted.channels;
    result.input.sample_rate = extracted.sample_rate;
    result.input.average_bytes_per_second = extracted.average_bytes_per_second;
    result.input.version_prefix = extracted.version_prefix;
    result.input.profile_bundle = extracted.profile_bundle;
    result.input.ogg_audio_pages = extracted.ogg_data;
    result.input.ancillary_chunks = extracted.ancillary_chunks;
    result.matches = profile::identify_header_profile(extracted.profile_bundle, catalog);
    if (result.matches.empty())
        throw FormatError("Mode 1 in-band header bundle does not match an enabled profile table");
    return result;
}

} // namespace ovcm::repair::mode_converter
