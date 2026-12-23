#include "wave_format.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <string>
using namespace vorbis_mf;
static unsigned u16(const uint8_t* p) { return unsigned(p[0])|(unsigned(p[1])<<8); }
static void put16(Bytes& b,unsigned v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v>>8)); }
static void four(Bytes& b,const char* s) { append(b,s,4); }
static Bytes readfile(const char* name) {
 std::ifstream f(name,std::ios::binary); require(bool(f),"open input");
 return Bytes(std::istreambuf_iterator<char>(f),{});
}
static Bytes wav(unsigned tag,unsigned ch,unsigned rate,uint32_t avg,const Bytes& extra,const Bytes& data) {
 Bytes fmt; put16(fmt,tag); put16(fmt,ch); put32(fmt,rate); put32(fmt,avg);
 put16(fmt,tag==1?ch*2:1); put16(fmt,16);
 if(tag!=1) { require(extra.size()<=65535,"extra size"); put16(fmt,unsigned(extra.size())); append(fmt,extra.data(),extra.size()); }
 Bytes b; four(b,"RIFF"); put32(b,0); four(b,"WAVE");
 four(b,"fmt "); put32(b,uint32_t(fmt.size())); append(b,fmt.data(),fmt.size()); if(fmt.size()&1) b.push_back(0);
 four(b,"data"); require(data.size()<UINT32_MAX-65536,"data too large"); put32(b,uint32_t(data.size()));
 append(b,data.data(),data.size()); if(data.size()&1) b.push_back(0);
 uint32_t size=uint32_t(b.size()-8); for(unsigned i=0;i<4;++i) b[4+i]=uint8_t(size>>(8*i));
 return b;
}
int main(int argc,char** argv) {
 if(argc!=4 && argc!=6) { std::cerr<<"decode input.wav output.wav | encode input.wav output.wav hex-tag quality-index(0-10)\n"; return 2; }
 try {
  std::string op=argv[1]; Bytes b=readfile(argv[2]);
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
  Bytes output,converted;
  if(op=="decode" && argc==4) {
   const Mode* m=find_mode(uint16_t(tag)); require(m && fmt.size()>=18,"not legacy Vorbis");
   size_t n=u16(fmt.data()+16); require(n<=fmt.size()-18,"truncated extra");
   Bytes hdr=decoder_headers(*m,rate,ch,avg,fmt.data()+18,n);
   Decoder d(rate,ch,hdr);
   for(size_t pos=0;pos<data.size();) {
    size_t n=std::min<size_t>(16384,data.size()-pos); Bytes x=d.push(data.data()+pos,n);
    append(converted,x.data(),x.size()); pos+=n;
   }
   d.finish(); output=wav(1,ch,rate,rate*ch*2,{},converted);
  } else if(op=="encode" && argc==6) {
   require(tag==1,"not PCM"); unsigned long t=std::stoul(argv[4],nullptr,16),q=std::stoul(argv[5]);
   require(t<=65535 && q<=10,"invalid mode/quality");
   const Mode* m=find_mode(uint16_t(t)); require(m!=nullptr,"unknown tag");
   uint32_t target=bytes_per_sec[row(rate,ch)][q]; Bytes extra=make_extra(*m,rate,ch,target);
   Encoder e(rate,ch,target,*m); size_t unit=ch*2; require(data.size()%unit==0,"partial PCM frame");
   for(size_t pos=0;pos<data.size();) {
    size_t n=std::min<size_t>(1024*unit,data.size()-pos);
    Bytes x=e.push(data.data()+pos,n); append(converted,x.data(),x.size()); pos+=n;
    x=e.pad_to_rate(rate*unit,target,65536,false); append(converted,x.data(),x.size());
   }
   Bytes x=e.push(nullptr,0,true); append(converted,x.data(),x.size());
   x=e.pad_to_rate(rate*unit,target,65536,true); append(converted,x.data(),x.size());
   output=wav(unsigned(t),ch,rate,target,extra,converted);
  } else throw std::runtime_error("invalid arguments");
  std::ofstream f(argv[3],std::ios::binary); require(bool(f),"open output");
  f.write(reinterpret_cast<const char*>(output.data()),std::streamsize(output.size())); require(bool(f),"write output");
  return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<"\n"; return 1; }
}
