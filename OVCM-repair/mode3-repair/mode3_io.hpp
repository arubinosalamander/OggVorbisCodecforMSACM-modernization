#pragma once
#include "mode3_wave.hpp"
#include <filesystem>
namespace ovcm::repair {
Mode3WaveInput read_mode3_wave_file(const std::filesystem::path& input);
void write_mode3_wave_file(const std::filesystem::path& output, const Bytes& mode3_wave);
} // namespace ovcm::repair
