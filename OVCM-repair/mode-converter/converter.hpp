#pragma once

#include "../../common/repair_format.hpp"

#include <filesystem>

namespace ovcm::repair::experimental {

// First experimental direction only: Mode 2 WAVE -> Mode 1 WAVE.
// Header pages are rebound to the audio logical-stream serial/sequence;
// compressed audio packet payloads are preserved.
Bytes convert_mode2_to_mode1_wave(const Bytes& mode2_wave);
void convert_mode2_to_mode1_file(const std::filesystem::path& input,
                                  const std::filesystem::path& output);

} // namespace ovcm::repair::experimental
