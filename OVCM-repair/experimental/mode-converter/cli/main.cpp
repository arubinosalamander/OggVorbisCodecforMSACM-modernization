#include "mode1_wave_adapter.hpp"
#include "mode2_profile_adapter.hpp"
#include "mode3_wave_adapter.hpp"
#include "profile_catalog_adapter.hpp"

#include "file/repair_io.hpp"
#include "ogg/ogg.hpp"
#include "riff/riff.hpp"
#include "vorbis/vorbis.hpp"

#include <algorithm>
#include <charconv>
#include <system_error>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
using ovcm::repair::Bytes;
using ovcm::repair::FormatError;
using ovcm::repair::RiffDocument;
using ovcm::repair::RiffChunk;
using ovcm::repair::profile::HeaderProfile;
using ovcm::repair::mode_converter::Mode2ProfileIdentification;

enum class TableFilter { All, AcmV1, UpstreamV2 };

struct Arguments {
    bool help = false;
    std::string mode;
    std::filesystem::path input;
    std::filesystem::path output;
    TableFilter table = TableFilter::All;
    std::optional<std::size_t> candidate;
};

void print_usage(std::ostream& out) {
    out << "mode-converter - experimental Mode 2 profile converter\n"
        << "Usage:\n"
        << "  mode-converter -m <mode1|mode3> -i <MODE2.wav> -o <OUTPUT.wav>\n"
        << "                 [--table <all|acm|v2>] [--candidate <N>]\n\n"
        << "Modes:\n"
        << "  mode1    Build a Mode 1/1+ WAVE with generated Vorbis header pages.\n"
        << "  mode3    Build a Mode 3/3+ WAVE with the raw header profile stripped.\n\n"
        << "Profile selection:\n"
        << "  --table all|acm|v2  Search both tables (default), ACM/V1, or upstream V2.\n"
        << "  --candidate N       Select zero-based profile index within the selected table.\n"
        << "  A sole exact header match is selected automatically. Multiple exact matches\n"
        << "  require an explicit table/candidate selection. No audio is re-encoded.\n"
        << "  Existing output files are never overwritten.\n";
}

std::string take_value(int& index, int argc, char** argv, const std::string& option) {
    if (index + 1 >= argc) throw FormatError(option + " requires a value");
    ++index;
    return argv[index];
}

Arguments parse_arguments(int argc, char** argv) {
    Arguments args;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "-h" || option == "--help") {
            args.help = true;
            return args;
        }
        if (option == "-m" || option == "--mode") {
            args.mode = take_value(i, argc, argv, option);
        } else if (option == "-i" || option == "--input") {
            args.input = take_value(i, argc, argv, option);
        } else if (option == "-o" || option == "--output") {
            args.output = take_value(i, argc, argv, option);
        } else if (option == "--table") {
            const std::string value = take_value(i, argc, argv, option);
            if (value == "all") args.table = TableFilter::All;
            else if (value == "acm" || value == "v1") args.table = TableFilter::AcmV1;
            else if (value == "v2") args.table = TableFilter::UpstreamV2;
            else throw FormatError("--table must be all, acm, v1, or v2");
        } else if (option == "--candidate") {
            const std::string value = take_value(i, argc, argv, option);
            if (value.empty() ||
                !std::all_of(value.begin(), value.end(),
                    [](unsigned char ch) { return ch >= '0' && ch <= '9'; }))
                throw FormatError("--candidate must be a non-negative decimal index");
            std::size_t parsed = 0U;
            const auto result = std::from_chars(
                value.data(), value.data() + value.size(), parsed, 10);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
                throw FormatError("--candidate is outside the supported index range");
            args.candidate = parsed;
        } else {
            throw FormatError("unknown option: " + option);
        }
    }
    if (args.mode != "mode1" && args.mode != "mode3")
        throw FormatError("-m must be mode1 or mode3");
    if (args.input.empty()) throw FormatError("-i MODE2 input is required");
    if (args.output.empty()) throw FormatError("-o output path is required");
    return args;
}

bool table_allowed(const std::string& table_id, TableFilter filter) {
    if (filter == TableFilter::All) return true;
    if (filter == TableFilter::AcmV1) return table_id == "ACM/V1";
    return table_id == "upstream V2";
}

