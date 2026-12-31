#include "mode1_repair.hpp"
#include "repair_io.hpp"
#include <system_error>
namespace ovcm::repair { namespace {
std::uint16_t u16(const Bytes& b,std::size_t p){if(p>b.size()||b.size()-p<2)throw FormatError("truncated WAVE 16-bit field");return static_cast<std::uint16_t>(static_cast<std::uint16_t>(b[p])|static_cast<std::uint16_t>(static_cast<std::uint16_t>(b[p+1])<<8U));}
std::uint32_t u32(const Bytes& b,std::size_t p){if(p>b.size()||b.size()-p<4)throw FormatError("truncated WAVE 32-bit field");return static_cast<std::uint32_t>(b[p])|(static_cast<std::uint32_t>(b[p+1])<<8U)|(static_cast<std::uint32_t>(b[p+2])<<16U)|(static_cast<std::uint32_t>(b[p+3])<<24U);}
std::vector<std::size_t> root_chunks(const RiffDocument& riff){std::vector<std::size_t> r;const auto none=static_cast<std::size_t>(-1);for(std::size_t i=0;i<riff.chunks.size();++i)if(riff.chunks[i].parent==none)r.push_back(i);return r;}
void ensure_distinct_paths(const std::filesystem::path& in,const std::filesystem::path& out){std::error_code ec;auto a=std::filesystem::weakly_canonical(in,ec);if(ec)throw FormatError("cannot canonicalize input path");auto b=std::filesystem::weakly_canonical(out,ec);if(ec)throw FormatError("cannot canonicalize output path");if(a==b)throw FormatError("input and output paths must be different");}
void preflight_output_path(const std::filesystem::path& out){std::error_code ec;bool exists=std::filesystem::exists(out,ec);if(ec)throw FormatError("cannot inspect output destination");if(exists)throw FormatError("output already exists; overwriting is prohibited");}
} // namespace
void validate_mode2_wave(const Bytes& bytes) {
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const auto indices = root_chunks(riff);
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
    const auto tag = u16(bytes, fp);
    const auto channels = u16(bytes, fp + 2);
    const auto rate = u32(bytes, fp + 4);
    const auto average = u32(bytes, fp + 8);
    const auto align = u16(bytes, fp + 12);
    const auto bits = u16(bytes, fp + 14);
    const auto cb = u16(bytes, fp + 16);
    if ((tag != 0x6750U && tag != 0x6770U) || channels == 0 || channels > 2 ||
        !is_supported_mode1_sample_rate(rate) || average == 0 || align != 1 || bits != 16 ||
        cb < 10U || (cb & 1U) != 0 || fmt.payload_size != 18U + cb)
        throw FormatError("invalid Mode 2 WAVEFORMATEX");
    if (u32(bytes, fp + 18) != 0x20020201U ||
        u32(bytes, fp + 22) != 0x20011231U)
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
    // The Mode 2 external profile may have a different Ogg serial from the
    // audio transport stream. Validate each independently; the data validator
    // also checks the legacy auxiliary padding stream when present.
    const auto stream = validate_ogg_audio_pages(audio);
    if (fact_indices.size() > 1U) throw FormatError("Mode 2 WAVE contains multiple fact chunks");
    if (!fact_indices.empty()) {
        const auto& fact = riff.chunks[fact_indices.front()];
        if (fact.payload_size != 4U ||
            stream.terminal_granule > std::numeric_limits<std::uint32_t>::max() ||
            u32(bytes, static_cast<std::size_t>(fact.payload_offset)) !=
                static_cast<std::uint32_t>(stream.terminal_granule))
            throw FormatError("Mode 2 fact sample count does not match Ogg EOS granule");
    }
}
void write_mode1_wave_file(const std::filesystem::path& output,
                           const Bytes& mode1_wave) {
    (void)parse_mode1_wave(mode1_wave);
    write_validated_file(output, mode1_wave, [](const Bytes& bytes) { (void)parse_mode1_wave(bytes); });
}
void write_mode2_wave_file(const std::filesystem::path& output,
                           const Bytes& mode2_wave) {
    validate_mode2_wave(mode2_wave);
    write_validated_file(output, mode2_wave, validate_mode2_wave);
}
void repair_mode1_wave_file(const std::filesystem::path& input,
                            const std::filesystem::path& output,
                            const std::optional<std::filesystem::path>& profile_output) {
    ensure_distinct_paths(input, output);
    preflight_output_path(output);
    if (profile_output.has_value()) {
        ensure_distinct_paths(input, *profile_output);
        ensure_distinct_paths(output, *profile_output);
        preflight_output_path(*profile_output);
    }
    const Bytes source_bytes = read_wave_file(input);
    const Mode1Wave source = parse_mode1_wave(source_bytes);
    const Bytes output_bytes = build_mode2_wave(source);
    validate_mode2_wave(output_bytes);
    write_mode2_wave_file(output, output_bytes);
    if (profile_output.has_value())
        write_profile_sidecar_file(*profile_output, source.profile_bundle);
}
void repair_mode1_avi_file(const std::filesystem::path& input,
                           const std::filesystem::path& output,
                           int stream_index,
                           const std::optional<std::filesystem::path>& profile_output) {
    ensure_distinct_paths(input, output);
    preflight_output_path(output);
    if (profile_output.has_value()) {
        ensure_distinct_paths(input, *profile_output);
        ensure_distinct_paths(output, *profile_output);
        preflight_output_path(*profile_output);
    }
    const Bytes source_bytes = read_wave_file(input);
    const Mode1Wave source = parse_mode1_avi(source_bytes, stream_index);
    const Bytes output_bytes = build_mode2_wave(source);
    validate_mode2_wave(output_bytes);
    write_mode2_wave_file(output, output_bytes);
    if (profile_output.has_value())
        write_profile_sidecar_file(*profile_output, source.profile_bundle);
}
} // namespace ovcm::repair
