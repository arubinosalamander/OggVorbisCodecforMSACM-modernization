#pragma once

#include "mode3/mode3_wave.hpp"
#include "mode3_profile_catalog.hpp"

namespace ovcm::repair {

Bytes build_mode2_wave_from_mode3(const Mode3WaveInput& input,
                                  const Mode3ProfileCandidate& candidate);

} // namespace ovcm::repair
