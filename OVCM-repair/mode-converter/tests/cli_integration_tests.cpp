#include "mode1_input_adapter.hpp"
#include "file/repair_io.hpp"
#include "mode2/mode2.hpp"
#include "mode2_profile_adapter.hpp"
#include "ogg/ogg.hpp"
#include "profile_catalog_adapter.hpp"
#include "profile/header_generation.hpp"
#include "riff/riff.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace {
using ovcm::repair::Bytes;
using ovcm::repair::FormatError;

void reject_output_for_test(const Bytes&) {
    throw FormatError("injected validation failure");
}

void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void overwrite_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
}
Bytes make_terminal_audio_page() {
    Bytes page{'O','g','g','S',0U,0x04U};
    for (unsigned i = 0; i < 8U; ++i) page.push_back(0U);
    append_u32(page, 0x10203040U);
    append_u32(page, 0U);
    append_u32(page, 0U);
    page.push_back(1U);
    page.push_back(1U);
    page.push_back(0U);
    overwrite_u32(page, 22U, ovcm::repair::ogg_crc(page.data(), page.size()));
    return page;
}
void write_bytes(const std::filesystem::path& path, const Bytes& bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) throw std::runtime_error("cannot create test file");
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    if (!file) throw std::runtime_error("cannot write test file");
}
Bytes read_bytes(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot read test file");
    return Bytes(std::istreambuf_iterator<char>(file), {});
}

#ifdef _WIN32
std::wstring quote_argument(const std::wstring& value) {
    std::wstring result(1, L'"');
    std::size_t backslashes = 0U;
    for (const wchar_t ch : value) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            result.append(backslashes * 2U + 1U, L'\\');
            result.push_back(L'"');
            backslashes = 0U;
        } else {
            result.append(backslashes, L'\\');
            backslashes = 0U;
            result.push_back(ch);
        }
    }
    result.append(backslashes * 2U, L'\\');
    result.push_back(L'"');
    return result;
}
bool run_cli(const std::vector<std::filesystem::path>& arguments) {
    if (arguments.empty()) return false;
    const auto executable = arguments.front();
    std::wstring command;
    for (const auto& argument : arguments) {
        if (!command.empty()) command.push_back(L' ');
        command += quote_argument(argument.wstring());
    }
    std::vector<wchar_t> mutable_command(command.begin(), command.end());
    mutable_command.push_back(L'\0');
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr,
                        FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
        return false;
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit_code = 1U;
    const BOOL read_exit = GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return read_exit != FALSE && exit_code == 0U;
}
#else
bool run_cli(const std::vector<std::filesystem::path>& arguments) {
    if (arguments.empty()) return false;
    std::vector<std::string> values;
    values.reserve(arguments.size());
    for (const auto& argument : arguments) values.push_back(argument.string());
    std::vector<char*> argv;
    argv.reserve(values.size() + 1U);
    for (auto& value : values) argv.push_back(value.data());
    argv.push_back(nullptr);
    pid_t process = 0;
    if (posix_spawn(&process, values.front().c_str(), nullptr, nullptr,
                    argv.data(), environ) != 0)
        return false;
    int status = 0;
    if (waitpid(process, &status, 0) < 0) return false;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
#endif

std::vector<std::filesystem::path> conversion_arguments(
    const std::filesystem::path& executable,
    const std::string& mode,
    const std::filesystem::path& input,
    const std::filesystem::path& output,
    std::size_t candidate) {
    return {executable, "-m", mode, "-i", input, "-o", output,
            "--table", "acm", "--candidate", std::to_string(candidate)};
}

bool has_temporary_file(const std::filesystem::path& directory) {
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.path().filename().string().find(".ovcm-tmp-") != std::string::npos)
            return true;
    }
    return false;
}
} // namespace

