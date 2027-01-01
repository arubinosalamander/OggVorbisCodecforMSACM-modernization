#include "avi_repair.hpp"

#include <array>

#include <algorithm>
#include <cstdio>
#include <limits>
#include <map>
#include <set>

namespace ovcm::repair {
namespace {
constexpr std::size_t none = static_cast<std::size_t>(-1);

std::uint16_t u16(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 2) throw FormatError("truncated AVI 16-bit field");
    return static_cast<std::uint16_t>(b[p] | (static_cast<std::uint16_t>(b[p + 1]) << 8U));
}
std::uint32_t u32(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 4) throw FormatError("truncated AVI 32-bit field");
    return static_cast<std::uint32_t>(b[p]) |
        (static_cast<std::uint32_t>(b[p + 1]) << 8U) |
        (static_cast<std::uint32_t>(b[p + 2]) << 16U) |
        (static_cast<std::uint32_t>(b[p + 3]) << 24U);
}
bool four(const Bytes& b, std::size_t p, const char* s) {
    return p <= b.size() && b.size() - p >= 4 &&
        b[p] == static_cast<std::uint8_t>(s[0]) &&
        b[p + 1] == static_cast<std::uint8_t>(s[1]) &&
        b[p + 2] == static_cast<std::uint8_t>(s[2]) &&
        b[p + 3] == static_cast<std::uint8_t>(s[3]);
}
bool is_descendant(const RiffDocument& doc, std::size_t child, std::size_t ancestor) {
    std::size_t p = doc.chunks[child].parent;
    while (p != none) {
        if (p == ancestor) return true;
        p = doc.chunks[p].parent;
    }
    return false;
}
struct AviStream {
    std::size_t ordinal = 0;
    std::size_t strh = none;
    std::size_t strf = none;
};
struct IndexEntry {
    std::array<char,4> id{};
    std::uint32_t flags = 0;
    std::uint32_t offset = 0;
    std::uint32_t size = 0;
};
std::string stream_chunk_id(std::size_t ordinal) {
    if (ordinal > 99U) throw FormatError("AVI stream ordinal exceeds classic ##wb chunk naming");
    char id[5]{};
    std::snprintf(id, sizeof(id), "%02uwb", static_cast<unsigned>(ordinal));
    return std::string(id, 4);
}
Mode1Wave read_stream_format(const Bytes& bytes, const RiffChunk& strf) {
    if (strf.payload_size != 26U) throw FormatError("AVI Mode 1 strf must be a 26-byte WAVEFORMATEX");
    const auto p = static_cast<std::size_t>(strf.payload_offset);
    Mode1Wave f;
    f.tag = u16(bytes,p); f.channels = u16(bytes,p+2);
    f.sample_rate = u32(bytes,p+4); f.average_bytes_per_second = u32(bytes,p+8);
    f.block_align = u16(bytes,p+12); f.bits_per_sample = u16(bytes,p+14);
    if ((f.tag != 0x674fU && f.tag != 0x676fU) || f.channels == 0 ||
        f.channels > 2 ||
        !is_supported_mode1_sample_rate(f.sample_rate) ||
        f.average_bytes_per_second == 0 || f.block_align != 1 ||
        f.bits_per_sample != 16 || u16(bytes,p+16) != 8U)
        throw FormatError("AVI strf is not a supported Mode 1 WAVEFORMATEX");
    f.version_prefix.assign(bytes.begin()+static_cast<std::ptrdiff_t>(p+18),
                             bytes.begin()+static_cast<std::ptrdiff_t>(p+26));
    if (u32(f.version_prefix,0) != 0x20020201U ||
        u32(f.version_prefix,4) != 0x20011231U)
        throw FormatError("AVI strf has an unsupported legacy version prefix");
    return f;
}
std::vector<IndexEntry> read_idx1(const Bytes& bytes, const RiffChunk& idx) {
    if (idx.payload_size == 0 || idx.payload_size % 16U != 0)
        throw FormatError("classic AVI idx1 size is empty or not a multiple of 16");
    std::vector<IndexEntry> out;
    const auto p = static_cast<std::size_t>(idx.payload_offset);
    for (std::size_t off=0; off<idx.payload_size; off+=16U) {
        IndexEntry e;
        for(unsigned j=0;j<4;++j)e.id[j]=static_cast<char>(bytes[p+off+j]);
        e.flags=u32(bytes,p+off+4);e.offset=u32(bytes,p+off+8);e.size=u32(bytes,p+off+12);
        out.push_back(e);
    }
    return out;
}
std::vector<std::size_t> movi_chunks(const RiffDocument& doc, std::size_t movi) {
    std::vector<std::size_t> out;
    for(std::size_t i=0;i<doc.chunks.size();++i)
        if(i!=movi && is_descendant(doc,i,movi)) out.push_back(i);
    std::sort(out.begin(),out.end(),[&](auto a,auto b){
        return doc.chunks[a].header_offset<doc.chunks[b].header_offset;
    });
    return out;
}
Bytes payload(const Bytes& bytes, const RiffChunk& c) {
    const auto b=static_cast<std::size_t>(c.payload_offset);
    const auto e=static_cast<std::size_t>(c.payload_offset+c.payload_size);
    return Bytes(bytes.begin()+static_cast<std::ptrdiff_t>(b),
                 bytes.begin()+static_cast<std::ptrdiff_t>(e));
}
}

