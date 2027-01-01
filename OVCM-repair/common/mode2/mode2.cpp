#include "mode2.hpp"
#include <algorithm>
#include <limits>
#include <optional>
namespace ovcm::repair {
namespace {
std::uint16_t read_u16(const Bytes& b,std::size_t p) { if(p>b.size()||b.size()-p<2) throw FormatError("truncated 16-bit field"); return static_cast<std::uint16_t>(b[p] | (static_cast<std::uint16_t>(b[p+1])<<8U)); }
std::uint32_t read_u32(const Bytes& b, std::size_t p) {
 if (p > b.size() || b.size()-p < 4) throw FormatError("truncated 32-bit field");
 return static_cast<std::uint32_t>(b[p]) | (static_cast<std::uint32_t>(b[p+1])<<8U) | (static_cast<std::uint32_t>(b[p+2])<<16U) | (static_cast<std::uint32_t>(b[p+3])<<24U);
}

void append_u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void append_four(Bytes& bytes, const char* value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value[i]));
}
bool equal4(const std::uint8_t* bytes, const char* value) {
    return bytes[0] == static_cast<std::uint8_t>(value[0]) &&
           bytes[1] == static_cast<std::uint8_t>(value[1]) &&
           bytes[2] == static_cast<std::uint8_t>(value[2]) &&
           bytes[3] == static_cast<std::uint8_t>(value[3]);
}
void append_riff_chunk(Bytes& output, const char* id, const Bytes& payload) {
    if (payload.size() > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 2 output chunk exceeds RIFF size limits");
    append_four(output, id);
    append_u32(output, static_cast<std::uint32_t>(payload.size()));
    output.insert(output.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0U) output.push_back(0);
}

}
bool is_supported_mode1_sample_rate(std::uint32_t sample_rate) noexcept {
    return sample_rate == 11025U || sample_rate == 22050U ||
           sample_rate == 44100U || sample_rate == 48000U;
}
void validate_mode2_wave(const Bytes& bytes) {
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const auto indices = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> fact_indices;
    for (const auto index : indices) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("Mode 2 WAVE contains multiple fmt chunks");
            fmt_index = index;
        } else if (chunk.id_string() == "data") data_indices.push_back(index);
        else if (chunk.id_string() == "fact") fact_indices.push_back(index);
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 2 WAVE is missing fmt or data");
    const auto& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size < 26U) throw FormatError("Mode 2 fmt chunk is too short");
    const auto fp = static_cast<std::size_t>(fmt.payload_offset);
    const auto tag = read_u16(bytes, fp);
    const auto channels = read_u16(bytes, fp + 2);
    const auto rate = read_u32(bytes, fp + 4);
    const auto average = read_u32(bytes, fp + 8);
    const auto align = read_u16(bytes, fp + 12);
    const auto bits = read_u16(bytes, fp + 14);
    const auto cb = read_u16(bytes, fp + 16);
    if ((tag != 0x6750U && tag != 0x6770U) || channels == 0 || channels > 2 ||
        !is_supported_mode1_sample_rate(rate) || average == 0 || align != 1 || bits != 16 ||
        cb < 10U || (cb & 1U) != 0 || fmt.payload_size != 18U + cb)
        throw FormatError("invalid Mode 2 WAVEFORMATEX");
    if (read_u32(bytes, fp + 18) != 0x20020201U ||
        read_u32(bytes, fp + 22) != 0x20011231U)
        throw FormatError("unsupported Mode 2 WAVEFORMATEX version prefix");

    const auto extra_begin = fp + 26U;
    const auto extra_end = fp + 18U + cb;
    Bytes stored_profile(bytes.begin() + static_cast<std::ptrdiff_t>(extra_begin),
                         bytes.begin() + static_cast<std::ptrdiff_t>(extra_end));
    Bytes profile;
    try {
        const auto parsed = parse_vorbis_headers(stored_profile, false);
        profile = parsed.bundle;
        if (profile.size() != stored_profile.size())
            throw FormatError("trailing bytes in Mode 2 profile extension");
    } catch (const FormatError&) {
        if (stored_profile.empty() || stored_profile.back() != 0)
            throw;
        stored_profile.pop_back();
        const auto parsed = parse_vorbis_headers(stored_profile, false);
        profile = parsed.bundle;
        if (profile.size() != stored_profile.size())
            throw FormatError("trailing bytes in Mode 2 profile extension");
    }

    Bytes audio;
    for (const auto index : data_indices) {
        const auto& data = riff.chunks[index];
        const auto begin = static_cast<std::size_t>(data.payload_offset);
        const auto end = static_cast<std::size_t>(data.payload_offset + data.payload_size);
        audio.insert(audio.end(), bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                     bytes.begin() + static_cast<std::ptrdiff_t>(end));
    }
    const auto profile_headers = parse_vorbis_headers(profile, false);
    if (profile_headers.bundle != profile || profile_headers.has_audio_page ||
        profile_headers.has_terminal_granule ||
        profile_headers.sample_rate != rate || profile_headers.channels != channels)
        throw FormatError("Mode 2 external profile does not match WAVE format metadata");
    // Historical vorbis.acm keeps the three Vorbis header pages in-band in
    // Mode 2/2+ data as well as duplicating them in WAVEFORMATEX extra data.
    // Repair-normalized files omit those pages. Accept both layouts, but when
    // in-band headers exist they must identify the exact external profile.
    Bytes audio_without_headers = audio;
    const auto inband_headers = parse_leading_vorbis_headers_if_present(audio);
    if (inband_headers) {
        if (inband_headers->sample_rate != rate ||
            inband_headers->channels != channels ||
            inband_headers->header_packets != profile_headers.header_packets)
            throw FormatError("Mode 2 in-band Vorbis headers do not match the WAVE profile");
        if (inband_headers->bundle.size() > audio_without_headers.size())
            throw FormatError("Mode 2 in-band header bundle exceeds data chunk");
        audio_without_headers.erase(
            audio_without_headers.begin(),
            audio_without_headers.begin() +
                static_cast<std::ptrdiff_t>(inband_headers->bundle.size()));
    }
    // The external profile may use a different Ogg serial from the audio
    // transport stream. Validate the normalized audio pages independently.
    const auto stream = validate_ogg_audio_pages(audio_without_headers, 0xffffffffU, true);
    if (fact_indices.size() > 1U)
        throw FormatError("Mode 2 WAVE contains multiple fact chunks");
    if (tag == 0x6770U && fact_indices.size() != 1U)
        throw FormatError("Mode 2+ WAVE must contain exactly one fact chunk");
    if (!fact_indices.empty()) {
        const auto& fact = riff.chunks[fact_indices.front()];
        if (fact.payload_size != 4U)
            throw FormatError("Mode 2 fact chunk must contain one 32-bit sample count");
        // Mode 2+ (0x6770) preserves the legacy fact value as advisory
        // metadata; historical files may not match the Ogg EOS granule.
        // Keep the stricter equality check for base Mode 2 (0x6750).
        if (tag == 0x6750U &&
            (stream.terminal_granule > std::numeric_limits<std::uint32_t>::max() ||
             read_u32(bytes, static_cast<std::size_t>(fact.payload_offset)) !=
                 static_cast<std::uint32_t>(stream.terminal_granule)))
            throw FormatError("Mode 2 fact sample count does not match Ogg EOS granule");
    }
}

