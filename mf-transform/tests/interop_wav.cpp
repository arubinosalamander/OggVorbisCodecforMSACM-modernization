#include "wave_format.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <windows.h>
using namespace vorbis_mf;

static unsigned u16(const uint8_t* p) { return unsigned(p[0])|(unsigned(p[1])<<8); }
static void put16(Bytes& b,unsigned v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v>>8)); }
static void four(Bytes& b,const char* s) { append(b,s,4); }
static Bytes readfile(const std::filesystem::path& name) {
 std::ifstream f(name,std::ios::binary); require(bool(f),"cannot open input file");
 return Bytes(std::istreambuf_iterator<char>(f),{});
}
static Bytes read_profile(const std::filesystem::path& name) {
 std::ifstream f(name,std::ios::binary|std::ios::ate);
 require(bool(f),"cannot open external profile file");
 const std::streamoff size=f.tellg();
 require(size>0 && size<=1024*1024,"external profile size must be 1..1048576 bytes");
 f.seekg(0,std::ios::beg);
 Bytes bytes(static_cast<size_t>(size));
 f.read(reinterpret_cast<char*>(bytes.data()),size);
 require(bool(f),"cannot read complete external profile file");
 return bytes;
}
static void write_profile_atomic(const std::filesystem::path& name,const Bytes& bytes) {
 require(!bytes.empty() && bytes.size()<=1024*1024,"invalid external profile size");
 std::filesystem::path temporary=name;
 temporary += L".tmp";
 {
  std::ofstream f(temporary,std::ios::binary|std::ios::trunc);
  require(bool(f),"cannot open temporary external profile file");
  f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
  f.flush();
  require(bool(f),"cannot write complete external profile file");
 }
 if(!MoveFileExW(temporary.c_str(),name.c_str(),
      MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
  std::error_code ignored; std::filesystem::remove(temporary,ignored);
  throw std::runtime_error("cannot atomically replace external profile file");
 }
}
static Bytes wav(unsigned tag,unsigned ch,unsigned rate,uint32_t avg,const Bytes& extra,const Bytes& data,uint32_t fact_samples=0) {
 Bytes fmt; put16(fmt,tag); put16(fmt,ch); put32(fmt,rate); put32(fmt,avg);
 put16(fmt,tag==1?ch*2:1); put16(fmt,16);
 if(tag!=1) { require(extra.size()<=65535,"extra size"); put16(fmt,unsigned(extra.size())); append(fmt,extra.data(),extra.size()); }
 Bytes b; four(b,"RIFF"); put32(b,0); four(b,"WAVE");
 four(b,"fmt "); put32(b,uint32_t(fmt.size())); append(b,fmt.data(),fmt.size()); if(fmt.size()&1) b.push_back(0);
 if(fact_samples) { four(b,"fact"); put32(b,4); put32(b,fact_samples); }
 four(b,"data"); require(data.size()<UINT32_MAX-65536,"data too large"); put32(b,uint32_t(data.size()));
 append(b,data.data(),data.size()); if(data.size()&1) b.push_back(0);
 uint32_t size=uint32_t(b.size()-8); for(unsigned i=0;i<4;++i) b[4+i]=uint8_t(size>>(8*i));
 return b;
}
static void usage() {
 std::wcerr << L"Vorbis legacy WAVE encoder/decoder\n"
  << L"Encode: vorbis.exe -e -i input.wav -o output.wav [-m 1|2|3|1p|2p|3p] [-q 0..10]\n"
  << L"Decode: vorbis.exe -d -i input.wav -o output.wav [--profile-in profile.ovp]\n"
  << L"Options: -e encode, -d decode, -i input, -o output, -m legacy mode (default 2p), -q quality index\n"
  << L"         --profile-out file exports the selected Mode 3/3+ headers; --profile-in file imports them\n"
  << L"Modes: 1=674f, 2=6750, 3=6751, 1p=676f, 2p=6770, 3p=6771\n";
}
static unsigned mode_tag(const std::wstring& s) {
 if(s==L"1") return 0x674f; if(s==L"2") return 0x6750; if(s==L"3") return 0x6751;
 if(s==L"1p") return 0x676f; if(s==L"2p") return 0x6770; if(s==L"3p") return 0x6771;
 throw std::runtime_error("mode must be 1, 2, 3, 1p, 2p or 3p");
}
int wmain(int argc,wchar_t** argv) {
 try {
  if(argc==2 && (std::wstring(argv[1])==L"-h" || std::wstring(argv[1])==L"--help" || std::wstring(argv[1])==L"/?")) { usage(); return 0; }
  std::wstring op, input, output, mode, profile_in, profile_out; unsigned quality=5; bool have_q=false;
  for(int i=1;i<argc;++i) {
   std::wstring a=argv[i];
   if(a==L"-e" || a==L"--encode") { require(op.empty(),"select only one operation"); op=L"encode"; }
   else if(a==L"-d" || a==L"--decode") { require(op.empty(),"select only one operation"); op=L"decode"; }
   else if(a==L"-i" || a==L"--input") { require(i+1<argc,"missing input path"); input=argv[++i]; }
   else if(a==L"-o" || a==L"--output") { require(i+1<argc,"missing output path"); output=argv[++i]; }
   else if(a==L"-m" || a==L"--mode") { require(i+1<argc,"missing mode"); mode=argv[++i]; }
   else if(a==L"--profile-in") { require(i+1<argc && profile_in.empty(),"missing or duplicate --profile-in"); profile_in=argv[++i]; }
   else if(a==L"--profile-out") { require(i+1<argc && profile_out.empty(),"missing or duplicate --profile-out"); profile_out=argv[++i]; }
   else if(a==L"-q" || a==L"--quality") {
    require(i+1<argc,"missing quality"); size_t used=0; unsigned long q=std::stoul(argv[++i],&used);
    require(used==std::wstring(argv[i]).size() && q<=10,"quality must be 0..10"); quality=unsigned(q); have_q=true;
   } else if(a==L"-h" || a==L"--help" || a==L"/?") { usage(); return 0; }
   else throw std::runtime_error("unknown argument");
  }
  require(!op.empty(),"select -e or -d"); require(!input.empty(),"missing -i input"); require(!output.empty(),"missing -o output");
  if(op==L"encode") {
   if(mode.empty()) mode=L"2p";
  } else require(mode.empty() && !have_q && profile_out.empty(),
      "-m, -q and --profile-out are encode-only options");
  require(profile_in.empty() || op==L"decode","--profile-in is decode-only");
  require(profile_out.empty() || op==L"encode","--profile-out is encode-only");
  require(profile_in.empty() || profile_out.empty(),
      "--profile-in and --profile-out cannot be combined");

  Bytes b=readfile(std::filesystem::path(input));
  require(b.size()>=12 && !memcmp(b.data(),"RIFF",4) && !memcmp(b.data()+8,"WAVE",4),"not RIFF WAVE");
  Bytes fmt,data; bool have_data=false;
  for(size_t pos=12;pos+8<=b.size();) {
   const uint8_t* p=b.data()+pos; uint32_t n=le32(p+4); pos+=8;
   require(n<=b.size()-pos,"truncated chunk");
   if(!memcmp(p,"fmt ",4)) fmt.assign(b.begin()+pos,b.begin()+pos+n);
   if(!memcmp(p,"data",4)) { data.assign(b.begin()+pos,b.begin()+pos+n); have_data=true; }
   pos+=n; if(n&1) { require(pos<b.size(),"missing chunk pad"); ++pos; }
  }
  require(fmt.size()>=16 && have_data,"missing fmt/data");
  unsigned tag=u16(fmt.data()),ch=u16(fmt.data()+2),rate=le32(fmt.data()+4),avg=le32(fmt.data()+8),bits=u16(fmt.data()+14);
  require(valid_pcm(rate,ch,bits),"unsupported PCM parameters");
  Bytes converted, result;
  if(op==L"decode") {
   const Mode* m=find_mode(uint16_t(tag)); require(m && fmt.size()>=18,"input is not a supported legacy Vorbis WAVE");
   size_t n=u16(fmt.data()+16); require(n<=fmt.size()-18,"truncated format extra data");
   Bytes hdr;
   if(!profile_in.empty()) {
    require(m->number==3,"external profiles are supported only for Mode 3/3+");
    hdr=read_profile(std::filesystem::path(profile_in));
   } else {
    hdr=decoder_headers(*m,rate,ch,avg,fmt.data()+18,n);
   }
   Decoder d(rate,ch,hdr);
   for(size_t pos=0;pos<data.size();) {
    size_t nread=std::min<size_t>(16384,data.size()-pos); Bytes x=d.push(data.data()+pos,nread);
    append(converted,x.data(),x.size()); pos+=nread;
   }
   d.finish(); result=wav(1,ch,rate,rate*ch*2,{},converted);
  } else {
   require(tag==1,"encode input must be PCM WAVE");
   const Mode* m=find_mode(uint16_t(mode_tag(mode))); require(m!=nullptr,"unknown mode");
   require(profile_out.empty() || m->number==3,
       "external profiles are supported only for Mode 3/3+");
   uint32_t target=bytes_per_sec[row(rate,ch)][quality]; Bytes extra=make_extra(*m,rate,ch,target);
   Encoder e(rate,ch,target,*m); size_t unit=ch*2; require(data.size()%unit==0,"partial PCM frame");
   for(size_t pos=0;pos<data.size();) {
    size_t nread=std::min<size_t>(1024*unit,data.size()-pos);
    Bytes x=e.push(data.data()+pos,nread); append(converted,x.data(),x.size()); pos+=nread;
    x=e.pad_to_rate(rate*unit,target,65536,false); append(converted,x.data(),x.size());
   }
   Bytes x=e.push(nullptr,0,true); append(converted,x.data(),x.size());
   x=e.pad_to_rate(rate*unit,target,65536,true); append(converted,x.data(),x.size());
   if(!profile_out.empty())
    write_profile_atomic(std::filesystem::path(profile_out),e.headers);
   const uint64_t frames=data.size()/unit;
   require(frames>0 && frames<=UINT32_MAX,"unsupported WAVE sample count");
   const uint64_t duration_avg=(uint64_t(converted.size())*rate+frames-1)/frames;
   require(duration_avg>0 && duration_avg<=UINT32_MAX,"duration byte rate overflow");
   // nAvgBytesPerSec is a container time-to-byte clock here, not the legacy
   // VBR quality selector. Mode 3 keeps that selector in its OVM3 extension.
   result=wav(m->tag,ch,rate,uint32_t(duration_avg),extra,converted,uint32_t(frames));
  }
  std::ofstream f(std::filesystem::path(output),std::ios::binary); require(bool(f),"cannot open output file");
  f.write(reinterpret_cast<const char*>(result.data()),std::streamsize(result.size())); require(bool(f),"cannot write output file");
  return 0;
 } catch(const std::exception& e) { std::cerr<<"vorbis: "<<e.what()<<"\n"; return 1; }
}