#pragma once
namespace ovcm::repair {
void run_mode3_cli(int argc, char** argv);
#ifdef _WIN32
void run_mode3_cli(int argc, wchar_t** argv);
#endif
} // namespace ovcm::repair
