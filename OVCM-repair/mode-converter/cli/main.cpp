#include "mode1_input_adapter.hpp"
#include "mode1_wave_adapter.hpp"
#include "mode2_profile_adapter.hpp"
#include "mode3_input_adapter.hpp"
#include "mode3_wave_adapter.hpp"
#include "profile_catalog_adapter.hpp"

#include "file/repair_io.hpp"
#include "profile/profile_bundle_set.hpp"
#include "mode2/mode2.hpp"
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
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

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
    std::filesystem::path profile_in;
    std::filesystem::path profile_out;
    bool legacy_profile_out = false;
    TableFilter table = TableFilter::AcmV1;
    std::optional<std::size_t> candidate;
};

std::filesystem::path path_from_utf8(const std::string& value) {
#ifdef _WIN32
    return std::filesystem::u8path(value.begin(), value.end());
#else
    return std::filesystem::path(value);
#endif
}
void print_usage(std::ostream& out) {
    out << "mode-converter - lossless Mode WAVE converter\n"
        << "Usage:\n"
        << "  mode-converter -m mode1 -i MODE2.wav -o MODE1.wav [--table all|acm|v2] [--candidate N]\n"
        << "  mode-converter -m mode3 -i MODE2.wav -o MODE3.wav --output_profile DIRECTORY (-op) [--table all|acm|v2] [--candidate N]\n"
        << "  mode-converter -m mode1-to-mode2 -i MODE1.wav -o MODE2.wav\n"
        << "  mode-converter -m mode1-to-mode3 -i MODE1.wav -o MODE3.wav --output_profile DIRECTORY\n"
        << "  mode-converter -m mode3-to-mode1 -i MODE3.wav -o MODE1.wav [--input_profile FILE (-ip)] [--table all|acm|v2] [--candidate N]\n"
        << "  mode-converter -m mode3-to-mode2 -i MODE3.wav -o MODE2.wav [--input_profile FILE (-ip)] [--table all|acm|v2] [--candidate N]\n"
        << "Profile options also accept -ip/-op as short aliases. Mode 3 input uses embedded headers or the legacy average-byte-rate profile selector; --input_profile may override with exact profile evidence.\n"
        << "Compressed audio is never re-encoded. Existing outputs are never overwritten.\n";
}
std::string take_value(int& i,int argc,char** argv,const std::string& option) {
    if(i+1>=argc) throw FormatError(option+" requires a value");
    return argv[++i];
}
Arguments parse_arguments(int argc,char** argv) {
    Arguments a;
    for(int i=1;i<argc;++i) {
        const std::string o=argv[i];
        if(o=="-h"||o=="--help"){a.help=true;return a;}
        if(o=="-m"||o=="--mode") a.mode=take_value(i,argc,argv,o);
        else if(o=="-i"||o=="--input") a.input=path_from_utf8(take_value(i,argc,argv,o));
        else if(o=="-o"||o=="--output") a.output=path_from_utf8(take_value(i,argc,argv,o));
        else if(o=="--input_profile"||o=="-ip"||o=="--profile-in") a.profile_in=path_from_utf8(take_value(i,argc,argv,o));
        else if(o=="--output_profile"||o=="-op") a.profile_out=path_from_utf8(take_value(i,argc,argv,o));
        else if(o=="--profile-out") { a.profile_out=path_from_utf8(take_value(i,argc,argv,o)); a.legacy_profile_out=true; }
        else if(o=="--table") {
            const auto v=take_value(i,argc,argv,o);
            if(v=="all") a.table=TableFilter::All;
            else if(v=="acm"||v=="v1") a.table=TableFilter::AcmV1;
            else if(v=="v2") a.table=TableFilter::UpstreamV2;
            else throw FormatError("--table must be all, acm, v1, or v2");
        } else if(o=="--candidate") {
            const std::string v=take_value(i,argc,argv,o);
            if(v.empty()||!std::all_of(v.begin(),v.end(),
                [](unsigned char c){return c>='0'&&c<='9';}))
                throw FormatError("--candidate must be a non-negative decimal index");
            std::size_t n=0;
            const auto parsed=std::from_chars(v.data(),v.data()+v.size(),n,10);
            if(parsed.ec!=std::errc{}||parsed.ptr!=v.data()+v.size())
                throw FormatError("--candidate is outside the supported index range");
            a.candidate=n;
        } else throw FormatError("unknown option: "+o);
    }
    const std::vector<std::string> modes={"mode1","mode3","mode1-to-mode2",
        "mode1-to-mode3","mode3-to-mode1","mode3-to-mode2"};
    if(std::find(modes.begin(),modes.end(),a.mode)==modes.end())
        throw FormatError("unsupported -m conversion direction");
    if(a.input.empty()||a.output.empty()) throw FormatError("-i and -o are required");
    const bool mode3_input=a.mode=="mode3-to-mode1"||a.mode=="mode3-to-mode2";
    const bool mode3_output=a.mode=="mode3"||a.mode=="mode1-to-mode3";
    if(!mode3_input&&!a.profile_in.empty())
        throw FormatError("--input_profile is only valid for Mode 3 input");
    if(mode3_output&&a.profile_out.empty())
        throw FormatError("Mode 3 output requires --output_profile DIRECTORY");
    if(mode3_output&&!a.legacy_profile_out&&!std::filesystem::is_directory(a.profile_out))
        throw FormatError("--output_profile directory does not exist");
    if(!mode3_output&&!a.profile_out.empty())
        throw FormatError("--output_profile is only valid for Mode 3 output");
    return a;
}
bool table_allowed(const std::string& id,TableFilter f) {
    if(f==TableFilter::All) return true;
    return f==TableFilter::AcmV1?id=="ACM/V1":id=="upstream V2";
}
HeaderProfile select_profile(const Mode2ProfileIdentification& identified,
    const std::vector<HeaderProfile>& catalog,const Arguments& a) {
    // Mode 2 embeds the canonical raw header bundle. That embedded bundle,
    // not membership in a local profile catalog, is authoritative.
    if (a.mode == "mode1" || a.mode == "mode3") {
        HeaderProfile embedded;
        embedded.table_id = "embedded Mode 2 profile";
        embedded.sample_rate = identified.input.sample_rate;
        embedded.channels = static_cast<std::uint8_t>(identified.input.channels);
        embedded.average_bytes_per_second = identified.input.average_bytes_per_second;
        embedded.bundle = identified.input.profile_bundle;
        return embedded;
    }
    std::vector<const HeaderProfile*> candidates;
    std::vector<Bytes> candidate_bundles;
    for(const auto& m:identified.matches) {
        if(!table_allowed(m.table_id,a.table)) continue;
        if(a.candidate&&m.table_index!=*a.candidate) continue;
        const auto it=std::find_if(catalog.begin(),catalog.end(),[&](const HeaderProfile& p){
            return p.table_id==m.table_id&&p.table_index==m.table_index;
        });
        if(it!=catalog.end() &&
           !ovcm::repair::find_profile_bundle(candidate_bundles, it->bundle)) {
            candidate_bundles.push_back(it->bundle);
            candidates.push_back(&*it);
        }
    }
    if(candidates.empty()) throw FormatError("no exact profile match satisfies --table/--candidate");
    if(candidates.size()!=1U) {
        std::cerr<<"Multiple exact profile matches remain; select a table and candidate:\n";
        for(const auto* p:candidates)
            std::cerr<<"  --table "<<(p->table_id=="ACM/V1"?"acm":"v2")
                     <<" --candidate "<<p->table_index<<'\n';
        throw FormatError("profile selection is ambiguous; no output was written");
    }
    const HeaderProfile& selected = *candidates.front();
    if ((a.mode == "mode3" || a.mode == "mode1-to-mode3") &&
        selected.table_id == "upstream V2") {
        std::cerr << "WARNING: upstream V2 Mode 3 output is experimental and is not "
                     "compatible with the legacy ACM/RC3 Mode 3 setup table. "
                     "The resulting file may not decode in legacy ACM or current RC3 products.\n";
    }
    return selected;
}
const RiffChunk& find_chunk(const RiffDocument& riff,const char* id) {
    for(const auto index:riff.children_of(static_cast<std::size_t>(-1)))
        if(riff.chunks[index].id_string()==id) return riff.chunks[index];
    throw FormatError(std::string("output WAVE is missing ")+id+" chunk");
}
std::uint16_t u16(const Bytes& b,std::size_t p) {
    if(p>b.size()||b.size()-p<2U) throw FormatError("truncated output WAVE format");
    return static_cast<std::uint16_t>(b[p])|
        (static_cast<std::uint16_t>(b[p+1U])<<8U);
}
std::uint32_t u32(const Bytes& b,std::size_t p) {
    if(p>b.size()||b.size()-p<4U) throw FormatError("truncated output WAVE format");
    return static_cast<std::uint32_t>(b[p])|
        (static_cast<std::uint32_t>(b[p+1U])<<8U)|
        (static_cast<std::uint32_t>(b[p+2U])<<16U)|
        (static_cast<std::uint32_t>(b[p+3U])<<24U);
}
void validate_mode1(const Bytes& b) {
    const auto riff=RiffDocument::parse(b,"WAVE");
    const auto& fmt=find_chunk(riff,"fmt "); const auto& data=find_chunk(riff,"data");
    const auto p=static_cast<std::size_t>(fmt.payload_offset);
    const auto tag=u16(b,p);
    if((tag!=0x674fU&&tag!=0x676fU)||u16(b,p+16U)!=8U||
       u32(b,p+18U)!=0x20020201U||u32(b,p+22U)!=0x20011231U)
        throw FormatError("Mode 1 output format validation failed");
    const auto begin=static_cast<std::size_t>(data.payload_offset);
    const auto end=begin+static_cast<std::size_t>(data.payload_size);
    const Bytes ogg(b.begin()+static_cast<std::ptrdiff_t>(begin),
                    b.begin()+static_cast<std::ptrdiff_t>(end));
    const auto headers=ovcm::repair::parse_vorbis_headers(ogg,true);
    if(headers.header_packets.size()!=3U||!headers.has_terminal_granule)
        throw FormatError("Mode 1 output Ogg validation failed");
}
void validate_mode3(const Bytes& b) {
    const auto riff=RiffDocument::parse(b,"WAVE");
    const auto& fmt=find_chunk(riff,"fmt "); const auto& data=find_chunk(riff,"data");
    const auto p=static_cast<std::size_t>(fmt.payload_offset);
    const auto tag=u16(b,p);
    if((tag!=0x6751U&&tag!=0x6771U)||u16(b,p+16U)!=8U||
       u32(b,p+18U)!=0x20020201U||u32(b,p+22U)!=0x20011231U)
        throw FormatError("Mode 3 output format validation failed");
    const auto begin=static_cast<std::size_t>(data.payload_offset);
    const auto end=begin+static_cast<std::size_t>(data.payload_size);
    const Bytes ogg(b.begin()+static_cast<std::ptrdiff_t>(begin),
                    b.begin()+static_cast<std::ptrdiff_t>(end));
    (void)ovcm::repair::validate_ogg_audio_pages(ogg);
}
void validate_mode2(const Bytes& b) { ovcm::repair::validate_mode2_wave(b); }

