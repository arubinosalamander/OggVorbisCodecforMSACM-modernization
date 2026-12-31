#include "mode1_cli.hpp"
#include "mode3_cli.hpp"
#include "repair_format.hpp"
#include <iostream>
#include <string>

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    const std::wstring usage =
        L"Usage: ovcm-repair -m mode1 -i <input.wav> -o <output.wav> [--output_profile DIRECTORY | -op DIRECTORY]\n"
        L"       ovcm-repair -m mode1-avi -i <input.avi> -o <output.wav> [--stream N] [--output_profile DIRECTORY | -op DIRECTORY]\n"
        L"       ovcm-repair -m mode3 -i <input.wav> [-o output.wav] [--input_profile FILE | -ip FILE | --output_profile DIRECTORY | -op DIRECTORY] [--table search [ALL|acm|v1|v2]] [--candidate N] [--allow-neighbor] [--max-delta N]\n";
    if (argc == 2 && (std::wstring(argv[1]) == L"--help" || std::wstring(argv[1]) == L"-h")) {
        std::wcout << usage;
        return 0;
    }
    if (argc < 2) {
        std::wcerr << usage;
        return 2;
    }
    try {
        if (argc < 5 || std::wstring(argv[1]) != L"-m" || std::wstring(argv[3]) != L"-i")
            throw ovcm::repair::FormatError("expected -m MODE -i INPUT [ -o AUDIO-OUTPUT ] [OPTIONS]");
        const std::wstring mode(argv[2]);
        if (mode == L"mode3") ovcm::repair::run_mode3_cli(argc, argv);
        else if (mode == L"mode1" || mode == L"mode1-avi") ovcm::repair::run_mode1_cli(argc, argv);
        else throw ovcm::repair::FormatError("unsupported repair mode");
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#else
int main(int argc, char** argv) {
    const std::string usage =
        "Usage: ovcm-repair -m mode1 -i <input.wav> -o <output.wav> [--output_profile DIRECTORY | -op DIRECTORY]\n"
        "       ovcm-repair -m mode1-avi -i <input.avi> -o <output.wav> [--stream N] [--output_profile DIRECTORY | -op DIRECTORY]\n"
        "       ovcm-repair -m mode3 -i <input.wav> [-o output.wav] [--input_profile FILE | -ip FILE | --output_profile DIRECTORY | -op DIRECTORY] [--table search [ALL|acm|v1|v2]] [--candidate N] [--allow-neighbor] [--max-delta N]\n";
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << usage;
        return 0;
    }
    if (argc < 2) {
        std::cerr << usage;
        return 2;
    }
    try {
        if (argc < 5 || std::string(argv[1]) != "-m" || std::string(argv[3]) != "-i")
            throw ovcm::repair::FormatError("expected -m MODE -i INPUT [ -o AUDIO-OUTPUT ] [OPTIONS]");
        const std::string mode(argv[2]);
        if (mode == "mode3") ovcm::repair::run_mode3_cli(argc, argv);
        else if (mode == "mode1" || mode == "mode1-avi") ovcm::repair::run_mode1_cli(argc, argv);
        else throw ovcm::repair::FormatError("unsupported repair mode");
    } catch (const std::exception& error) {
        std::cerr << "ovcm-repair: " << error.what() << '\n';
        return 1;
    }
}
#endif
