#include <winapi/kernel32.h>
#include <lib/file.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace win32 { namespace kernel32 {
namespace {
std::string trim(std::string value) {
    auto first=value.find_first_not_of(" \t\r\n"),last=value.find_last_not_of(" \t\r\n");
    return first==std::string::npos ? std::string() : value.substr(first,last-first+1);
}
std::string lower(std::string value) {
    for(auto& c:value) c=char(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
struct Entry { std::string key,value; };
struct IniSection { std::string name; std::vector<Entry> entries; };
struct Ini {
    std::vector<IniSection> sections;
    explicit Ini(const char* filename) {
        if (!filename) return; // No browser Windows-directory win.ini exists.
        File file(filename,GENERIC_READ,0,OPEN_EXISTING);
        if (!file) return; // Windows specifies caller defaults for absent files.
        DWORD size=file.size(), read=0;
        if(size>1024*1024) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"[modern INI] unsupported file over 1 MiB: %s",filename);
            return;
        }
        std::string text(size,'\0');
        if(!file.read(text.data(),size,&read) || read!=size) return;
        if(size>=2 && ((static_cast<unsigned char>(text[0])==0xff && static_cast<unsigned char>(text[1])==0xfe) ||
                      (static_cast<unsigned char>(text[0])==0xfe && static_cast<unsigned char>(text[1])==0xff))) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"[modern INI] UTF-16 profile unsupported: %s",filename);
            return;
        }
        size_t position=0;
        if(text.compare(0,3,"\xef\xbb\xbf")==0) position=3;
        IniSection* section=nullptr;
        while(position<text.size()) {
            auto end=text.find('\n',position);
            auto line=trim(text.substr(position,end==std::string::npos ? end : end-position));
            position=end==std::string::npos ? text.size() : end+1;
            if(line.empty() || line[0]==';') continue;
            if(line[0]=='[') {
                auto close=line.find(']');
                if(close==std::string::npos) { section=nullptr; continue; }
                auto name=trim(line.substr(1,close-1));
                section=find(name.c_str());
                if(!section) {sections.push_back({name,{}});section=&sections.back();}
            } else if(section) {
                auto equal=line.find('=');
                if(equal!=std::string::npos) section->entries.push_back({trim(line.substr(0,equal)),trim(line.substr(equal+1))});
            }
        }
    }
    IniSection* find(const char* name) {
        if(name) for(auto& section:sections) if(lower(section.name)==lower(name)) return &section;
        return nullptr;
    }
    const Entry* entry(const char* section,const char* key) {
        auto* found=find(section);
        if(found && key) for(auto& entry:found->entries) if(lower(entry.key)==lower(key)) return &entry;
        return nullptr;
    }
};
std::string unquote(std::string value) {
    if(value.size()>=2 && (value.front()=='\'' || value.front()=='"') && value.back()==value.front())
        return value.substr(1,value.size()-2);
    return value;
}
std::string defaultString(const char* fallback) {
    std::string value=fallback ? fallback : "";
    value.erase(value.find_last_not_of(" \t")+1);
    return value;
}
DWORD copyString(const std::string& value,char* buffer,DWORD capacity) {
    if(!buffer || !capacity) return 0;
    auto count=std::min<size_t>(value.size(),capacity-1);
    std::memcpy(buffer,value.data(),count);buffer[count]=0;
    return DWORD(count);
}
DWORD copyList(const std::vector<std::string>& values,char* buffer,DWORD capacity) {
    if(!buffer || !capacity) return 0;
    buffer[0]=0;
    if(capacity==1) return 0;
    std::string list;
    for(auto& value:values) {list+=value;list+='\0';}
    if(list.empty()) {buffer[1]=0;return 0;}
    bool truncated=list.size()+1>capacity;
    size_t count=truncated ? capacity-2 : list.size();
    std::memcpy(buffer,list.data(),count);
    buffer[count]=0;
    if(truncated) buffer[count+1]=0;
    return DWORD(count);
}
}
UINT GetPrivateProfileIntA(WinApplication* app,x86::CPU& cpu,LPCSTR section,LPCSTR key,int fallback,LPCSTR filename) {
    NFS2_USE(app);NFS2_USE(cpu);
    Ini ini(filename);auto* found=ini.entry(section,key);
    if(!found) return UINT(fallback);
    auto value=unquote(found->value);
    auto first=value.find_first_not_of("+-");
    int base=first!=std::string::npos && lower(value.substr(first,2))=="0x" ? 16 : 10;
    return UINT(std::strtoull(value.c_str(),nullptr,base));
}
DWORD GetPrivateProfileStringA(WinApplication* app,x86::CPU& cpu,LPCSTR section,LPCSTR key,LPCSTR fallback,LPSTR buffer,DWORD capacity,LPCSTR filename) {
    NFS2_USE(app);NFS2_USE(cpu);
    Ini ini(filename);
    if(!section || !key) {
        std::vector<std::string> values;
        if(!section) for(auto& item:ini.sections) values.push_back(item.name);
        else if(auto* item=ini.find(section)) for(auto& entry:item->entries) values.push_back(entry.key);
        return copyList(values,buffer,capacity);
    }
    auto* found=ini.entry(section,key);
    return copyString(found ? unquote(found->value) : defaultString(fallback),buffer,capacity);
}
DWORD GetPrivateProfileSectionA(WinApplication* app,x86::CPU& cpu,LPCSTR section,LPSTR buffer,DWORD capacity,LPCSTR filename) {
    NFS2_USE(app);NFS2_USE(cpu);
    Ini ini(filename);std::vector<std::string> values;
    if(auto* found=ini.find(section)) for(auto& entry:found->entries) values.push_back(entry.key+"="+entry.value);
    return copyList(values,buffer,capacity);
}
}}
