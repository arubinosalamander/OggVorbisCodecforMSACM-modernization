#include "repair_io.hpp"
#include "repair_format.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <string>

namespace {
template <typename CharT>
int parse_stream_index(const std::basic_string<CharT>& value) {
    if (value.empty() || !std::all_of(value.begin(), value.end(), [](CharT ch) {
            return ch >= static_cast<CharT>('0') && ch <= static_cast<CharT>('9');
        }))
        throw ovcm::repair::FormatError("--stream requires a non-negative decimal stream index");
    std::size_t consumed = 0;
    const auto parsed = std::stoull(value, &consumed, 10);
    if (consumed != value.size() ||
        parsed > static_cast<unsigned long long>(std::numeric_limits<int>::max()))
        throw ovcm::repair::FormatError("--stream index is outside the supported range");
    return static_cast<int>(parsed);
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    if (argc == 2 && (std::wstring(argv[1]) == L"--help" || std::wstring(argv[1]) == L"-h")) {
        std::wcout << L"Usage: ovcm-repair mode1 <input.wav> <output.wav>\n"
                      L"       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N]\n";
        return 0;
    }
    if (argc < 4 || (std::wstring(argv[1]) != L"mode1" && std::wstring(argv[1]) != L"mode1-avi")) {
        std::wcerr << L"Usage: ovcm-repair mode1 <input.wav> <output.wav>\n"
                      L"       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N]\n";
        return 2;
    }
    try {
        if (std::wstring(argv[1]) == L"mode1") {
            if (argc != 4) return 2;
            ovcm::repair::repair_mode1_wave_file(argv[2], argv[3]);
        } else {
            int stream = -1;
            if (argc == 6 && std::wstring(argv[4]) == L"--stream") stream = parse_stream_index(std::wstring(argv[5]));
            else if (argc != 4) return 2;
            ovcm::repair::repair_mode1_avi_file(argv[2], argv[3], stream);
        }
        std::wcout << L"Mode 1 input repaired to Mode 2 WAVE.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#else
int main(int argc, char** argv) {
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << "Usage: ovcm-repair mode1 <input.wav> <output.wav>\n"
                     "       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N]\n";
        return 0;
    }
    if (argc < 4 || (std::string(argv[1]) != "mode1" && std::string(argv[1]) != "mode1-avi")) {
        std::cerr << "Usage: ovcm-repair mode1 <input.wav> <output.wav>\n"
                     "       ovcm-repair mode1-avi <input.avi> <output.wav> [--stream N]\n";
        return 2;
    }
    try {
        if (std::string(argv[1]) == "mode1") {
            if (argc != 4) return 2;
            ovcm::repair::repair_mode1_wave_file(argv[2], argv[3]);
        } else {
            int stream = -1;
            if (argc == 6 && std::string(argv[4]) == "--stream") stream = parse_stream_index(std::string(argv[5]));
            else if (argc != 4) return 2;
            ovcm::repair::repair_mode1_avi_file(argv[2], argv[3], stream);
        }
        std::cout << "Mode 1 input repaired to Mode 2 WAVE.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#endif
