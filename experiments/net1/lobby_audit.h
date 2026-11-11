#pragma once
// Passive, pinned Modern lobby decoding. No guest writes, locks or protocol code.
#include <array>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <string>

namespace net1::lobby {
constexpr uint32_t Session=0x7a2214, Players=0x79f5f0, Options=0x79f8f0;
constexpr std::array<uint32_t,14> ConfigAddresses={0x6fd3b8,0x6fd4ac,0x6fd504,
    0x6fd4b4,0x6fd4b0,0x6fd4d4,0x6fd4d0,0x6fd4e8,0x6fd4c4,0x6fd4cc,
    0x6fd4c8,0x6fd4c0,0x6fd3b4,0x6fd470};
constexpr std::array<unsigned,14> OptionOffsets={1,2,3,4,5,6,24,25,26,27,28,29,32,36};
struct Snapshot {
    std::array<uint8_t,124> session{};
    std::array<uint8_t,768> players{};
    std::array<uint8_t,40> options{};
    std::array<uint32_t,14> config{};
    uint32_t phase=0;
    uint16_t host=0,cancelled=0,sessionDirty=0,optionsDirty=0,playersDirty=0;
    bool operator==(const Snapshot& b) const {
        return session==b.session&&players==b.players&&options==b.options&&
            config==b.config&&phase==b.phase&&host==b.host&&cancelled==b.cancelled&&
            sessionDirty==b.sessionDirty&&optionsDirty==b.optionsDirty&&playersDirty==b.playersDirty;
    }
};
inline uint32_t le(const uint8_t* p,unsigned n){uint32_t v=0;for(unsigned i=0;i<n;++i)v|=uint32_t(p[i])<<(i*8);return v;}
inline uint32_t hash(const uint8_t* p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
inline std::string hex(const uint8_t* p,size_t n){static const char digits[]="0123456789abcdef";std::string s;s.reserve(n*2);for(size_t i=0;i<n;++i){s+=digits[p[i]>>4];s+=digits[p[i]&15];}return s;}
inline std::string quoted(const uint8_t* p,size_t n){
    std::string s="\"";for(size_t i=0;i<n&&p[i];++i){const auto c=p[i];
        if(c=='"'||c=='\\'){s+='\\';s+=char(c);}
        else if(c<32||c>=127){s+="\\u00";s+=hex(&c,1);}
        else s+=char(c);
    }return s+'"';
}
// The caller guarantees coherent VM ownership; every range is checked first.
// A failed read leaves the output unchanged and is a diagnostic failure only.
template<class Reader> bool capture(Reader read,Snapshot& out){
    Snapshot s;
    if(!read(Session,s.session.data(),s.session.size())||
       !read(Players,s.players.data(),s.players.size())||
       !read(Options,s.options.data(),s.options.size()))return false;
    auto word=[&](uint32_t p,uint16_t& v){uint8_t b[2];if(!read(p,b,2))return false;v=uint16_t(le(b,2));return true;};
    auto dword=[&](uint32_t p,uint32_t& v){uint8_t b[4];if(!read(p,b,4))return false;v=le(b,4);return true;};
    if(!dword(0x7a22e0,s.phase)||!word(0x7a22da,s.host)||!word(0x7a22dc,s.cancelled)||
       !word(0x7a2296,s.sessionDirty)||!word(0x7a2298,s.optionsDirty)||!word(0x7a229a,s.playersDirty))return false;
    for(unsigned i=0;i<s.config.size();++i)if(!dword(ConfigAddresses[i],s.config[i]))return false;
    out=s;return true;
}
inline std::string json(const Snapshot& s){
    auto shared=s.session;shared[100]=shared[101]=0; // Native per-recipient machine index, 4a6896.
    std::ostringstream o;o<<"{\"phase\":"<<s.phase<<",\"host\":"<<s.host<<",\"cancelled\":"<<s.cancelled
      <<",\"sharedSessionHashExcludingLocalMachine\":"<<hash(shared.data(),shared.size())
      <<",\"dirty\":["<<s.sessionDirty<<','<<s.optionsDirty<<','<<s.playersDirty<<"]"
      <<",\"machineCount\":"<<le(s.session.data()+98,2)<<",\"localMachine\":"<<int16_t(le(s.session.data()+100,2))
      <<",\"machines\":[";
    for(unsigned i=0;i<8;++i){if(i)o<<',';o<<"{\"machine\":"<<i<<",\"name\":"<<quoted(s.session.data()+1+i*11,11)
        <<",\"tagByte\":"<<unsigned(s.session[89+i])<<'}';}
    o<<"],\"slotToMachine\":[";for(unsigned i=0;i<8;++i){if(i)o<<',';o<<int16_t(le(s.session.data()+102+2*i,2));}
    o<<"],\"players\":[";for(unsigned i=0;i<8;++i){if(i)o<<',';auto* p=s.players.data()+96*i;
        o<<"{\"slot\":"<<i<<",\"recordType\":"<<unsigned(p[0])<<",\"recordSlot\":"<<le(p+4,4)
         <<",\"name\":"<<quoted(p+9,11)<<",\"carOrdinal\":"<<unsigned(p[20])
         <<",\"byte08\":"<<unsigned(p[8])<<",\"byte15\":"<<unsigned(p[21])
         <<",\"hash\":"<<hash(p,96)<<",\"raw\":\""<<hex(p,96)<<"\"}";}
    o<<"],\"sessionRaw\":\""<<hex(s.session.data(),s.session.size())<<"\",\"optionsRaw\":\""
      <<hex(s.options.data(),s.options.size())<<"\",\"optionsHash\":"<<hash(s.options.data(),s.options.size())
      <<",\"nativeConfig\":[";
    for(unsigned i=0;i<s.config.size();++i){if(i)o<<',';o<<"{\"address\":"<<ConfigAddresses[i]<<",\"value\":"<<s.config[i]
        <<",\"wireOffset\":"<<OptionOffsets[i]<<",\"wireValue\":"<<le(s.options.data()+OptionOffsets[i],i==12?4:1)<<'}';}
    return o.str()+"]}";
}
} // namespace net1::lobby
