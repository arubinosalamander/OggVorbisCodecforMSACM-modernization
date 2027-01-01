#include "mode1_repair.hpp"
#include "repair_io.hpp"
#include <system_error>
namespace ovcm::repair { namespace {



void ensure_distinct_paths(const std::filesystem::path& in,const std::filesystem::path& out){std::error_code ec;auto a=std::filesystem::weakly_canonical(in,ec);if(ec)throw FormatError("cannot canonicalize input path");auto b=std::filesystem::weakly_canonical(out,ec);if(ec)throw FormatError("cannot canonicalize output path");if(a==b)throw FormatError("input and output paths must be different");}
void preflight_output_path(const std::filesystem::path& out){std::error_code ec;bool exists=std::filesystem::exists(out,ec);if(ec)throw FormatError("cannot inspect output destination");if(exists)throw FormatError("output already exists; overwriting is prohibited");}
} // namespace

void write_mode1_wave_file(const std::filesystem::path& output,
                           const Bytes& mode1_wave) {
    (void)parse_mode1_wave(mode1_wave);
    write_validated_file(output, mode1_wave, [](const Bytes& bytes) { (void)parse_mode1_wave(bytes); });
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
    if (profile_output.has_value()) {
        write_profile_and_validated_file(
            *profile_output, source.profile_bundle, output, output_bytes,
            &validate_mode2_wave);
    } else {
        write_mode2_wave_file(output, output_bytes);
    }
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
    if (profile_output.has_value()) {
        write_profile_and_validated_file(
            *profile_output, source.profile_bundle, output, output_bytes,
            &validate_mode2_wave);
    } else {
        write_mode2_wave_file(output, output_bytes);
    }
}
} // namespace ovcm::repair
