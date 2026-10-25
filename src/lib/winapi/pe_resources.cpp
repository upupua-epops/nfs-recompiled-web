#include <winapi/kernel32.h>
#include <algorithm>
#include <cctype>
#include <string>

namespace win32 { namespace kernel32 {
namespace {
struct Resources {
    WinApplication* app;
    Section section;
    bool contains(DWORD offset, DWORD size) const { return offset <= section.size && size <= section.size-offset; }
    WORD word(DWORD offset) const { return app->getMemory<WORD>(section.baseAddress+offset); }
    DWORD dword(DWORD offset) const { return app->getMemory<DWORD>(section.baseAddress+offset); }
    bool matches(DWORD name, Packed<const char> wanted) const {
        DWORD value=wanted;
        if (!(name & 0x80000000)) return value <= 0xffff && name==value;
        if (value <= 0xffff) return false;
        auto offset=name & 0x7fffffff;
        if (!contains(offset,2)) return false;
        unsigned count=word(offset);
        if (!contains(offset+2,2*count)) return false;
        auto* text=&app->getMemory<char>(value);
        for (unsigned n=0;n<count;++n) {
            unsigned code=word(offset+2+2*n), character=static_cast<unsigned char>(text[n]);
            // The pinned Modern tree uses ASCII names; fail explicitly for an
            // unimplemented Unicode name instead of lossy name conversion.
            if (!character || code>127 || character>127 || std::tolower(code)!=std::tolower(character)) return false;
        }
        return text[count]==0;
    }
    DWORD child(DWORD offset, Packed<const char> name, bool language=false) const {
        if (!contains(offset,16)) return DWORD(-1);
        unsigned count=word(offset+12)+word(offset+14);
        if (!contains(offset+16,8*count)) return DWORD(-1);
        DWORD first=DWORD(-1), english=DWORD(-1);
        for (unsigned n=0;n<count;++n) {
            auto entry=offset+16+8*n, key=dword(entry), value=dword(entry+4);
            if (!language && matches(key,name)) return value;
            if (language) {
                if (key==0) return value;
                if (key==0x409) english=value;
                if (first==DWORD(-1)) first=value;
            }
        }
        return language ? (english!=DWORD(-1) ? english : first) : DWORD(-1);
    }
    bool entry(DWORD handle, DWORD& address, DWORD& bytes) const {
        if (handle<section.baseAddress) return false;
        auto offset=handle-section.baseAddress;
        if (!contains(offset,16)) return false;
        auto rva=dword(offset);
        bytes=dword(offset+4);
        if (rva>0xffffffff-app->resourceImageBase()) return false;
        address=app->resourceImageBase()+rva;
        return address>=section.baseAddress && contains(address-section.baseAddress,bytes);
    }
};
bool validModule(WinApplication* app, HMODULE module) {
    return module==0 || module==1 || module==app->resourceImageBase();
}
DWORD failed(WinApplication* app,x86::CPU& cpu,const char* operation,DWORD error) {
    SetLastError(app,cpu,error);
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"[modern resources] %s failed; error=%u",operation,error);
    return 0;
}
}
HANDLE FindResourceA(WinApplication* app,x86::CPU& cpu,HMODULE module,Packed<const char> name,Packed<const char> type) {
    Resources resources{app,app->resourceSection()};
    if (!validModule(app,module) || !resources.section.size) return failed(app,cpu,"FindResourceA module",1812);
    auto directory=resources.child(0,type);
    if (directory==DWORD(-1) || !(directory & 0x80000000)) return failed(app,cpu,"FindResourceA type",1813);
    directory=resources.child(directory & 0x7fffffff,name);
    if (directory==DWORD(-1) || !(directory & 0x80000000)) return failed(app,cpu,"FindResourceA name",1814);
    auto leaf=resources.child(directory & 0x7fffffff,Packed<const char>(0),true);
    if (leaf==DWORD(-1) || (leaf & 0x80000000) || !resources.contains(leaf,16)) return failed(app,cpu,"FindResourceA language",1815);
    DWORD address,bytes;
    auto handle=resources.section.baseAddress+leaf;
    if (!resources.entry(handle,address,bytes)) return failed(app,cpu,"FindResourceA data bounds",13);
    return handle;
}
x86::reg32 LoadResource(WinApplication* app,x86::CPU& cpu,HMODULE module,HANDLE handle) {
    Resources resources{app,app->resourceSection()}; DWORD address,bytes;
    if (!validModule(app,module) || !resources.entry(handle,address,bytes)) return failed(app,cpu,"LoadResource",13);
    return address;
}
x86::reg32 LockResource(WinApplication* app,x86::CPU& cpu,HANDLE handle) {
    auto section=app->resourceSection();
    if (handle<section.baseAddress || handle-section.baseAddress>=section.size) return failed(app,cpu,"LockResource",13);
    return handle; // Already resident in the guest image; never a host pointer.
}
DWORD SizeofResource(WinApplication* app,x86::CPU& cpu,HMODULE module,HANDLE handle) {
    Resources resources{app,app->resourceSection()}; DWORD address,bytes;
    if (!validModule(app,module) || !resources.entry(handle,address,bytes)) return failed(app,cpu,"SizeofResource",13);
    return bytes;
}
}}
