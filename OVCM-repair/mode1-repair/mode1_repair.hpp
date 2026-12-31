#pragma once
#include "mode1_wave.hpp"
#include "avi_repair.hpp"
#include <filesystem>
#include <optional>
namespace ovcm::repair {
void write_mode1_wave_file(const std::filesystem::path& output,const Bytes& mode1_wave);
void repair_mode1_wave_file(const std::filesystem::path& input,const std::filesystem::path& output,const std::optional<std::filesystem::path>& profile_output=std::nullopt);
void repair_mode1_avi_file(const std::filesystem::path& input,const std::filesystem::path& output,int stream_index=-1,const std::optional<std::filesystem::path>& profile_output=std::nullopt);
} // namespace ovcm::repair