Bytes build_mode2_wave_common(const Mode2WaveSpec& spec) {
    if ((spec.output_tag != 0x6750U && spec.output_tag != 0x6770U) ||
        spec.channels == 0U || spec.channels > 2U ||
        !is_supported_mode1_sample_rate(spec.sample_rate) ||
        spec.average_bytes_per_second == 0U || spec.block_align != 1U ||
        spec.bits_per_sample != 16U || spec.version_prefix.size() != 8U ||
        read_u32(spec.version_prefix, 0U) != 0x20020201U ||
        read_u32(spec.version_prefix, 4U) != 0x20011231U ||
        spec.profile_bundle.empty() || spec.profile_bundle.size() > 65527U ||
        spec.ogg_data.empty())
        throw FormatError("Mode 2 WAVE construction metadata is invalid");

    const auto profile = parse_vorbis_headers(spec.profile_bundle, false);
    if (profile.bundle != spec.profile_bundle || profile.has_audio_page ||
        profile.has_terminal_granule || profile.sample_rate != spec.sample_rate ||
        profile.channels != spec.channels)
        throw FormatError("Mode 2 profile bundle does not match output format");

    const auto audio = validate_ogg_audio_pages(spec.ogg_data, 0xffffffffU, true);
    Bytes extra = spec.version_prefix;
    extra.insert(extra.end(), spec.profile_bundle.begin(), spec.profile_bundle.end());
    if ((extra.size() & 1U) != 0U) extra.push_back(0);
    if (extra.size() > std::numeric_limits<std::uint16_t>::max())
        throw FormatError("Mode 2 WAVEFORMATEX extension exceeds 16-bit cbSize");

    Bytes fmt;
    append_u16(fmt, spec.output_tag);
    append_u16(fmt, spec.channels);
    append_u32(fmt, spec.sample_rate);
    append_u32(fmt, spec.average_bytes_per_second);
    append_u16(fmt, spec.block_align);
    append_u16(fmt, spec.bits_per_sample);
    append_u16(fmt, static_cast<std::uint16_t>(extra.size()));
    fmt.insert(fmt.end(), extra.begin(), extra.end());

    Bytes output;
    append_four(output, "RIFF");
    append_u32(output, 0U);
    append_four(output, "WAVE");
    append_riff_chunk(output, "fmt ", fmt);

    bool fact_written = false;
    for (const auto& raw : spec.ancillary_chunks) {
        if (raw.size() >= 12U && equal4(raw.data(), "fact") && read_u32(raw, 4U) == 4U) {
            if (audio.terminal_granule <= std::numeric_limits<std::uint32_t>::max()) {
                Bytes normalized = raw;
                const auto count = static_cast<std::uint32_t>(audio.terminal_granule);
                for (unsigned i = 0; i < 4U; ++i)
                    normalized[8U + i] = static_cast<std::uint8_t>(count >> (8U * i));
                output.insert(output.end(), normalized.begin(), normalized.end());
                fact_written = true;
            }
            continue;
        }
        output.insert(output.end(), raw.begin(), raw.end());
    }
    if ((spec.output_tag == 0x6770U || spec.add_fact_if_missing) &&
        !fact_written &&
        audio.terminal_granule <= std::numeric_limits<std::uint32_t>::max()) {
        Bytes fact;
        append_u32(fact, static_cast<std::uint32_t>(audio.terminal_granule));
        append_riff_chunk(output, "fact", fact);
    }
    append_riff_chunk(output, "data", spec.ogg_data);
    if (output.size() < 8U ||
        output.size() - 8U > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 2 output exceeds RIFF size limits");
    const auto riff_size = static_cast<std::uint32_t>(output.size() - 8U);
    for (unsigned i = 0; i < 4U; ++i)
        output[4U + i] = static_cast<std::uint8_t>(riff_size >> (8U * i));
    validate_mode2_wave(output);
    return output;
}

} // namespace ovcm::repair