int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    try {
        const auto catalog = load_header_profile_catalog();
        const auto selected = std::find_if(catalog.begin(), catalog.end(),
            [](const profile::HeaderProfile& item) { return item.table_id == "ACM/V1"; });
        if (selected == catalog.end())
            throw std::runtime_error("ACM/V1 catalog has no profile");

        Mode2WaveSpec spec;
        spec.output_tag = 0x6770U;
        spec.channels = selected->channels;
        spec.sample_rate = selected->sample_rate;
        spec.average_bytes_per_second = selected->average_bytes_per_second;
        spec.version_prefix = {0x01U,0x02U,0x02U,0x20U,0x31U,0x12U,0x01U,0x20U};
        spec.profile_bundle = selected->bundle;
        spec.ogg_data = make_terminal_audio_page();
        const Bytes source = build_mode2_wave_common(spec);

        const auto unique = std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count());
        const auto directory = std::filesystem::temp_directory_path() /
            ("ovcm-mode-converter-cli-" + unique);
        std::filesystem::create_directories(directory);
        const auto input = directory / "入力 mode2.wav";
        const auto mode1 = directory / "出力 mode1.wav";
        const auto mode3 = directory / "output mode3.wav";
        write_bytes(input, source);

        const auto shared_failed_pair_profile = directory / "failed-pair-profile.vorbis";
        bool paired_failure_seen = false;
        try {
            write_profile_and_validated_file(shared_failed_pair_profile, selected->bundle,
                directory / "failed-pair.wav", Bytes{'B','A','D'}, &reject_output_for_test);
        } catch (const FormatError&) {
            paired_failure_seen = true;
        }
        if (!paired_failure_seen || std::filesystem::exists(shared_failed_pair_profile) ||
            has_temporary_file(directory))
            throw std::runtime_error("shared paired-output writer left a sidecar after audio validation failure");

        const auto injected_failure_output = directory / "injected failure.wav";
        bool injected_failure_seen = false;
        try {
            write_validated_file(injected_failure_output, Bytes{'B','A','D'},
                                 &reject_output_for_test);
        } catch (const FormatError&) {
            injected_failure_seen = true;
        }
        if (!injected_failure_seen || std::filesystem::exists(injected_failure_output) ||
            has_temporary_file(directory))
            throw std::runtime_error("validated writer did not clean up after injected validation failure");

        const std::filesystem::path executable(OVCM_MODE_CONVERTER_CLI_PATH);
        if (!run_cli({executable, "-m", "mode1", "-i", input, "-o", mode1}))
            throw std::runtime_error("Mode 2 to Mode 1 CLI conversion failed without --candidate");

        // Original ACM Mode 2 files duplicate the profile headers in data.
        Bytes original_stream = profile::generate_header_pages(*selected, 0x10203040U);
        const auto original_headers = parse_vorbis_headers(original_stream, false);
        Bytes original_audio = make_terminal_audio_page();
        overwrite_u32(original_audio, 14U, original_headers.serial);
        overwrite_u32(original_audio, 18U,
                       static_cast<std::uint32_t>(original_headers.header_page_count));
        overwrite_u32(original_audio, 22U, 0U);
        overwrite_u32(original_audio, 22U, ogg_crc(original_audio.data(), original_audio.size()));
        original_stream.insert(original_stream.end(), original_audio.begin(), original_audio.end());
        spec.ogg_data = original_stream;
        const Bytes original_acm_mode2 = build_mode2_wave_common(spec);
        const auto original_input = directory / "original ACM Mode 2.wav";
        const auto original_output = directory / "original ACM Mode 1.wav";
        write_bytes(original_input, original_acm_mode2);
        if (!run_cli({executable, "-m", "mode1", "-i", original_input, "-o", original_output}))
            throw std::runtime_error("original ACM in-band Mode 2 to Mode 1 CLI conversion failed");
        const Bytes original_mode1_bytes = read_bytes(original_output);
        const auto original_mode1_riff = RiffDocument::parse(original_mode1_bytes, "WAVE");
        bool original_mode1_valid = false;
        for (const auto index : original_mode1_riff.children_of(static_cast<std::size_t>(-1))) {
            const auto& chunk = original_mode1_riff.chunks[index];
            if (chunk.id_string() != "data") continue;
            const auto begin = static_cast<std::size_t>(chunk.payload_offset);
            const auto end = begin + static_cast<std::size_t>(chunk.payload_size);
            const Bytes stream(original_mode1_bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                               original_mode1_bytes.begin() + static_cast<std::ptrdiff_t>(end));
            const auto parsed = parse_vorbis_headers(stream, true);
            original_mode1_valid = parsed.header_packets ==
                parse_vorbis_headers(selected->bundle, false).header_packets;
        }
        if (!original_mode1_valid)
            throw std::runtime_error("original ACM conversion did not emit exactly one matching header bundle");
        spec.ogg_data = make_terminal_audio_page();
        const auto mode2_to_mode3_profile_dir = directory / "mode2 to mode3 profile";
        std::filesystem::create_directory(mode2_to_mode3_profile_dir);
        if (!run_cli({executable, "-m", "mode3", "-i", input, "-o", mode3,
                      "-op", mode2_to_mode3_profile_dir, "--table", "acm",
                      "--candidate", std::to_string(selected->table_index)}))
            throw std::runtime_error("Mode 2 to Mode 3 CLI conversion failed");
        if (read_bytes(mode2_to_mode3_profile_dir / "output_profile.vorbis") != selected->bundle)
            throw std::runtime_error("Mode 2 to Mode 3 CLI did not export the exact profile sidecar");
        const auto missing_mode3_sidecar_output = directory / "missing sidecar.wav";
        if (run_cli(conversion_arguments(executable, "mode3", input,
                                         missing_mode3_sidecar_output, selected->table_index)) ||
            std::filesystem::exists(missing_mode3_sidecar_output))
            throw std::runtime_error("Mode 2 to Mode 3 CLI accepted a missing --profile-out");

        const auto mode2_from_mode1 = directory / "mode2 from mode1.wav";
        const auto mode3_from_mode1 = directory / "mode3 from mode1.wav";
        const auto profile_sidecar = directory / "exact profile directory";
        std::filesystem::create_directory(profile_sidecar);
        const auto mode1_from_mode3 = directory / "mode1 from mode3.wav";
        const auto mode2_from_mode3 = directory / "mode2 from mode3.wav";
        if (!run_cli({executable, "-m", "mode1-to-mode2", "-i", mode1, "-o", mode2_from_mode1}))
            throw std::runtime_error("Mode 1 to Mode 2 CLI conversion failed");
        if (!run_cli({executable, "-m", "mode1-to-mode3", "-i", mode1, "-o", mode3_from_mode1,
                      "--output_profile", profile_sidecar, "--table", "acm",
                      "--candidate", std::to_string(selected->table_index)}))
            throw std::runtime_error("Mode 1 to Mode 3 CLI conversion failed");
        const auto failed_pair_wave = directory / "missing-parent" / "must-not-exist.wav";
        const auto failed_pair_profile = directory / "orphan-profile directory";
        std::filesystem::create_directory(failed_pair_profile);
        if (run_cli({executable, "-m", "mode1-to-mode3", "-i", mode1,
                     "-o", failed_pair_wave, "-op", failed_pair_profile,
                     "--table", "acm", "--candidate", std::to_string(selected->table_index)}) ||
            std::filesystem::exists(failed_pair_wave) ||
            std::filesystem::exists(failed_pair_profile / "output_profile.vorbis"))
            throw std::runtime_error("failed Mode 3 WAVE publication left an orphan profile sidecar");

        if (!run_cli({executable, "-m", "mode3-to-mode1", "-i", mode3_from_mode1,
                      "-o", mode1_from_mode3,
                      "--table", "acm", "--candidate", std::to_string(selected->table_index)}))
            throw std::runtime_error("sidecar-free Mode 3 to Mode 1 CLI conversion failed");
        if (!run_cli({executable, "-m", "mode3-to-mode2", "-i", mode3_from_mode1,
                      "-o", mode2_from_mode3, "--input_profile", profile_sidecar / "output_profile.vorbis",
                      "--table", "acm", "--candidate", std::to_string(selected->table_index)}))
            throw std::runtime_error("Mode 3 to Mode 2 CLI conversion failed");
        const auto mode1_extracted = extract_mode1_wave(read_bytes(mode1));
        const auto mode2_from_mode1_extracted = extract_mode2_profile(read_bytes(mode2_from_mode1));
        const auto mode2_from_mode3_extracted = extract_mode2_profile(read_bytes(mode2_from_mode3));
        const bool mode1_to_mode2_profile_ok =
            mode2_from_mode1_extracted.profile_bundle == mode1_extracted.profile_bundle;
        // Mode 1 extraction has already separated the three in-band
        // Vorbis header pages into profile_bundle. ogg_data therefore holds
        // audio pages only; reparsing it as a complete Vorbis stream would
        // incorrectly require a BOS header page here.
        const bool mode1_to_mode2_audio_ok =
            mode2_from_mode1_extracted.ogg_audio_pages == mode1_extracted.ogg_data;
        const bool mode3_to_mode2_profile_ok =
            mode2_from_mode3_extracted.profile_bundle == selected->bundle;
        const bool mode3_to_mode2_audio_ok =
            mode2_from_mode3_extracted.ogg_audio_pages == mode1_extracted.ogg_data;
        const bool mode3_to_mode1_exact_ok =
            read_bytes(mode1_from_mode3) == read_bytes(mode1);
        const bool exported_sidecar_ok =
            read_bytes(profile_sidecar / "output_profile.vorbis") == selected->bundle;
        if (!mode1_to_mode2_profile_ok || !mode1_to_mode2_audio_ok ||
            !mode3_to_mode2_profile_ok || !mode3_to_mode2_audio_ok ||
            !mode3_to_mode1_exact_ok || !exported_sidecar_ok) {
            throw std::runtime_error(
                "CLI round-trip mismatch: M1>M2 profile=" +
                std::to_string(mode1_to_mode2_profile_ok) + " audio=" +
                std::to_string(mode1_to_mode2_audio_ok) + "; M3>M2 profile=" +
                std::to_string(mode3_to_mode2_profile_ok) + " audio=" +
                std::to_string(mode3_to_mode2_audio_ok) + "; M3>M1 exact=" +
                std::to_string(mode3_to_mode1_exact_ok) + "; sidecar=" +
                std::to_string(exported_sidecar_ok));
        }
        validate_mode2_wave(read_bytes(mode2_from_mode1));
        validate_mode2_wave(read_bytes(mode2_from_mode3));

        const Bytes mode1_bytes = read_bytes(mode1);
        const Bytes mode3_bytes = read_bytes(mode3);
        const auto mode1_riff = RiffDocument::parse(mode1_bytes, "WAVE");
        const auto mode3_riff = RiffDocument::parse(mode3_bytes, "WAVE");
        bool mode1_data = false;
        bool mode3_data = false;
        for (const auto index : mode1_riff.children_of(static_cast<std::size_t>(-1))) {
            const auto& chunk = mode1_riff.chunks[index];
            if (chunk.id_string() == "fmt " &&
                mode1_bytes[static_cast<std::size_t>(chunk.payload_offset)] != 0x6fU)
                throw std::runtime_error("Mode 1 CLI emitted an unexpected WAVE tag");
            if (chunk.id_string() == "data") mode1_data = true;
        }
        for (const auto index : mode3_riff.children_of(static_cast<std::size_t>(-1))) {
            const auto& chunk = mode3_riff.chunks[index];
            if (chunk.id_string() == "fmt " &&
                mode3_bytes[static_cast<std::size_t>(chunk.payload_offset)] != 0x71U)
                throw std::runtime_error("Mode 3 CLI emitted an unexpected WAVE tag");
            if (chunk.id_string() == "data") mode3_data = true;
        }
        if (!mode1_data || !mode3_data)
            throw std::runtime_error("CLI output is missing a data chunk");
        if (read_bytes(input) != source)
            throw std::runtime_error("CLI conversion modified its source input");

        const auto protected_output = directory / "existing.wav";
        const Bytes sentinel{'N','O','T','-','O','V','E','R','W','R','I','T','E'};
        write_bytes(protected_output, sentinel);
        if (run_cli(conversion_arguments(executable, "mode1", input, protected_output,
                                         selected->table_index)))
            throw std::runtime_error("CLI accepted an existing output path");
        if (read_bytes(protected_output) != sentinel)
            throw std::runtime_error("CLI modified an existing output file");

        const auto malformed = directory / "malformed.wav";
        const auto rejected_output = directory / "must-not-exist.wav";
        write_bytes(malformed, Bytes{0x01U,0x02U,0x03U});
        if (run_cli(conversion_arguments(executable, "mode1", malformed, rejected_output,
                                         selected->table_index)))
            throw std::runtime_error("CLI accepted malformed input");
        if (std::filesystem::exists(rejected_output))
            throw std::runtime_error("CLI created output for malformed input");
        if (has_temporary_file(directory))
            throw std::runtime_error("CLI left a temporary file after a failed conversion");

        std::filesystem::remove_all(directory);
        std::cout << "Mode converter CLI integration passed: all six directed conversions, source immutability, "
                     "no-clobber output, malformed-input rejection, and temporary cleanup.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Mode converter CLI integration failed: " << error.what() << '\n';
        return 1;
    }
}
