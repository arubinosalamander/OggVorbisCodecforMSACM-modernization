#include "repair_io.hpp"
#include "repair_format.hpp"
#include "mode3_profile_tables.hpp"
#include "mode3_candidate_assessment.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <system_error>
#include <utility>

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

void ensure_distinct_cli_paths(const std::filesystem::path& input,
                               const std::filesystem::path& output,
                               bool overwrite = false) {
    std::error_code ec;
    const auto canonical_input = std::filesystem::weakly_canonical(input, ec);
    if (ec) throw ovcm::repair::FormatError("cannot canonicalize input path");
    const auto canonical_output = std::filesystem::weakly_canonical(output, ec);
    if (ec) throw ovcm::repair::FormatError("cannot canonicalize output path");
    if (canonical_input == canonical_output)
        throw ovcm::repair::FormatError("input and output paths must be different");
    if (!overwrite && std::filesystem::exists(output, ec) && !ec)
        throw ovcm::repair::FormatError("output already exists; pass --overwrite to replace it");
    if (std::filesystem::exists(output, ec) && !ec &&
        std::filesystem::equivalent(input, output, ec) && !ec)
        throw ovcm::repair::FormatError("input and output refer to the same file");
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
        if (option == "-o" || option == "--input_profile" || option == "--output_profile" ||
            option == "--max-delta" || option == "--candidate" || option == "--table") {
            if (++i >= argc) throw ovcm::repair::FormatError(option + " requires a value");
            const auto value = std::basic_string<CharT>(argv[i]);
            if (option == "-o") audio_output = std::filesystem::path(value);
            else if (option == "--input_profile") input_profile = std::filesystem::path(value);
            else if (option == "--output_profile") profile_directory = std::filesystem::path(value);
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
    const auto check_destination = [&](const std::filesystem::path& output) {
        std::error_code ec;
        const auto in = std::filesystem::weakly_canonical(input_path, ec);
        if (ec) throw ovcm::repair::FormatError("cannot canonicalize input path");
        const auto out = std::filesystem::weakly_canonical(output, ec);
        if (ec) throw ovcm::repair::FormatError("cannot canonicalize output path");
        if (in == out) throw ovcm::repair::FormatError("input and output paths must differ");
        if (std::filesystem::exists(output, ec))
            throw ovcm::repair::FormatError("output already exists; overwrite is never permitted");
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
        selected_candidate.sample_rate = parsed.sample_rate;
        selected_candidate.channels = parsed.channels;
        selected_candidate.bundle = parsed.bundle;
        const auto decoded = ovcm::repair::decode_mode3_candidate(input, selected_candidate);
        if (!decoded.success || !decoded.matches_terminal_granule)
            throw ovcm::repair::FormatError("--input_profile failed decode/granule validation: " + decoded.error);
    } else {
        const std::uint32_t requested_average =
            input.embedded_profile_average_bytes_per_second.value_or(input.average_bytes_per_second);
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
                auto existing = std::find_if(candidates.begin(), candidates.end(),
                    [&](const auto& item) { return item.bundle == candidate.bundle; });
                if (existing == candidates.end()) {
                    candidates.push_back(std::move(candidate));
                } else {
                    if (distance < existing->average_distance) {
                        existing->average_distance = distance;
                        existing->nearest_average_bytes_per_second = record.average_bytes_per_second;
                    }
                    if (std::none_of(existing->origins.begin(), existing->origins.end(),
                            [&](const auto& origin) {
                                return origin.family == family &&
                                       origin.average_bytes_per_second == record.average_bytes_per_second;
                            }))
                        existing->origins.push_back({family, record.average_bytes_per_second});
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
    if (profile_output)
        ovcm::repair::write_profile_sidecar_file(*profile_output, selected_candidate.bundle, false);
    if (audio_output)
        ovcm::repair::write_mode2_wave_file(*audio_output, *mode2, false);
    if (profile_output) std::cout << "Wrote profile bundle: " << profile_output->string() << '\n';
    if (audio_output) std::cout << "Wrote Mode 2 WAVE: " << audio_output->string() << '\n';
#else
    (void)argc; (void)argv;
    throw ovcm::repair::FormatError("Mode 3 candidate decoding is not configured");
#endif
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    const std::wstring usage =
        L"Usage: ovcm-repair mode1 <input.wav> <output.wav> [--profile-out FILE] [--overwrite]\n"
        L"       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N] [--profile-out FILE] [--overwrite]\n"
        L"       ovcm-repair -m mode3 -i <input.wav> [-o output.wav] [--input_profile FILE | --output_profile DIRECTORY] [--table search [ALL|acm|v1|v2]] [--candidate N] [--allow-neighbor] [--max-delta N]\n";
    if (argc == 2 && (std::wstring(argv[1]) == L"--help" || std::wstring(argv[1]) == L"-h")) {
        std::wcout << usage;
        return 0;
    }
    if (argc < 4) {
        std::wcerr << usage;
        return 2;
    }
    try {
        const std::wstring command(argv[1]);
        if (command == L"-m") {
            if (argc < 5 || std::wstring(argv[2]) != L"mode3" || std::wstring(argv[3]) != L"-i")
                throw ovcm::repair::FormatError("expected -m mode3 -i INPUT [ -o OUTPUT ] [OPTIONS]");
            run_mode3(argc, argv);
        } else if (command == L"mode1") {
            std::optional<std::filesystem::path> profile_output;
            bool overwrite = false;
            for (int i = 4; i < argc; ++i) {
                const std::wstring option(argv[i]);
                if (option == L"--overwrite") overwrite = true;
                else if (option == L"--profile-out" && i + 1 < argc)
                    profile_output = std::filesystem::path(argv[++i]);
                else throw ovcm::repair::FormatError("unknown or incomplete Mode 1 option");
            }
            ovcm::repair::repair_mode1_wave_file(argv[2], argv[3], profile_output, overwrite);
            std::wcout << L"Mode 1 input repaired to Mode 2 WAVE.\n";
        } else if (command == L"mode1-avi") {
            int stream = -1;
            bool overwrite = false;
            std::optional<std::filesystem::path> profile_output;
            for (int i = 4; i < argc; ++i) {
                const std::wstring option(argv[i]);
                if (option == L"--overwrite") overwrite = true;
                else if (i + 1 < argc && option == L"--stream")
                    stream = parse_stream_index(std::wstring(argv[++i]));
                else if (i + 1 < argc && option == L"--profile-out")
                    profile_output = std::filesystem::path(argv[++i]);
                else throw ovcm::repair::FormatError("unknown or incomplete AVI option");
            }
            ovcm::repair::repair_mode1_avi_file(argv[2], argv[3], stream, profile_output, overwrite);
            std::wcout << L"Mode 1 AVI repaired to Mode 2 WAVE.\n";
        } else {
            std::wcerr << usage;
            return 2;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#else
int main(int argc, char** argv) {
    const std::string usage =
        "Usage: ovcm-repair mode1 <input.wav> <output.wav> [--profile-out FILE] [--overwrite]\n"
        "       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N] [--profile-out FILE] [--overwrite]\n"
        "       ovcm-repair -m mode3 -i <input.wav> [-o output.wav] [--input_profile FILE | --output_profile DIRECTORY] [--table search [ALL|acm|v1|v2]] [--candidate N] [--allow-neighbor] [--max-delta N]\\n";
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << usage;
        return 0;
    }
    if (argc < 4) {
        std::cerr << usage;
        return 2;
    }
    try {
        const std::string command(argv[1]);
        if (command == "-m") {
            if (argc < 5 || std::string(argv[2]) != "mode3" || std::string(argv[3]) != "-i")
                throw ovcm::repair::FormatError("expected -m mode3 -i INPUT [ -o OUTPUT ] [OPTIONS]");
            run_mode3(argc, argv);
        } else if (command == "mode1") {
            std::optional<std::filesystem::path> profile_output;
            bool overwrite = false;
            for (int i = 4; i < argc; ++i) {
                const std::string option(argv[i]);
                if (option == "--overwrite") overwrite = true;
                else if (option == "--profile-out" && i + 1 < argc)
                    profile_output = std::filesystem::path(argv[++i]);
                else throw ovcm::repair::FormatError("unknown or incomplete Mode 1 option");
            }
            ovcm::repair::repair_mode1_wave_file(argv[2], argv[3], profile_output, overwrite);
            std::cout << "Mode 1 input repaired to Mode 2 WAVE.\n";
        } else if (command == "mode1-avi") {
            int stream = -1;
            bool overwrite = false;
            std::optional<std::filesystem::path> profile_output;
            for (int i = 4; i < argc; ++i) {
                const std::string option(argv[i]);
                if (option == "--overwrite") overwrite = true;
                else if (i + 1 < argc && option == "--stream")
                    stream = parse_stream_index(std::string(argv[++i]));
                else if (i + 1 < argc && option == "--profile-out")
                    profile_output = std::filesystem::path(argv[++i]);
                else throw ovcm::repair::FormatError("unknown or incomplete AVI option");
            }
            ovcm::repair::repair_mode1_avi_file(argv[2], argv[3], stream, profile_output, overwrite);
            std::cout << "Mode 1 AVI repaired to Mode 2 WAVE.\n";
        } else {
            std::cerr << usage;
            return 2;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#endif