Mode1Wave parse_mode1_avi(const Bytes& bytes, int requested_stream) {
    if (requested_stream < -1)
        throw FormatError("AVI stream index must be -1 (automatic) or a non-negative ordinal");
    const auto doc=RiffDocument::parse(bytes,"AVI ");
    for(const auto& c:doc.chunks){
        const auto id=c.id_string();
        const bool standard_index = id.size()==4U && id[0]=='i' && id[1]=='x' &&
            id[2]>='0' && id[2]<='9' && id[3]>='0' && id[3]<='9';
        if(id=="indx"||standard_index||(c.is_list()&&c.list_type_string()=="odml"))
            throw FormatError("OpenDML AVI indexes are not supported by the classic idx1 reader");
    }
    std::size_t hdrl=none,movi=none,idx1=none;
    for(std::size_t i=0;i<doc.chunks.size();++i){
        const auto& c=doc.chunks[i];
        if(c.parent!=none)continue;
        if(c.is_list()&&c.list_type_string()=="hdrl"){if(hdrl!=none)throw FormatError("AVI has multiple hdrl lists");hdrl=i;}
        if(c.is_list()&&c.list_type_string()=="movi"){if(movi!=none)throw FormatError("OpenDML/multiple movi segments are unsupported");movi=i;}
        if(c.id_string()=="idx1"){if(idx1!=none)throw FormatError("AVI has multiple idx1 chunks");idx1=i;}
    }
    if(hdrl==none||movi==none||idx1==none)throw FormatError("AVI requires hdrl, one movi list, and classic idx1");
    if(doc.chunks[idx1].header_offset<doc.chunks[movi].padded_end)
        throw FormatError("idx1 must follow movi in the supported classic AVI layout");
    for(const auto& c:doc.chunks){
        if(c.parent!=none||c.header_offset<=doc.chunks[idx1].header_offset)continue;
        const bool trailing_junk=c.id_string()=="JUNK";
        const bool trailing_info=c.is_list()&&c.list_type_string()=="INFO";
        if(!trailing_junk&&!trailing_info)
            throw FormatError("unsupported structural chunk follows classic idx1");
    }

    std::vector<AviStream> audio_streams;
    std::size_t ordinal=0;
    for(std::size_t i=0;i<doc.chunks.size();++i){
        const auto& list=doc.chunks[i];
        if(!list.is_list()||list.list_type_string()!="strl"||!is_descendant(doc,i,hdrl))continue;
        AviStream s;s.ordinal=ordinal++;
        for(auto child:doc.children_of(i)){
            const auto& c=doc.chunks[child];
            if(c.id_string()=="strh"){if(s.strh!=none)throw FormatError("AVI strl has duplicate strh");s.strh=child;}
            if(c.id_string()=="strf"){if(s.strf!=none)throw FormatError("AVI strl has duplicate strf");s.strf=child;}
        }
        if(s.strh!=none){
            const auto p=static_cast<std::size_t>(doc.chunks[s.strh].payload_offset);
            if(doc.chunks[s.strh].payload_size<4U)throw FormatError("AVI strh is truncated");
            if(four(bytes,p,"auds")){
                if(doc.chunks[s.strh].payload_size<56U)throw FormatError("AVI audio strh is shorter than AVISTREAMHEADER");
                if(s.strf==none)throw FormatError("AVI audio stream has no strf");
                audio_streams.push_back(s);
            }
        }
    }
    if(audio_streams.empty())throw FormatError("AVI contains no audio stream");
    std::vector<AviStream> supported;
    for(const auto& s:audio_streams){
        try{(void)read_stream_format(bytes,doc.chunks[s.strf]);supported.push_back(s);}
        catch(const FormatError&){/* unsupported audio streams are not candidates */}
    }
    if(requested_stream>=0){
        auto it=std::find_if(supported.begin(),supported.end(),[&](const auto&s){return s.ordinal==static_cast<std::size_t>(requested_stream);});
        if(it==supported.end())throw FormatError("selected AVI stream is not a supported Mode 1 audio stream");
        audio_streams={*it};
    }else{
        if(audio_streams.size()!=1U)
            throw FormatError("AVI contains multiple audio streams; select one with --stream");
        if(supported.size()!=1U)
            throw FormatError("the sole AVI audio stream is not a supported Mode 1 stream");
        audio_streams={supported.front()};
    }
    const AviStream selected=audio_streams.front();
    Mode1Wave format=read_stream_format(bytes,doc.chunks[selected.strf]);
    const std::string audio_id=stream_chunk_id(selected.ordinal);
    const auto entries=read_idx1(bytes,doc.chunks[idx1]);
    const auto all_movi=movi_chunks(doc,movi);
    const auto movi_type_pos=doc.chunks[movi].payload_offset;
    std::map<std::uint64_t,std::size_t> by_offset;
    for(auto i:all_movi)by_offset.emplace(doc.chunks[i].header_offset,i);
    // Classic AVI writers disagree about whether idx1 offsets are relative
    // to the 'movi' fourcc or to the first chunk immediately after it. Resolve
    // each convention against every index entry; never guess from one entry.
    const std::array<std::uint64_t,2> index_bases{
        movi_type_pos, movi_type_pos + 4U
    };
    std::vector<std::vector<std::size_t>> valid_index_mappings;
    for(const auto base:index_bases){
        std::vector<std::size_t> mapping;
        std::set<std::size_t> seen;
        bool valid=true;
        for(const auto&e:entries){
            const std::uint64_t absolute=base+e.offset;
            const auto found=by_offset.find(absolute);
            if(found==by_offset.end()){
                valid=false;
                break;
            }
            const auto& actual=doc.chunks[found->second];
            // AVIIF_LIST (0x00000001) identifies a LIST entry; its FOURCC
            // is the list type (for example, "rec "), not the physical "LIST" ID.
            const bool list_entry=(e.flags&0x00000001U)!=0;
            const bool id_matches=list_entry
                ? actual.is_list()&&actual.list_type==e.id
                : !actual.is_list()&&actual.id==e.id;
            if(!id_matches||actual.payload_size!=e.size||
               !seen.insert(found->second).second){
                valid=false;
                break;
            }
            mapping.push_back(found->second);
        }
        if(valid)valid_index_mappings.push_back(std::move(mapping));
    }
    if(valid_index_mappings.empty())
        throw FormatError("idx1 entries do not consistently identify movi chunks using a supported classic offset base");
    if(valid_index_mappings.size()>1U&&valid_index_mappings[0]!=valid_index_mappings[1])
        throw FormatError("idx1 offset base is ambiguous across supported classic conventions");
    const auto& indexed_chunks=valid_index_mappings.front();
    std::vector<std::size_t> indexed_audio;
    for(std::size_t n=0;n<entries.size();++n)
        if(std::string(entries[n].id.begin(),entries[n].id.end())==audio_id)
            indexed_audio.push_back(indexed_chunks[n]);
    if(indexed_audio.empty())throw FormatError("idx1 contains no chunks for the selected audio stream");
    for(std::size_t i=1;i<indexed_audio.size();++i)
        if(doc.chunks[indexed_audio[i]].header_offset<=doc.chunks[indexed_audio[i-1]].header_offset)
            throw FormatError("idx1 audio entries are not in physical stream order");
    Bytes audio_bytes;
    for(auto i:indexed_audio){
        const Bytes p=payload(bytes,doc.chunks[i]);
        audio_bytes.insert(audio_bytes.end(),p.begin(),p.end());
    }

    struct HeaderPageCarrier {
        std::uint32_t serial = 0U;
        std::uint32_t sequence = 0U;
        bool bos = false;
        std::uint64_t physical_offset = 0U;
        Bytes page;
    };
    struct HeaderCarrier {
        std::uint32_t serial = 0U;
        Bytes bundle;
    };
    std::vector<HeaderPageCarrier> header_pages;
    for (const auto i : all_movi) {
        const auto& chunk = doc.chunks[i];
        if (chunk.id_string() != "JUNK" || chunk.is_list()) continue;
        const Bytes junk = payload(bytes, chunk);
        std::size_t pos = 0U;
        while (pos < junk.size()) {
            if (junk.size() - pos < 27U || !four(junk, pos, "OggS")) break;
            const auto segments = static_cast<std::size_t>(junk[pos + 26U]);
            if (segments > junk.size() - pos - 27U) break;
            std::size_t body_size = 0U;
            for (std::size_t n = 0; n < segments; ++n)
                body_size += junk[pos + 27U + n];
            const auto page_size = 27U + segments + body_size;
            if (page_size > junk.size() - pos) break;
            const auto serial = u32(junk, pos + 14U);
            if (serial != 0xffffffffU) {
                HeaderPageCarrier page;
                page.serial = serial;
                page.sequence = u32(junk, pos + 18U);
                page.bos = (junk[pos + 5U] & 0x02U) != 0U;
                page.physical_offset = chunk.header_offset + 8U + pos;
                page.page.assign(junk.begin() + static_cast<std::ptrdiff_t>(pos),
                                 junk.begin() + static_cast<std::ptrdiff_t>(pos + page_size));
                header_pages.push_back(std::move(page));
            }
            pos += page_size;
        }
    }
    std::sort(header_pages.begin(), header_pages.end(),
        [](const auto& left, const auto& right) {
            return left.physical_offset < right.physical_offset;
        });
    std::vector<HeaderCarrier> candidates;
    for (std::size_t first = 0; first < header_pages.size(); ++first) {
        const auto& bos = header_pages[first];
        if (bos.sequence != 0U || !bos.bos) continue;
        for (std::size_t second_index = first + 1U;
             second_index < header_pages.size(); ++second_index) {
            const auto& second = header_pages[second_index];
            if (second.serial != bos.serial ||
                second.sequence != 1U || second.bos)
                continue;
            HeaderCarrier candidate;
            candidate.serial = bos.serial;
            candidate.bundle = bos.page;
            candidate.bundle.insert(candidate.bundle.end(),
                                    second.page.begin(), second.page.end());
            candidates.push_back(std::move(candidate));
            break;
        }
    }
    if(audio_bytes.size()<27U||!four(audio_bytes,0,"OggS"))
        throw FormatError("selected AVI audio chunks do not begin with an Ogg page");
    // The Mode 1+ auxiliary padding logical stream uses serial 0xffffffff
    // and may contribute its BOS page before the primary Vorbis BOS page.
    // Identify the selected stream from the first non-padding page rather
    // than assuming the first physical page belongs to the primary stream.
    std::size_t primary_page_offset = 0U;
    while (primary_page_offset < audio_bytes.size()) {
        if (audio_bytes.size() - primary_page_offset < 27U ||
            !four(audio_bytes, primary_page_offset, "OggS"))
            throw FormatError("selected AVI audio chunks contain a truncated Ogg page");
        const auto segments = static_cast<std::size_t>(audio_bytes[primary_page_offset + 26U]);
        if (segments > audio_bytes.size() - primary_page_offset - 27U)
            throw FormatError("selected AVI audio chunks contain a truncated Ogg lacing table");
        std::size_t body_size = 0U;
        for (std::size_t i = 0; i < segments; ++i)
            body_size += audio_bytes[primary_page_offset + 27U + i];
        const auto page_size = 27U + segments + body_size;
        if (page_size > audio_bytes.size() - primary_page_offset)
            throw FormatError("selected AVI audio chunks contain a truncated Ogg page body");
        if (u32(audio_bytes, primary_page_offset + 14U) != 0xffffffffU)
            break;
        primary_page_offset += page_size;
    }
    if (primary_page_offset == audio_bytes.size())
        throw FormatError("selected AVI audio chunks contain no primary Vorbis stream page");
    const auto audio_serial=u32(audio_bytes,primary_page_offset+14U);
    const auto audio_sequence=u32(audio_bytes,primary_page_offset+18U);
    const bool headers_already_indexed=
        audio_sequence==0U&&(audio_bytes[primary_page_offset+5U]&0x02U)!=0;
    std::vector<std::size_t> matching_candidates;
    for (std::size_t i = 0; i < candidates.size(); ++i)
        if (candidates[i].serial == audio_serial) matching_candidates.push_back(i);
    if (headers_already_indexed && !matching_candidates.empty())
        throw FormatError("selected AVI stream has both indexed BOS headers and a duplicate JUNK header carrier");
    if (matching_candidates.size() > 1U)
        throw FormatError("multiple JUNK header carriers match the selected AVI audio stream");
    Bytes reconstructed;
    if (matching_candidates.size() == 1U) {
        const Bytes& header = candidates[matching_candidates.front()].bundle;
        reconstructed = header;
        reconstructed.insert(reconstructed.end(), audio_bytes.begin(), audio_bytes.end());
    } else {
        reconstructed = audio_bytes; // headers may already be indexed as audio chunks
    }
    const auto parsed=parse_vorbis_headers(reconstructed, true, 1024U * 1024U, true);
    if(parsed.sample_rate!=format.sample_rate||parsed.channels!=format.channels)
        throw FormatError("AVI strf format does not match recovered Vorbis Identification Header");
    if(!parsed.has_terminal_granule)throw FormatError("AVI audio stream has no terminal Ogg EOS page");
    if (matching_candidates.size() == 1U &&
        parsed.bundle != candidates[matching_candidates.front()].bundle)
        throw FormatError("JUNK carriers do not contain exactly the complete leading Vorbis header pages");
    format.profile_bundle=parsed.bundle;
    format.audio_pages=parsed.audio_pages;
    format.data_pages=parsed.data_pages;
    if(format.audio_pages.empty())throw FormatError("AVI has no audio pages after recovered headers");
    return format;
}
} // namespace ovcm::repair
