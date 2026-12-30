#pragma once

#include <filesystem>

namespace ovcm::repair {

void repair_mode1_wave_file(const std::filesystem::path& input,
                            const std::filesystem::path& output);
void repair_mode1_avi_file(const std::filesystem::path& input,
                           const std::filesystem::path& output,
                           int stream_index = -1);

} // namespace ovcm::repair
