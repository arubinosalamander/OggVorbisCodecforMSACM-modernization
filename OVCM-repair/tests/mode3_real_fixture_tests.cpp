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
                   const std::filesystem::path& sidecar,
                   const std::optional<std::size_t>& candidate,
                   const std::filesystem::path& mode2,
                   bool upstream_without_candidate = false,
                   bool accept_table_prior = false) {
    std::filesystem::path executable(OVCM_REPAIR_CLI_PATH);
    executable.make_preferred();
    std::vector<std::wstring> arguments{
        executable.wstring(), L"mode3", input.wstring(), sidecar.wstring(),
        L"--mode2-output", mode2.wstring()};
    if (candidate.has_value()) {
        arguments.insert(arguments.begin() + 4, L"--candidate");
        arguments.insert(arguments.begin() + 5, std::to_wstring(*candidate));
    }
    if (upstream_without_candidate) {
        arguments.insert(arguments.begin() + 4, L"--source");
        arguments.insert(arguments.begin() + 5, L"upstream");
    }
    if (accept_table_prior)
        arguments.insert(arguments.begin() + 4, L"--accept-table-prior");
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
                   const std::filesystem::path& sidecar,
                   const std::optional<std::size_t>& candidate,
                   const std::filesystem::path& mode2,
                   bool upstream_without_candidate = false,
                   bool accept_table_prior = false) {
    const std::filesystem::path executable(OVCM_REPAIR_CLI_PATH);
    std::vector<std::string> arguments{
        executable.string(), "mode3", input.string(), sidecar.string(),
        "--mode2-output", mode2.string()};
    if (candidate.has_value()) {
        arguments.insert(arguments.begin() + 4, "--candidate");
        arguments.insert(arguments.begin() + 5, std::to_string(*candidate));
    }
    if (upstream_without_candidate) {
        arguments.insert(arguments.begin() + 4, "--source");
        arguments.insert(arguments.begin() + 5, "upstream");
    }
    if (accept_table_prior)
        arguments.insert(arguments.begin() + 4, "--accept-table-prior");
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
    const auto cli_candidate = assessment.structurally_consistent_indices.size() > 1U
        ? std::optional<std::size_t>(selected) : std::nullopt;
    if (!cli_candidate.has_value()) {
        const auto unconfirmed_sidecar = temp_dir / "unconfirmed.vorbis";
        const auto unconfirmed_mode2 = temp_dir / "unconfirmed.wav";
        if (run_mode3_cli(path, unconfirmed_sidecar, std::nullopt, unconfirmed_mode2))
            throw std::runtime_error(path.filename().string() +
                ": RC3 table-prior export succeeded without explicit confirmation");
        if (std::filesystem::exists(unconfirmed_sidecar) || std::filesystem::exists(unconfirmed_mode2))
            throw std::runtime_error(path.filename().string() +
                ": unconfirmed Mode 3 selection left output files");
    }
    if (!run_mode3_cli(path, sidecar_path, cli_candidate, mode2_path,
                       false, !cli_candidate.has_value()))
        throw std::runtime_error(path.filename().string() + ": Mode 3 CLI integration failed");
    if (run_mode3_cli(path, temp_dir / "upstream-auto.vorbis", std::nullopt,
                      temp_dir / "upstream-auto.wav", true))
        throw std::runtime_error(path.filename().string() +
            ": upstream profile family was automatically selected without --candidate");
    const Bytes sidecar = read_fixture(sidecar_path);
    if (sidecar != candidate.bundle)
        throw std::runtime_error(path.filename().string() + ": CLI sidecar differs from selected profile");
    const Bytes cli_mode2 = read_fixture(mode2_path);
    validate_mode2_wave(cli_mode2);
    if (cli_mode2 != mode2)
        throw std::runtime_error(path.filename().string() + ": CLI Mode 2 output differs from validated in-memory output");
    if (read_fixture(path) != source)
        throw std::runtime_error(path.filename().string() + ": CLI modified the Mode 3 source");
    std::filesystem::remove_all(temp_dir);

    std::cout << path.filename().string() << ": "
              << input.sample_rate << " Hz, " << input.channels << " ch, "
              << candidates.size() << " candidate(s), best set "
              << assessment.structurally_consistent_indices.size() << ", selected average "
              << candidate.nearest_average_bytes_per_second << ", "
              << assessment.candidates[selected].decode.decoded_sample_count
              << " decoded sample frames; CLI sidecar and Mode 2 output passed.\n";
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
