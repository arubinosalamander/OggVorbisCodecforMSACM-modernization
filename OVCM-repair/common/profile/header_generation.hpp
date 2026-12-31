#pragma once

#include "profile/header_profile.hpp"

namespace ovcm::repair::profile {

// Materializes the selected profile's three header pages for a target Ogg
// logical stream. Only serial, page sequence, and CRC fields are rewritten;
// packet payloads, lacing, granules, and page flags are preserved.
Bytes generate_header_pages(const HeaderProfile& profile,
                            std::uint32_t target_serial,
                            std::uint32_t first_sequence = 0U);

} // namespace ovcm::repair::profile
