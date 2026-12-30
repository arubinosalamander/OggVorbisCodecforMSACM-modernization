#pragma once

#include "mode3_profile_catalog.hpp"

namespace ovcm::repair {

#ifdef OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE
void load_product_rc3_mode3_profiles(Mode3ProfileCatalog& catalog);
#endif

#ifdef OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE
void load_upstream_mode3_profiles(Mode3ProfileCatalog& catalog);
const char* upstream_mode3_profile_table_version() noexcept;
#endif

} // namespace ovcm::repair
