#pragma once
#include "legacy_wave_format.h"
#include <windows.h>
#include <mmreg.h>

namespace vorbis_mf {

struct Format {
    unsigned rate = 0;
    unsigned ch = 0;
    unsigned tag = 0;
    unsigned avg = 0;
    Bytes extra;
};

inline uint32_t le32(const uint8_t *p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 |
           uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

} // namespace vorbis_mf