void write_mode3_outputs(const std::filesystem::path& wave_path,
                         const Bytes& wave_bytes,
                         const std::filesystem::path& profile_path,
                         const Bytes& profile_bundle) {
    ovcm::repair::write_profile_and_validated_file(
        profile_path, profile_bundle, wave_path, wave_bytes, &validate_mode3);
}
}
int run_main(int argc,char** argv) {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    try {
        const Arguments a=parse_arguments(argc,argv);
        if(a.help){print_usage(std::cout);return 0;}
        const Bytes input=read_wave_file(a.input);
        const auto profile_sidecar = a.legacy_profile_out ? a.profile_out : a.profile_out / "output_profile.vorbis";
        if(a.mode=="mode1-to-mode2") {
            const auto extracted=extract_mode1_wave(input);
            const Bytes output=build_mode2_wave_from_mode1(extracted);
            write_validated_file(a.output,output,&validate_mode2);
            std::cout<<"Converted Mode 1 to Mode 2; compressed audio was not re-encoded.\n";
            return 0;
        }
        const auto catalog=load_header_profile_catalog();
        if(a.mode=="mode1-to-mode3") {
            if (a.output.lexically_normal() == profile_sidecar.lexically_normal() ||
                std::filesystem::exists(a.output) || std::filesystem::exists(profile_sidecar))
                throw FormatError("Mode 3 WAVE or profile sidecar output already exists");
            const auto identified=identify_mode1_wave(input,catalog);
            const auto& selected=select_profile(identified,catalog,a);
            const Bytes output=build_mode3_wave_from_mode2(identified,selected);
            write_mode3_outputs(a.output, output, profile_sidecar, selected.bundle);
            std::cout<<"Converted Mode 1 to Mode 3 with exact profile sidecar.\n";
            return 0;
        }
        if(a.mode=="mode3-to-mode1"||a.mode=="mode3-to-mode2") {
            const Bytes sidecar = a.profile_in.empty()
                ? Bytes{} : read_wave_file(a.profile_in);
            const auto identified=identify_mode3_wave_with_profile(input,sidecar,catalog);
            const auto& selected=select_profile(identified,catalog,a);
            if(a.mode=="mode3-to-mode1") {
                const Bytes output=build_mode1_wave_from_mode2(identified,selected);
                write_validated_file(a.output,output,&validate_mode1);
            } else {
                const Bytes output=build_mode2_wave_from_mode3(identified,selected);
                write_validated_file(a.output,output,&validate_mode2);
            }
            std::cout<<"Converted Mode 3 using the supplied exact profile; compressed audio was not re-encoded.\n";
            return 0;
        }
        const auto identified=identify_mode2_header_profile(input,catalog);
        const auto& selected=select_profile(identified,catalog,a);
        if(a.mode=="mode1") {
            const Bytes output=build_mode1_wave_from_mode2(identified,selected);
            write_validated_file(a.output,output,&validate_mode1);
        } else {
            if (a.output.lexically_normal() == profile_sidecar.lexically_normal() ||
                std::filesystem::exists(a.output) || std::filesystem::exists(profile_sidecar))
                throw FormatError("Mode 3 WAVE or profile sidecar output already exists");
            const Bytes output=build_mode3_wave_from_mode2(identified,selected);
            write_mode3_outputs(a.output, output, profile_sidecar, selected.bundle);
        }
        std::cout<<"Converted Mode 2 to "<<(a.mode=="mode1"?"Mode 1":"Mode 3")
                 <<" using "<<selected.table_id<<" profile "<<selected.table_index
                 <<"; compressed audio was not re-encoded.\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"mode-converter: "<<e.what()<<'\n';
        return 1;
    }
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    std::vector<std::string> storage;
    std::vector<char*> utf8_argv;
    storage.reserve(static_cast<std::size_t>(argc));
    utf8_argv.reserve(static_cast<std::size_t>(argc) + 1U);
    for (int i = 0; i < argc; ++i) {
        const int required = WideCharToMultiByte(
            CP_UTF8, WC_ERR_INVALID_CHARS, argv[i], -1, nullptr, 0, nullptr, nullptr);
        if (required <= 0) {
            std::cerr << "mode-converter: command-line argument is not valid Unicode\n";
            return 2;
        }
        std::string value(static_cast<std::size_t>(required), '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, argv[i], -1,
                                value.data(), required, nullptr, nullptr) <= 0) {
            std::cerr << "mode-converter: failed to convert command-line argument to UTF-8\n";
            return 2;
        }
        value.resize(static_cast<std::size_t>(required - 1));
        storage.push_back(std::move(value));
    }
    for (auto& value : storage) utf8_argv.push_back(value.data());
    utf8_argv.push_back(nullptr);
    return run_main(argc, utf8_argv.data());
}
#else
int main(int argc, char** argv) {
    return run_main(argc, argv);
}
#endif
