#include "mode3_candidate_assessment.hpp"
#include "mode3_profile_tables.hpp"
#include "mode3_wave.hpp"

#include <algorithm>
#include <chrono>
#include <vector>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

using namespace ovcm::repair;

namespace {
Bytes read_fixture(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot open real Mode 3 WAVE fixture");
    Bytes bytes(std::istreambuf_iterator<char>(file), {});
    file.close();
    return bytes;
}

void verify_mode2_embedded_profile_decodes(const Bytes& wave,
                                            const Mode3WaveInput& original,
                                            const Mode3ProfileCandidate& candidate) {
    validate_mode2_wave(wave);
    const auto riff = RiffDocument::parse(wave, "WAVE");
    const RiffChunk* fmt = nullptr;
    const RiffChunk* data = nullptr;
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt != nullptr) throw std::runtime_error("Mode 2 output has duplicate fmt chunks");
            fmt = &chunk;
        } else if (chunk.id_string() == "data") {
            if (data != nullptr) throw std::runtime_error("Mode 2 output has duplicate data chunks");
            data = &chunk;
        }
    }
    if (fmt == nullptr || data == nullptr || fmt->payload_size < 26U)
        throw std::runtime_error("Mode 2 output is missing fmt/data or its profile extension");
    const auto read_u16 = [&](std::size_t offset) {
        if (offset > wave.size() || wave.size() - offset < 2U)
            throw std::runtime_error("truncated Mode 2 WAVEFORMATEX field");
        return static_cast<std::uint16_t>(wave[offset]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(wave[offset + 1U]) << 8U);
    };
    const auto read_u32 = [&](std::size_t offset) {
        if (offset > wave.size() || wave.size() - offset < 4U)
            throw std::runtime_error("truncated Mode 2 WAVEFORMATEX field");
        return static_cast<std::uint32_t>(wave[offset]) |
            (static_cast<std::uint32_t>(wave[offset + 1U]) << 8U) |
            (static_cast<std::uint32_t>(wave[offset + 2U]) << 16U) |
            (static_cast<std::uint32_t>(wave[offset + 3U]) << 24U);
    };
    const auto fmt_offset = static_cast<std::size_t>(fmt->payload_offset);
    const auto tag = read_u16(fmt_offset);
    const auto channels = read_u16(fmt_offset + 2U);
    const auto sample_rate = read_u32(fmt_offset + 4U);
    const auto average = read_u32(fmt_offset + 8U);
    const auto extra_size = read_u16(fmt_offset + 16U);
    if ((tag != 0x6750U && tag != 0x6770U) ||
        channels != original.channels || sample_rate != original.sample_rate ||
        extra_size < 8U + candidate.bundle.size() ||
        fmt->payload_size != 18U + extra_size)
        throw std::runtime_error("Mode 2 output WAVEFORMATEX metadata is inconsistent");
    const auto extra_offset = fmt_offset + 18U;
    if (!std::equal(original.version_prefix.begin(), original.version_prefix.end(),
                    wave.begin() + static_cast<std::ptrdiff_t>(extra_offset)) ||
        !std::equal(candidate.bundle.begin(), candidate.bundle.end(),
                    wave.begin() + static_cast<std::ptrdiff_t>(extra_offset + 8U)))
        throw std::runtime_error("Mode 2 output does not embed the selected profile bundle");
    if (extra_size > 8U + candidate.bundle.size() &&
        (extra_size != 9U + candidate.bundle.size() ||
         wave[extra_offset + 8U + candidate.bundle.size()] != 0U))
        throw std::runtime_error("Mode 2 output has unexpected profile-extension padding");

    const auto data_offset = static_cast<std::size_t>(data->payload_offset);
    const auto data_size = static_cast<std::size_t>(data->payload_size);
    Bytes ogg_data(wave.begin() + static_cast<std::ptrdiff_t>(data_offset),
                   wave.begin() + static_cast<std::ptrdiff_t>(data_offset + data_size));
    Mode3WaveInput mode2_input = original;
    mode2_input.tag = tag;
    mode2_input.average_bytes_per_second = average;
    mode2_input.ogg_data = std::move(ogg_data);
    // Retain the validated primary-stream granule from the original parser.
    // Mode 2 data may also contain the legacy auxiliary padding stream, which
    // parse_vorbis_headers intentionally does not accept as a single bundle.
    mode2_input.fact_sample_count.reset();
    const auto decoded = decode_mode3_candidate(mode2_input, candidate);
    if (!decoded.success || !decoded.matches_terminal_granule)
        throw std::runtime_error("embedded Mode 2 profile failed full decode/granule validation: " +
                                 decoded.error);
}

