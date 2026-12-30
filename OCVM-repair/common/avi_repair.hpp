#pragma once

#include "repair_format.hpp"

namespace ovcm::repair {

// stream_index is the AVI stream ordinal (the two-digit prefix in ##wb).
// Pass -1 only when exactly one supported Mode 1 audio stream exists.
Mode1Wave parse_mode1_avi(const Bytes& bytes, int stream_index = -1);

} // namespace ovcm::repair
