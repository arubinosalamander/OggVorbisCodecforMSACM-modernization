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
    const std::filesystem::path input_path(argv[2]);
    const std::filesystem::path output_path(argv[3]);

    std::uint32_t maximum_distance = 10000U;
    bool maximum_distance_explicit = false;
    bool allow_neighbor = false;
    bool accept_table_prior = false;
    bool overwrite = false;
    std::string source_family = "rc3";
    std::optional<std::size_t> explicit_candidate;
    std::optional<std::filesystem::path> mode2_output_path;
    for (int i = 4; i < argc; ++i) {
        const auto option = ascii_string(std::basic_string<CharT>(argv[i]));
        if (option == "--allow-neighbor") {
            allow_neighbor = true;
            continue;
        }
        if (option == "--accept-table-prior") {
            accept_table_prior = true;
            continue;
        }
        if (option == "--overwrite") {
            overwrite = true;
            continue;
        }
        if (i + 1 >= argc)
            throw ovcm::repair::FormatError(option + " requires a value");
        const auto value = std::basic_string<CharT>(argv[++i]);
        if (option == "--max-delta") {
            maximum_distance = static_cast<std::uint32_t>(parse_decimal(
                value, "--max-delta", std::numeric_limits<std::uint32_t>::max()));
            maximum_distance_explicit = true;
        } else if (option == "--candidate") {
            explicit_candidate = static_cast<std::size_t>(parse_decimal(
                value, "--candidate", std::numeric_limits<std::size_t>::max()));
        } else if (option == "--mode2-output") {
            mode2_output_path = std::filesystem::path(value);
        } else if (option == "--source") {
            source_family = ascii_string(value);
            if (source_family != "rc3" && source_family != "upstream")
                throw ovcm::repair::FormatError("--source must be rc3 or upstream");
        } else {
            throw ovcm::repair::FormatError("unknown Mode 3 option: " + option);
        }
    }
    if (allow_neighbor && !explicit_candidate)
        throw ovcm::repair::FormatError("--allow-neighbor requires an explicit --candidate selection");
    if (source_family == "upstream" && !explicit_candidate)
        throw ovcm::repair::FormatError("upstream profiles require explicit --candidate selection");
    if (accept_table_prior && explicit_candidate)
        throw ovcm::repair::FormatError("--accept-table-prior cannot be combined with --candidate");

    ensure_distinct_cli_paths(input_path, output_path, overwrite);
    if (mode2_output_path.has_value()) {
        ensure_distinct_cli_paths(input_path, *mode2_output_path, overwrite);
        ensure_distinct_cli_paths(output_path, *mode2_output_path, overwrite);
    }
    const auto input = ovcm::repair::read_mode3_wave_file(input_path);
    const std::uint32_t requested_average =
        input.embedded_profile_average_bytes_per_second.value_or(
            input.average_bytes_per_second);
    if (requested_average == 0U && !maximum_distance_explicit)
        maximum_distance = std::numeric_limits<std::uint32_t>::max();

    ovcm::repair::Mode3ProfileCatalog catalog;
    if (source_family == "rc3") {
#if defined(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE)
        ovcm::repair::load_product_rc3_mode3_profiles(catalog);
#else
        throw ovcm::repair::FormatError(
            "RC3 is the default Mode 3 source but its table is not built; "
            "enable OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE or explicitly select --source upstream");
#endif
    } else {
        ovcm::repair::load_upstream_mode3_profiles(catalog);
    }
    auto candidates = catalog.find(input.sample_rate, input.channels,
                                   requested_average, maximum_distance);
    if (candidates.empty())
        throw ovcm::repair::FormatError(
            "no Mode 3 profile candidates match the selected table and metadata");

    const bool has_exact_candidate = std::any_of(candidates.begin(), candidates.end(),
        [](const ovcm::repair::Mode3ProfileCandidate& candidate) {
            return candidate.average_distance == 0U;
        });
    if (!has_exact_candidate && !allow_neighbor)
        throw ovcm::repair::FormatError(
            "only neighboring-rate profiles are available; automatic selection is disabled. "
            "Use --allow-neighbor with an explicit --candidate only if independently justified");

    const auto assessment = ovcm::repair::assess_mode3_candidates(input, candidates);
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const auto& candidate = candidates[i];
        const auto& result = assessment.candidates[i];
        std::cout << "candidate[" << i << "] avg="
                  << candidate.nearest_average_bytes_per_second
                  << " delta=" << candidate.average_distance
                  << " decode=" << (result.decode.success ? "ok" : "failed")
                  << " samples=" << result.decode.decoded_sample_count
                  << " granule=" << (result.decode.matches_terminal_granule ? "match" : "mismatch")
                  << " fact=" << (input.fact_sample_count.has_value() ? (result.decode.matches_fact_sample_count ? "match" : "mismatch") : "absent")
                  << " structurally-consistent=" << (result.structurally_consistent ? "yes" : "no")
                  << " source=" << source_family << '\n';
        if (!result.decode.error.empty())
            std::cout << "  decode-error=\"" << result.decode.error << "\"\n";
    }

    std::size_t selected = 0;
    if (explicit_candidate.has_value()) {
        selected = *explicit_candidate;
        if (selected >= candidates.size())
            throw ovcm::repair::FormatError("--candidate index is outside the candidate list");
        if (!assessment.candidates[selected].structurally_consistent)
            throw ovcm::repair::FormatError(
                "explicitly selected candidate failed structural consistency checks");
        if (candidates[selected].average_distance != 0U && !allow_neighbor)
            throw ovcm::repair::FormatError("neighboring-rate candidate requires --allow-neighbor");
        std::cout << "Using explicitly selected " << source_family << " candidate["
                  << selected << "]; exact profile identity is not proven.\n";
    } else {
        if (source_family != "rc3" ||
            assessment.structurally_consistent_indices.size() != 1U ||
            !has_exact_candidate ||
            candidates[assessment.structurally_consistent_indices.front()].average_distance != 0U)
            throw ovcm::repair::FormatError(
                "automatic selection is restricted to one exact-rate, structurally consistent RC3 candidate; "
                "select a candidate explicitly");
        if (!accept_table_prior)
            throw ovcm::repair::FormatError(
                "a sole exact-rate RC3 match is only a table-prior inference and may reflect damaged metadata; "
                "review the candidate evidence, then pass --accept-table-prior to confirm or use --candidate N");
        selected = assessment.structurally_consistent_indices.front();
        std::cout << "Using the sole exact-rate RC3 candidate by explicit table-prior confirmation; "
                     "exact profile identity is not proven.\n";
    }

    std::optional<ovcm::repair::Bytes> mode2_bytes;
    if (mode2_output_path.has_value())
        mode2_bytes = ovcm::repair::build_mode2_wave_from_mode3(input, candidates[selected]);
    ovcm::repair::write_profile_sidecar_file(output_path, candidates[selected].bundle, overwrite);
    std::cout << "Exported canonical three-header profile sidecar.\n";
    if (mode2_output_path.has_value()) {
        ovcm::repair::write_mode2_wave_file(*mode2_output_path, *mode2_bytes, overwrite);
        std::cout << "Wrote packet-preserving Mode 2 WAVE output.\n";
    }
#else
    (void)argc;
    (void)argv;
    throw ovcm::repair::FormatError(
        "Mode 3 candidate decoding is not configured; enable OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE");
#endif
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    const std::wstring usage =
        L"Usage: ovcm-repair mode1 <input.wav> <output.wav> [--profile-out FILE] [--overwrite]\n"
        L"       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N] [--profile-out FILE] [--overwrite]\n"
        L"       ovcm-repair mode3 <input.wav> <output.vorbis> [--source rc3|upstream] [--candidate N] [--accept-table-prior] [--allow-neighbor] [--max-delta N] [--mode2-output FILE] [--overwrite]\n";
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
        if (command == L"mode1") {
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
        } else if (command == L"mode3") {
            run_mode3(argc, argv);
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
        "       ovcm-repair mode3 <input.wav> <output.vorbis> [--source rc3|upstream] [--candidate N] [--accept-table-prior] [--allow-neighbor] [--max-delta N] [--mode2-output FILE] [--overwrite]\n";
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
        if (command == "mode1") {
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
        } else if (command == "mode3") {
            run_mode3(argc, argv);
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
