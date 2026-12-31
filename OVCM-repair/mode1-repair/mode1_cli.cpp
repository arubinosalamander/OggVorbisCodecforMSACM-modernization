#include "mode1_cli.hpp"
#include "mode1_repair.hpp"
#include "repair_format.hpp"
#include "repair_io.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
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
void run_mode1(int argc, CharT** argv, const std::basic_string<CharT>& mode) {
    std::optional<std::filesystem::path> audio_output, profile_output;
    int stream = -1;
    for (int i = 5; i < argc; ++i) {
        const auto option = ascii_string(std::basic_string<CharT>(argv[i]));
        if (option == "-o" || option == "--output_profile" || option == "-op" || option == "--profile-out" || option == "--stream") {
            if (++i >= argc) throw ovcm::repair::FormatError(option + " requires a value");
            const auto value = std::basic_string<CharT>(argv[i]);
            if (option == "-o") audio_output = std::filesystem::path(value);
            else if (option == "--profile-out") profile_output = std::filesystem::path(value);
            else if (option == "--output_profile" || option == "-op") {
                const std::filesystem::path directory(value);
                if (!std::filesystem::is_directory(directory))
                    throw ovcm::repair::FormatError("--output_profile directory does not exist");
                profile_output = directory / "output_profile.vorbis";
            }
            else stream = parse_stream_index(value);
        } else throw ovcm::repair::FormatError("unknown Mode 1 option: " + option);
    }
    if (!audio_output) throw ovcm::repair::FormatError("Mode 1 requires -o AUDIO-OUTPUT");
    if (ascii_string(mode) == "mode1") {
        if (stream != -1) throw ovcm::repair::FormatError("--stream is valid only with mode1-avi");
        ovcm::repair::repair_mode1_wave_file(argv[4], *audio_output, profile_output);
        std::cout << "Mode 1 input repaired to Mode 2 WAVE.\n";
    } else {
        ovcm::repair::repair_mode1_avi_file(argv[4], *audio_output, stream, profile_output);
        std::cout << "Mode 1 AVI repaired to Mode 2 WAVE.\n";
    }
}


}
void run_mode1_cli(int argc, char** argv) {
    run_mode1(argc, argv, std::string(argv[2]));
}
#ifdef _WIN32
void run_mode1_cli(int argc, wchar_t** argv) {
    run_mode1(argc, argv, std::wstring(argv[2]));
}
#endif
} // namespace ovcm::repair
