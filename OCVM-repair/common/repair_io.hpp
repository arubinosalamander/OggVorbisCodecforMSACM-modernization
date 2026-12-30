#pragma once

#include <filesystem>

namespace ovcm::repair {

// Reads the source without modification, reconstructs Mode 2 in memory,
// validates a temporary sibling file, and atomically replaces the destination.
void repair_mode1_wave_file(const std::filesystem::path& input,
                            const std::filesystem::path& output);

} // namespace ovcm::repair
