#pragma once

#include "repair_format.hpp"

#include <filesystem>

namespace ovcm::repair {

void write_profile_sidecar_file(const std::filesystem::path& output,
                                const Bytes& profile_bundle);

void repair_mode1_wave_file(const std::filesystem::path& input,
                            const std::filesystem::path& output);
void repair_mode1_avi_file(const std::filesystem::path& input,
                           const std::filesystem::path& output,
                           int stream_index = -1);

} // namespace ovcm::repair
