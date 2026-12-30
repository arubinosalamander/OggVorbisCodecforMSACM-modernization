#include "repair_io.hpp"
#include "repair_format.hpp"

#include <iostream>
#include <string>

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    if (argc == 2 && (std::wstring(argv[1]) == L"--help" || std::wstring(argv[1]) == L"-h")) {
        std::wcout << L"Usage: ovcm-repair mode1 <input.wav> <output.wav>\n";
        return 0;
    }
    if (argc != 4 || std::wstring(argv[1]) != L"mode1") {
        std::wcerr << L"Usage: ovcm-repair mode1 <input.wav> <output.wav>\n";
        return 2;
    }
    try {
        ovcm::repair::repair_mode1_wave_file(argv[2], argv[3]);
        std::wcout << L"Mode 1 WAVE repaired to Mode 2 WAVE.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#else
int main(int argc, char** argv) {
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << "Usage: ovcm-repair mode1 <input.wav> <output.wav>\n";
        return 0;
    }
    if (argc != 4 || std::string(argv[1]) != "mode1") {
        std::cerr << "Usage: ovcm-repair mode1 <input.wav> <output.wav>\n";
        return 2;
    }
    try {
        ovcm::repair::repair_mode1_wave_file(argv[2], argv[3]);
        std::cout << "Mode 1 WAVE repaired to Mode 2 WAVE.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#endif
