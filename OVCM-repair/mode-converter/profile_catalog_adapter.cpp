#include "profile_catalog_adapter.hpp"

#include "mode3_profile_tables.hpp"

#include <cstddef>
#include <string>
#include <utility>

namespace ovcm::repair::mode_converter {

std::vector<profile::HeaderProfile> load_header_profile_catalog() {
    Mode3ProfileCatalog source;
#ifdef OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE
    load_product_rc3_mode3_profiles(source);
#endif
#ifdef OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE
    load_upstream_mode3_profiles(source);
#endif
    if (source.size() == 0U) {
        throw FormatError("no header profile tables are enabled");
    }

    std::size_t rc3_index = 0U;
    std::size_t upstream_index = 0U;
    std::vector<profile::HeaderProfile> result;
    result.reserve(source.size());
    for (const Mode3ProfileRecord& record : source.records()) {
        const bool rc3 = record.family == Mode3ProfileFamily::ProductRc3;
        const std::string table_id = rc3 ? "ACM/V1" : "upstream V2";
        const std::size_t table_index = rc3 ? rc3_index++ : upstream_index++;
        result.push_back({table_id, table_index, record.sample_rate,
                          record.channels, record.average_bytes_per_second,
                          record.bundle});
    }
    return result;
}

} // namespace ovcm::repair::mode_converter