const HeaderProfile& select_profile(
    const Mode2ProfileIdentification& identified,
    const std::vector<HeaderProfile>& catalog,
    const Arguments& args) {
    std::vector<const HeaderProfile*> candidates;
    for (const auto& match : identified.matches) {
        if (!table_allowed(match.table_id, args.table)) continue;
        if (args.candidate && match.table_index != *args.candidate) continue;
        const auto found = std::find_if(catalog.begin(), catalog.end(),
            [&](const HeaderProfile& profile) {
                return profile.table_id == match.table_id &&
                       profile.table_index == match.table_index;
            });
        if (found != catalog.end()) candidates.push_back(&*found);
    }
    if (candidates.empty()) {
        if (identified.matches.empty())
            throw FormatError("Mode 2 header bundle has no exact profile-table match");
        throw FormatError("no exact profile match satisfies --table/--candidate");
    }
    if (candidates.size() != 1U) {
        std::cerr << "Multiple exact profile matches remain; select a table and candidate:\n";
        for (const HeaderProfile* profile : candidates)
            std::cerr << "  --table "
                      << (profile->table_id == "ACM/V1" ? "acm" : "v2")
                      << " --candidate " << profile->table_index << '\n';
        throw FormatError("profile selection is ambiguous; no output was written");
    }
    return *candidates.front();
}

const RiffChunk& find_top_level_chunk(const RiffDocument& riff, const char* id) {
    const auto top = riff.children_of(static_cast<std::size_t>(-1));
    for (const std::size_t index : top) {
        if (riff.chunks[index].id_string() == id) return riff.chunks[index];
    }
    throw FormatError(std::string("output WAVE is missing ") + id + " chunk");
}

std::uint16_t read_u16(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 2U)
        throw FormatError("truncated output WAVE format field");
    return static_cast<std::uint16_t>(bytes[offset]) |
        (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}
std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("truncated output WAVE format field");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

void validate_mode1_output(const Bytes& bytes) {
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const RiffChunk& fmt = find_top_level_chunk(riff, "fmt ");
    const RiffChunk& data = find_top_level_chunk(riff, "data");
    const std::size_t fp = static_cast<std::size_t>(fmt.payload_offset);
    const std::uint16_t tag = read_u16(bytes, fp);
    if ((tag != 0x674fU && tag != 0x676fU) ||
        read_u16(bytes, fp + 16U) != 8U ||
        read_u32(bytes, fp + 18U) != 0x20020201U ||
        read_u32(bytes, fp + 22U) != 0x20011231U)
        throw FormatError("Mode 1 output WAVEFORMATEX validation failed");
    const std::size_t begin = static_cast<std::size_t>(data.payload_offset);
    const std::size_t end = begin + static_cast<std::size_t>(data.payload_size);
    const Bytes ogg(bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                    bytes.begin() + static_cast<std::ptrdiff_t>(end));
    const auto headers = ovcm::repair::parse_vorbis_headers(ogg, true);
    if (headers.header_packets.size() != 3U || !headers.has_terminal_granule)
        throw FormatError("Mode 1 output Ogg stream validation failed");
}

void validate_mode3_output(const Bytes& bytes) {
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const RiffChunk& fmt = find_top_level_chunk(riff, "fmt ");
    const RiffChunk& data = find_top_level_chunk(riff, "data");
    const std::size_t fp = static_cast<std::size_t>(fmt.payload_offset);
    const std::uint16_t tag = read_u16(bytes, fp);
    if ((tag != 0x6751U && tag != 0x6771U) ||
        read_u16(bytes, fp + 16U) != 8U ||
        read_u32(bytes, fp + 18U) != 0x20020201U ||
        read_u32(bytes, fp + 22U) != 0x20011231U)
        throw FormatError("Mode 3 output WAVEFORMATEX validation failed");
    const std::size_t begin = static_cast<std::size_t>(data.payload_offset);
    const std::size_t end = begin + static_cast<std::size_t>(data.payload_size);
    const Bytes ogg(bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                    bytes.begin() + static_cast<std::ptrdiff_t>(end));
    (void)ovcm::repair::validate_ogg_audio_pages(ogg);
}

} // namespace

int main(int argc, char** argv) {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    try {
        const Arguments args = parse_arguments(argc, argv);
        if (args.help) {
            print_usage(std::cout);
            return 0;
        }

        const Bytes input = read_wave_file(args.input);
        const auto catalog = load_header_profile_catalog();
        const Mode2ProfileIdentification identified =
            identify_mode2_header_profile(input, catalog);
        const HeaderProfile& selected = select_profile(identified, catalog, args);

        if (args.mode == "mode1") {
            const Bytes output = build_mode1_wave_from_mode2(identified, selected);
            write_validated_file(args.output, output, &validate_mode1_output);
        } else {
            const Bytes output = build_mode3_wave_from_mode2(identified, selected);
            write_validated_file(args.output, output, &validate_mode3_output);
        }

        std::cout << "Converted Mode 2 to " << (args.mode == "mode1" ? "Mode 1" : "Mode 3")
                  << " using " << selected.table_id << " profile " << selected.table_index
                  << ". Compressed audio was not re-encoded.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "mode-converter: " << error.what() << '\n';
        return 1;
    }
}
