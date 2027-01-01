#include "mode3_cli.hpp"
#include "mode3_io.hpp"
#include "mode3_profile_tables.hpp"
#include "mode3_candidate_assessment.hpp"
#include "repair_format.hpp"
#include "repair_io.hpp"
#include "profile/profile_bundle_set.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>
namespace ovcm::repair {
namespace {
template <typename CharT>
std::string ascii_string(const std::basic_string<CharT>& value) {
    std::string result;
    result.reserve(value.size());
    for (const CharT ch : value) {
        if (static_cast<unsigned long long>(ch) > 0x7fULL)
            throw ovcm::repair::FormatError("command-line option must use ASCII characters");
        result.push_back(static_cast<char>(ch));
    }
    return result;
}

template <typename CharT>
std::uint64_t parse_decimal(const std::basic_string<CharT>& value,
                            const char* option,
                            std::uint64_t maximum) {
    if (value.empty() || !std::all_of(value.begin(), value.end(), [](CharT ch) {
            return ch >= static_cast<CharT>('0') && ch <= static_cast<CharT>('9');
        }))
        throw ovcm::repair::FormatError(std::string(option) + " requires a non-negative decimal integer");
    std::size_t consumed = 0;
    const auto parsed = std::stoull(value, &consumed, 10);
    if (consumed != value.size() || parsed > maximum)
        throw ovcm::repair::FormatError(std::string(option) + " is outside the supported range");
    return static_cast<std::uint64_t>(parsed);
}

template <typename CharT>
int parse_stream_index(const std::basic_string<CharT>& value) {
    return static_cast<int>(parse_decimal(value, "--stream",
        static_cast<std::uint64_t>(std::numeric_limits<int>::max())));
}



template <typename CharT>
void run_mode3(int argc, CharT** argv) {
#if defined(OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
    std::optional<std::filesystem::path> audio_output, input_profile, profile_directory;
    std::uint32_t maximum_distance = 0U;
    bool maximum_distance_explicit = false, allow_neighbor = false;
    bool table_search = false;
    enum class TableSelection { Acm, V2, All };
    TableSelection table_selection = TableSelection::Acm;
    std::optional<std::size_t> explicit_candidate;

    for (int i = 5; i < argc; ++i) {
        const auto option = ascii_string(std::basic_string<CharT>(argv[i]));
        if (option == "-o" || option == "--input_profile" || option == "-ip" || option == "--output_profile" || option == "-op" ||
            option == "--max-delta" || option == "--candidate" || option == "--table") {
            if (++i >= argc) throw ovcm::repair::FormatError(option + " requires a value");
            const auto value = std::basic_string<CharT>(argv[i]);
            if (option == "-o") audio_output = std::filesystem::path(value);
            else if (option == "--input_profile" || option == "-ip") input_profile = std::filesystem::path(value);
            else if (option == "--output_profile" || option == "-op") profile_directory = std::filesystem::path(value);
            else if (option == "--max-delta") {
                maximum_distance = static_cast<std::uint32_t>(parse_decimal(
                    value, "--max-delta", std::numeric_limits<std::uint32_t>::max()));
                maximum_distance_explicit = true;
            } else if (option == "--candidate") {
                explicit_candidate = static_cast<std::size_t>(parse_decimal(
                    value, "--candidate", std::numeric_limits<std::size_t>::max()));
            } else {
                if (ascii_string(value) != "search")
                    throw ovcm::repair::FormatError("--table currently accepts only search");
                table_search = true;
                if (i + 1 < argc) {
                    const auto selector = ascii_string(std::basic_string<CharT>(argv[i + 1]));
                    if (selector == "ALL" || selector == "acm" || selector == "v1" || selector == "v2") {
                        ++i;
                        if (selector == "ALL") table_selection = TableSelection::All;
                        else if (selector == "v2") table_selection = TableSelection::V2;
                        else table_selection = TableSelection::Acm;
                    }
                }
            }
        } else if (option == "--allow-neighbor") allow_neighbor = true;
        else throw ovcm::repair::FormatError("unknown Mode 3 option: " + option);
    }
    if (input_profile && !audio_output)
        throw ovcm::repair::FormatError("--input_profile requires -o");
    if (input_profile && profile_directory)
        throw ovcm::repair::FormatError("--input_profile and --output_profile are mutually exclusive");
    if (table_search && audio_output)
        throw ovcm::repair::FormatError("--table search does not permit -o audio output");
    if (table_search && input_profile)
        throw ovcm::repair::FormatError("--table search cannot be combined with --input_profile");
    if (input_profile && (explicit_candidate || allow_neighbor || maximum_distance_explicit))
        throw ovcm::repair::FormatError("table-search options cannot be combined with --input_profile");
    if (allow_neighbor && !explicit_candidate)
        throw ovcm::repair::FormatError("--allow-neighbor requires --candidate");
    if (allow_neighbor && !maximum_distance_explicit)
        throw ovcm::repair::FormatError("--allow-neighbor requires --max-delta");
    if (explicit_candidate && maximum_distance_explicit && !allow_neighbor)
        throw ovcm::repair::FormatError("--max-delta with --candidate requires --allow-neighbor");

    const std::filesystem::path input_path(argv[4]);
    const auto input = ovcm::repair::read_mode3_wave_file(input_path);
    if (input.inband_profile_bundle &&
        (table_search || explicit_candidate || allow_neighbor || maximum_distance_explicit))
        throw ovcm::repair::FormatError(
            "table-selection options cannot be combined with an exact in-band Mode 3 profile");
    const auto check_destination = [&](const std::filesystem::path& output) {
        std::error_code ec;
        const auto in = std::filesystem::weakly_canonical(input_path, ec);
        if (ec) throw ovcm::repair::FormatError("cannot canonicalize input path");
        const auto out = std::filesystem::weakly_canonical(output, ec);
        if (ec) throw ovcm::repair::FormatError("cannot canonicalize output path");
        if (in == out) throw ovcm::repair::FormatError("input and output paths must differ");
        if (std::filesystem::exists(output, ec))
            throw ovcm::repair::FormatError("output already exists; choose a new destination");
        if (ec) throw ovcm::repair::FormatError("cannot inspect output path");
    };

    ovcm::repair::Mode3ProfileCandidate selected_candidate;
    const bool export_profile = !input_profile.has_value();
    if (input_profile) {
        const auto bytes = ovcm::repair::read_wave_file(*input_profile);
        const auto parsed = ovcm::repair::parse_vorbis_headers(bytes, false);
        if (parsed.bundle != bytes || parsed.has_audio_page || parsed.has_terminal_granule ||
            parsed.sample_rate != input.sample_rate || parsed.channels != input.channels)
            throw ovcm::repair::FormatError("--input_profile is malformed or incompatible with input WAVE");
        if (input.inband_profile_bundle) {
            const auto inband = ovcm::repair::parse_vorbis_headers(
                *input.inband_profile_bundle, false);
            if (inband.header_packets != parsed.header_packets)
                throw ovcm::repair::FormatError(
                    "--input_profile does not match the in-band Mode 3 header bundle");
        }
        selected_candidate.sample_rate = parsed.sample_rate;
        selected_candidate.channels = parsed.channels;
        selected_candidate.nearest_average_bytes_per_second =
            input.average_bytes_per_second;
        selected_candidate.bundle = parsed.bundle;
        const auto decoded = ovcm::repair::decode_mode3_candidate(input, selected_candidate);
        if (!decoded.success || !decoded.matches_terminal_granule)
            throw ovcm::repair::FormatError("--input_profile failed decode/granule validation: " + decoded.error);
    } else {
        const std::uint32_t requested_average =
            input.average_bytes_per_second;
        if (input.inband_profile_bundle) {
            selected_candidate.sample_rate = input.sample_rate;
            selected_candidate.channels = static_cast<std::uint8_t>(input.channels);
            selected_candidate.bundle = *input.inband_profile_bundle;
            selected_candidate.nearest_average_bytes_per_second = requested_average;
            const auto decoded = ovcm::repair::decode_mode3_candidate(input, selected_candidate);
            if (!decoded.success || !decoded.matches_terminal_granule)
                throw ovcm::repair::FormatError(
                    "in-band Mode 3 profile failed decode/granule validation: " + decoded.error);
        } else {
        const std::uint32_t distance_limit = maximum_distance_explicit
            ? maximum_distance : 0U;
        ovcm::repair::Mode3ProfileCatalog acm_catalog;
        ovcm::repair::Mode3ProfileCatalog v2_catalog;
        const bool use_acm = table_selection != TableSelection::V2;
        const bool use_v2 = table_selection != TableSelection::Acm;
        if (use_acm) {
#if defined(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE)
            ovcm::repair::load_product_rc3_mode3_profiles(acm_catalog);
#else
            throw ovcm::repair::FormatError("ACM/V1 table is not built; enable OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE");
#endif
        }
        if (use_v2) ovcm::repair::load_upstream_mode3_profiles(v2_catalog);

        std::vector<ovcm::repair::Mode3ProfileCandidate> candidates;
        std::vector<ovcm::repair::Bytes> candidate_bundles;
        bool candidate_index_found = false;
        const auto append_from_table = [&](const ovcm::repair::Mode3ProfileCatalog& catalog,
                                           ovcm::repair::Mode3ProfileFamily family) {
            const auto& records = catalog.records();
            if (explicit_candidate && *explicit_candidate >= records.size()) return;
            if (explicit_candidate) candidate_index_found = true;
            for (std::size_t index = 0; index < records.size(); ++index) {
                if (explicit_candidate && index != *explicit_candidate && !allow_neighbor) continue;
                const auto& record = records[index];
                if (record.sample_rate != input.sample_rate || record.channels != input.channels) {
                    if (explicit_candidate && index == *explicit_candidate)
                        throw ovcm::repair::FormatError("selected table candidate has incompatible sample rate or channel count");
                    continue;
                }
                const std::uint64_t distance = record.average_bytes_per_second > requested_average
                    ? static_cast<std::uint64_t>(record.average_bytes_per_second) - requested_average
                    : static_cast<std::uint64_t>(requested_average) - record.average_bytes_per_second;
                if (explicit_candidate && index == *explicit_candidate) {
                    if (allow_neighbor && distance > distance_limit)
                        throw ovcm::repair::FormatError("selected table candidate exceeds --max-delta");
                } else if (!explicit_candidate || allow_neighbor) {
                    if (distance > distance_limit) continue;
                }
                ovcm::repair::Mode3ProfileCandidate candidate;
                candidate.sample_rate = record.sample_rate;
                candidate.channels = record.channels;
                candidate.bundle = record.bundle;
                candidate.nearest_average_bytes_per_second = record.average_bytes_per_second;
                candidate.average_distance = distance;
                candidate.origins.push_back({family, record.average_bytes_per_second});
                const auto existing_index =
                    ovcm::repair::find_profile_bundle(candidate_bundles, candidate.bundle);
                if (!existing_index) {
                    candidate_bundles.push_back(candidate.bundle);
                    candidates.push_back(std::move(candidate));
                } else {
                    auto& existing = candidates[*existing_index];
                    if (distance < existing.average_distance) {
                        existing.average_distance = distance;
                        existing.nearest_average_bytes_per_second = record.average_bytes_per_second;
                    }
                    if (std::none_of(existing.origins.begin(), existing.origins.end(),
                            [&](const auto& origin) {
                                return origin.family == family &&
                                       origin.average_bytes_per_second == record.average_bytes_per_second;
                            }))
                        existing.origins.push_back({family, record.average_bytes_per_second});
                }
            }
        };
        if (use_acm) append_from_table(acm_catalog, ovcm::repair::Mode3ProfileFamily::ProductRc3);
        if (use_v2) append_from_table(v2_catalog, ovcm::repair::Mode3ProfileFamily::UpstreamLibvorbis);
        if (explicit_candidate && !candidate_index_found)
            throw ovcm::repair::FormatError("--candidate is outside the range of every selected table");
        if (candidates.empty())
            throw ovcm::repair::FormatError("no matching Mode 3 profile candidates");

        const auto assessment = ovcm::repair::assess_mode3_candidates(input, candidates);
        if (assessment.structurally_consistent_indices.size() != 1U)
            throw ovcm::repair::FormatError(
                assessment.structurally_consistent_indices.empty()
                    ? "no candidate passed decode/granule consistency"
                    : "multiple candidates passed decode/granule consistency; narrow the search with --candidate");
        selected_candidate = candidates[assessment.structurally_consistent_indices.front()];
        }
    }

    std::optional<std::filesystem::path> profile_output;
    if (export_profile) {
        const auto directory = profile_directory.value_or(input_path.has_parent_path() ? input_path.parent_path() : std::filesystem::path("."));
        if (!std::filesystem::is_directory(directory))
            throw ovcm::repair::FormatError("profile output directory does not exist");
        profile_output = directory / "output_profile.vorbis";
        check_destination(*profile_output);
    }
    if (audio_output) check_destination(*audio_output);
    if (profile_output && audio_output &&
        std::filesystem::weakly_canonical(*profile_output) ==
        std::filesystem::weakly_canonical(*audio_output))
        throw ovcm::repair::FormatError("profile and audio output paths must differ");

    std::optional<ovcm::repair::Bytes> mode2;
    if (audio_output) {
        mode2 = ovcm::repair::build_mode2_wave_from_mode3(input, selected_candidate);
        ovcm::repair::validate_mode2_wave(*mode2);
    }
    if (profile_output && audio_output) {
        ovcm::repair::write_profile_and_validated_file(
            *profile_output, selected_candidate.bundle, *audio_output, *mode2,
            &ovcm::repair::validate_mode2_wave);
    } else if (profile_output) {
        ovcm::repair::write_profile_sidecar_file(*profile_output, selected_candidate.bundle);
    } else if (audio_output) {
        ovcm::repair::write_mode2_wave_file(*audio_output, *mode2);
    }
    if (profile_output) std::cout << "Wrote profile bundle: " << profile_output->string() << '\n';
    if (audio_output) std::cout << "Wrote Mode 2 WAVE: " << audio_output->string() << '\n';
#else
    (void)argc; (void)argv;
    throw ovcm::repair::FormatError("Mode 3 candidate decoding is not configured");
#endif
}
}
void run_mode3_cli(int argc, char** argv) { run_mode3(argc, argv); }
#ifdef _WIN32
void run_mode3_cli(int argc, wchar_t** argv) { run_mode3(argc, argv); }
#endif
} // namespace ovcm::repair
