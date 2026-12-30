#pragma once

#include "repair_format.hpp"

namespace ovcm::repair {

// stream_index is the AVI stream ordinal (the two-digit prefix in ##wb).
// Pass -1 only when the AVI contains exactly one audio stream and that stream is supported Mode 1.
Mode1Wave parse_mode1_avi(const Bytes& bytes, int stream_index = -1);

} // namespace ovcm::repair