#ifdef _WIN32
std::wstring quote_windows_argument(const std::wstring& value) {
    std::wstring result(1, L'"');
    std::size_t backslashes = 0;
    for (const wchar_t ch : value) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            result.append(backslashes * 2U + 1U, L'\\');
            result.push_back(L'"');
            backslashes = 0;
        } else {
            result.append(backslashes, L'\\');
            backslashes = 0;
            result.push_back(ch);
        }
    }
    result.append(backslashes * 2U, L'\\');
    result.push_back(L'"');
    return result;
}
bool run_mode3_cli(const std::filesystem::path& input,
                   const std::filesystem::path& mode2,
                   const std::optional<std::size_t>& candidate,
                   const std::optional<std::filesystem::path>& sidecar = std::nullopt,
                   bool v2_out_of_range = false,
                   bool force_search = false) {
    std::filesystem::path executable(OVCM_REPAIR_CLI_PATH);
    executable.make_preferred();
    std::vector<std::wstring> arguments{
        executable.wstring(), L"-m", L"mode3", L"-i", input.wstring()};
    if (force_search || !sidecar.has_value()) {
        arguments.push_back(L"--table");
        arguments.push_back(L"search");
        arguments.push_back(L"acm");
    }
    arguments.push_back(L"--output_profile");
    arguments.push_back(mode2.parent_path().wstring());
    if (sidecar.has_value()) {
        arguments.push_back(L"-o");
        arguments.push_back(mode2.wstring());
    }
    if (candidate.has_value()) {
        arguments.insert(arguments.begin() + 5, L"--candidate");
        arguments.insert(arguments.begin() + 6, std::to_wstring(*candidate));
    }
    if (v2_out_of_range) {
        arguments[7] = L"v2";
        arguments.push_back(L"--candidate");
        arguments.push_back(L"3000");
    }
    std::wstring command_line;
    for (const auto& argument : arguments) {
        if (!command_line.empty()) command_line.push_back(L' ');
        command_line += quote_windows_argument(argument);
    }
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr,
                        FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
        return false;
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit_code = 1;
    const BOOL read_exit = GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return read_exit != FALSE && exit_code == 0;
}
#else
bool run_mode3_cli(const std::filesystem::path& input,
                   const std::filesystem::path& mode2,
                   const std::optional<std::size_t>& candidate,
                   const std::optional<std::filesystem::path>& sidecar = std::nullopt,
                   bool v2_out_of_range = false,
                   bool force_search = false) {
    const std::filesystem::path executable(OVCM_REPAIR_CLI_PATH);
    std::vector<std::string> arguments{
        executable.string(), "-m", "mode3", "-i", input.string()};
    if (force_search || !sidecar.has_value()) {
        arguments.push_back("--table");
        arguments.push_back("search");
        arguments.push_back("acm");
    }
    arguments.push_back("--output_profile");
    arguments.push_back(mode2.parent_path().string());
    if (sidecar.has_value()) {
        arguments.push_back("-o");
        arguments.push_back(mode2.string());
    }
    if (candidate.has_value()) {
        arguments.insert(arguments.begin() + 5, "--candidate");
        arguments.insert(arguments.begin() + 6, std::to_string(*candidate));
    }
    if (v2_out_of_range) {
        arguments[7] = "v2";
        arguments.push_back("--candidate");
        arguments.push_back("3000");
    }
    std::vector<char*> argv;
    argv.reserve(arguments.size() + 1U);
    for (auto& argument : arguments) argv.push_back(argument.data());
    argv.push_back(nullptr);
    pid_t process = 0;
    if (posix_spawn(&process, executable.c_str(), nullptr, nullptr, argv.data(), environ) != 0)
        return false;
    int status = 0;
    if (waitpid(process, &status, 0) < 0) return false;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
#endif

void verify_fixture(const std::filesystem::path& path,
                    const Mode3ProfileCatalog& catalog) {
    const Bytes source = read_fixture(path);
    const auto input = parse_mode3_wave(source);
    const std::uint32_t requested_average =
        input.embedded_profile_average_bytes_per_second.value_or(
            input.average_bytes_per_second);
    const std::uint32_t maximum_distance = requested_average == 0U
        ? std::numeric_limits<std::uint32_t>::max() : 10000U;

    auto candidates = catalog.find(input.sample_rate, input.channels,
                                   requested_average, maximum_distance);
    if (candidates.empty())
        throw std::runtime_error(path.filename().string() + ": no profile candidates");
    auto assessment = assess_mode3_candidates(input, candidates);
    if (assessment.structurally_consistent_indices.size() != 1U ||
        candidates[assessment.structurally_consistent_indices.front()].average_distance != 0U)
        throw std::runtime_error(path.filename().string() +
            ": RC3 fixture candidate is not uniquely exact-rate and structurally consistent");
    const auto selected = assessment.structurally_consistent_indices.front();
    const auto& candidate = candidates[selected];
    if (!assessment.candidates[selected].decode.success ||
        !assessment.candidates[selected].decode.matches_terminal_granule)
        throw std::runtime_error(path.filename().string() + ": selected profile lacks full decode evidence");

    const Bytes mode2 = build_mode2_wave_from_mode3(input, candidate);
    validate_mode2_wave(mode2);
    verify_mode2_embedded_profile_decodes(mode2, input, candidate);
    const auto riff = RiffDocument::parse(mode2, "WAVE");
    bool audio_preserved = false;
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "data" &&
            chunk.payload_size == input.ogg_data.size() &&
            std::equal(input.ogg_data.begin(), input.ogg_data.end(),
                mode2.begin() + static_cast<std::ptrdiff_t>(chunk.payload_offset)))
            audio_preserved = true;
    }
    if (!audio_preserved)
        throw std::runtime_error(path.filename().string() + ": Mode 2 conversion changed compressed audio bytes");

    const auto unique = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto temp_dir = std::filesystem::temp_directory_path() /
        ("ovcm-mode3-cli-" + unique);
    std::filesystem::create_directories(temp_dir);
    const auto sidecar_path = temp_dir / "recovered.vorbis";
    const auto mode2_path = temp_dir / "converted.wav";
    std::optional<std::size_t> cli_candidate;
    const auto& table_records = catalog.records();
    for (std::size_t index = 0; index < table_records.size(); ++index) {
        if (table_records[index].bundle == candidate.bundle) {
            cli_candidate = index;
            break;
        }
    }
    if (!cli_candidate)
        throw std::runtime_error(path.filename().string() + ": selected bundle is absent from the ACM/V1 table");
    if (!run_mode3_cli(path, mode2_path, cli_candidate, sidecar_path))
        throw std::runtime_error(path.filename().string() + ": Mode 3 CLI integration failed");
    if (run_mode3_cli(path, temp_dir / "v2-out-of-range.wav", std::nullopt,
                      std::nullopt, true))
        throw std::runtime_error(path.filename().string() +
            ": out-of-range V2 candidate index was accepted");
    const Bytes sidecar = read_fixture(temp_dir / "output_profile.vorbis");
    if (sidecar != candidate.bundle)
        throw std::runtime_error(path.filename().string() + ": CLI sidecar differs from selected profile");
    const Bytes cli_mode2 = read_fixture(mode2_path);
    validate_mode2_wave(cli_mode2);
    if (cli_mode2 != mode2)
        throw std::runtime_error(path.filename().string() + ": CLI Mode 2 output differs from validated in-memory output");
    std::filesystem::remove(temp_dir / "output_profile.vorbis");
    const auto default_profile_path = temp_dir / "output_profile.vorbis";
    if (!run_mode3_cli(path, default_profile_path, cli_candidate))
        throw std::runtime_error(path.filename().string() + ": default Mode 3 profile recovery failed");
    if (read_fixture(default_profile_path) != candidate.bundle)
        throw std::runtime_error(path.filename().string() + ": default Mode 3 output is not the canonical profile bundle");
    const auto forbidden_search_audio = temp_dir / "search-audio.wav";
    if (run_mode3_cli(path, forbidden_search_audio, std::nullopt, forbidden_search_audio, false, true))
        throw std::runtime_error(path.filename().string() + ": table search accepted -o audio output");
    if (std::filesystem::exists(forbidden_search_audio))
        throw std::runtime_error(path.filename().string() + ": table search created an audio output");
    if (std::filesystem::exists(temp_dir / "default-converted.wav"))
        throw std::runtime_error(path.filename().string() + ": Mode 2 output was created without -o");
    if (read_fixture(path) != source)
        throw std::runtime_error(path.filename().string() + ": CLI modified the Mode 3 source");
    std::filesystem::remove_all(temp_dir);

    std::cout << path.filename().string() << ": "
              << input.sample_rate << " Hz, " << input.channels << " ch, "
              << candidates.size() << " candidate(s), best set "
              << assessment.structurally_consistent_indices.size() << ", selected average "
              << candidate.nearest_average_bytes_per_second << ", "
              << assessment.candidates[selected].decode.decoded_sample_count
              << " decoded sample frames; CLI profile output and opt-in Mode 2 output passed.\n";
}
}

int main() {
    try {
        Mode3ProfileCatalog catalog;
        load_product_rc3_mode3_profiles(catalog);
        const auto root = std::filesystem::path(OVCM_REPAIR_REPO_ROOT);
        verify_fixture(root / "test-data" / "wav" / "ovcm-6751.wav", catalog);
        verify_fixture(root / "test-data" / "wav" / "ovcm-6771.wav", catalog);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Repair Mode 3 real fixture test failed: " << error.what() << '\n';
        return 1;
    }
}
