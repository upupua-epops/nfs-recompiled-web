#include <lib/winapp.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <winapi/winmm.h>
#include <winapi/user32.h>
#include <winapi/gdi32.h>
#include <SDL3/SDL.h>
#include <lib/file.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstring>

class ApiTest : public win32::WinApplication {
public:
    explicit ApiTest(const std::vector<win32::Section>& sections={{nullptr, 0x400000, 4096}})
        : WinApplication("modern-api-test", 0x400000, sections) {}
    ~ApiTest() = default;
};
int main() {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        ApiTest app;
        x86::CPU cpu{};
        using namespace win32;
        using namespace win32::kernel32;
        auto heap = GetProcessHeap(&app, cpu);
        NFS2_ASSERT(heap && heap == GetProcessHeap(&app, cpu));
        MemMap stack(4096);
        cpu.esp = stack.getBlockStart();
        app.getMemory<DWORD>(cpu.esp + 4) = heap;
        app.getMemory<DWORD>(cpu.esp + 8) = 8;
        app.getMemory<DWORD>(cpu.esp + 12) = 16;
        Wrapper<decltype(&HeapAlloc), &HeapAlloc>::stdcall(&app, cpu);
        NFS2_ASSERT(cpu.esp == stack.getBlockStart() + 16);
        auto p = cpu.eax;
        NFS2_ASSERT(p && HeapSize(&app, cpu, heap, 0, Packed<const void>(p)) == 16);
        for (unsigned i=0;i<16;++i) NFS2_ASSERT(app.getMemory<BYTE>(p+i) == 0);
        std::memset(&app.getMemory<void>(p), 0x5a, 16);
        auto q = HeapReAlloc(&app, cpu, heap, 8, Packed<void>(p), 8192);
        NFS2_ASSERT(q && q != p && HeapSize(&app,cpu,heap,0,Packed<const void>(p)) == SIZE_T(-1));
        for (unsigned i=0;i<8192;++i) NFS2_ASSERT(app.getMemory<BYTE>(q+i) == (i<16 ? 0x5a : 0));
        NFS2_ASSERT(!HeapReAlloc(&app,cpu,heap,16,Packed<void>(q),16384));
        NFS2_ASSERT(!HeapReAlloc(&app,cpu,heap,0,Packed<void>(q),0xffffffff));
        NFS2_ASSERT(HeapSize(&app,cpu,heap,0,Packed<const void>(q)) == 8192);
        NFS2_ASSERT(app.getMemory<BYTE>(q) == 0x5a);
        NFS2_ASSERT(!HeapFree(&app,cpu,heap,0,Packed<void>(q+1)));
        NFS2_ASSERT(HeapFree(&app,cpu,heap,0,Packed<void>(q)));
        NFS2_ASSERT(!HeapFree(&app,cpu,heap,0,Packed<void>(q)));
        auto zero = HeapAlloc(&app,cpu,heap,0,0);
        NFS2_ASSERT(zero && HeapFree(&app,cpu,heap,0,Packed<void>(zero)));
        // Exhaustion must be a checked failure, never corrupt block metadata.
        NFS2_ASSERT(!HeapAlloc(&app,cpu,heap,0,64*1024*1024));
        auto after = HeapAlloc(&app,cpu,heap,0,16);
        NFS2_ASSERT(after && HeapFree(&app,cpu,heap,0,Packed<void>(after)));
        auto tick = winmm::timeGetTime(&app, cpu);
        SDL_Delay(5);
        NFS2_ASSERT(DWORD(winmm::timeGetTime(&app,cpu) - tick) >= 5);
        NFS2_ASSERT(!winmm::PlaySoundA(&app,cpu,Packed<const void>(0x400000),0,7));
        NFS2_ASSERT(winmm::PlaySoundA(&app,cpu,Packed<const void>(0),0,0));
        // Minimal PE resource tree fixture: type 10, named ASCII item, neutral
        // language, with a resident payload. It is test data, never game data.
        app.configureResources(0x400000,4096,0x400000);
        auto w=[&](DWORD off,WORD value) {app.getMemory<WORD>(0x400000+off)=value;};
        auto d=[&](DWORD off,DWORD value) {app.getMemory<DWORD>(0x400000+off)=value;};
        w(14,1); d(16,10); d(20,0x80000020);
        w(0x20+12,1); d(0x30,0x80000080); d(0x34,0x80000040);
        w(0x40+14,1); d(0x50,0); d(0x54,0x60);
        d(0x60,0x100); d(0x64,4);
        w(0x80,3); w(0x82,'A'); w(0x84,'B'); w(0x86,'C');
        std::strcpy(&app.getMemory<char>(0x400200),"abc");
        app.getMemory<DWORD>(0x400100)=0x12345678;
        auto resource=FindResourceA(&app,cpu,1,Packed<const char>(0x400200),Packed<const char>(10));
        NFS2_ASSERT(resource==0x400060);
        NFS2_ASSERT(SizeofResource(&app,cpu,1,resource)==4);
        auto loaded=LoadResource(&app,cpu,1,resource);
        NFS2_ASSERT(loaded==0x400100 && LockResource(&app,cpu,loaded)==loaded);
        NFS2_ASSERT(app.getMemory<DWORD>(loaded)==0x12345678);
        NFS2_ASSERT(!FindResourceA(&app,cpu,1,Packed<const char>(99),Packed<const char>(10)));
        NFS2_ASSERT(GetLastError(&app,cpu)==1814);
        d(0x64,0xffffffff); // Malformed length must fail before an out-of-range read.
        NFS2_ASSERT(!LoadResource(&app,cpu,1,resource));
        NFS2_ASSERT(GetLastError(&app,cpu)==13);
        mkdir("/api-fixture",0777);
        auto* fixture=std::fopen("/api-fixture/Settings.INI","wb");
        NFS2_ASSERT(fixture);
        const char* ini="; fixture\r\n[Web]\r\nNumber=08\r\nHex=0X2a\r\nSigned=-3\r\nName=\"JMG\"\r\n[Other]\r\nA=B\r\n";
        NFS2_ASSERT(std::fwrite(ini,1,std::strlen(ini),fixture)==std::strlen(ini));
        std::fclose(fixture);
        File::setDataDirectory("/api-fixture");
        File::setCdDirectory("/api-fixture");
        NFS2_ASSERT(mkdir("/api-fixture/SubDir",0777)==0);
        SetLastError(&app,cpu,1234);
        auto attributes=GetFileAttributesA(&app,cpu,"sEtTiNgS.InI");
        NFS2_ASSERT(attributes==FILE_ATTRIBUTE_NORMAL && !(attributes & FILE_ATTRIBUTE_DIRECTORY));
        NFS2_ASSERT(GetLastError(&app,cpu)==1234); // Success does not clear last error.
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,"sUbDiR")==FILE_ATTRIBUTE_DIRECTORY);
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,"C:\\SUBDIR\\")==FILE_ATTRIBUTE_DIRECTORY);
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,"absent.dat")==INVALID_FILE_ATTRIBUTES && GetLastError(&app,cpu)==2);
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,"absent\\file.dat")==INVALID_FILE_ATTRIBUTES && GetLastError(&app,cpu)==3);
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,"Settings.ini\\child")==INVALID_FILE_ATTRIBUTES && GetLastError(&app,cpu)==3);
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,nullptr)==INVALID_FILE_ATTRIBUTES && GetLastError(&app,cpu)==87);
        NFS2_ASSERT(chmod("/api-fixture/Settings.INI",0444)==0);
        NFS2_ASSERT(GetFileAttributesA(&app,cpu,"Settings.ini")==FILE_ATTRIBUTE_READONLY);
        NFS2_ASSERT(chmod("/api-fixture/Settings.INI",0644)==0);
        NFS2_ASSERT(!user32::GetWindowDC(&app,cpu,0x12345678) && GetLastError(&app,cpu)==1400);
        NFS2_ASSERT(!user32::SetWindowPos(&app,cpu,0x12345678,0,0,0,800,600,0x14) && GetLastError(&app,cpu)==1400);
        NFS2_ASSERT(!gdi32::GetDeviceCaps(&app,cpu,0x12345678,12) && GetLastError(&app,cpu)==6);
        NFS2_ASSERT(GetModuleHandleA(&app,cpu,nullptr)==1);
        NFS2_ASSERT(!GetModuleHandleA(&app,cpu,"missing-module.dll") && GetLastError(&app,cpu)==126);
        NFS2_ASSERT(!LoadLibraryA(&app,cpu,"missing-module.dll") && GetLastError(&app,cpu)==126);
        auto lookup = [&](HMODULE module,const char* name) {
            auto address=stack.getBlockStart()+128;
            std::strcpy(&app.getMemory<char>(address),name);
            return GetProcAddress(&app,cpu,module,Packed<const char>(address));
        };
        NFS2_ASSERT(!lookup(0x12345678,"missing") && GetLastError(&app,cpu)==6);
        auto ddrawModule=LoadLibraryA(&app,cpu,"ddraw.dll");
        NFS2_ASSERT(ddrawModule && GetModuleHandleA(&app,cpu,"DDRAW.DLL")==ddrawModule);
        NFS2_ASSERT(lookup(ddrawModule,"DirectDrawCreate"));
        NFS2_ASSERT(!lookup(ddrawModule,"missing-export") && GetLastError(&app,cpu)==127);
        NFS2_ASSERT(!GetProcAddress(&app,cpu,ddrawModule,Packed<const char>(42)) && GetLastError(&app,cpu)==127);
        NFS2_ASSERT(FreeLibrary(&app,cpu,ddrawModule));
        NFS2_ASSERT(!GetModuleHandleA(&app,cpu,"DDRAW.DLL"));
        // Path-binding fixture tests lookup only; production DLL bytes are
        // separately pinned by the Modern metadata writer before serving.
        NFS2_ASSERT(app.bindLibraryPath("Settings.ini","ddraw.dll"));
        auto alias=LoadLibraryA(&app,cpu,"C:\\SETTINGS.INI");
        NFS2_ASSERT(alias && lookup(alias,"DirectDrawCreate"));
        NFS2_ASSERT(!LoadLibraryA(&app,cpu,"C:\\unbound\\ddraw.dll"));
        NFS2_ASSERT(FreeLibrary(&app,cpu,alias));
        NFS2_ASSERT(GetPrivateProfileIntA(&app,cpu,"web","number",99,"SETTINGS.ini")==8);
        NFS2_ASSERT(GetPrivateProfileIntA(&app,cpu,"web","hex",99,"SETTINGS.ini")==42);
        NFS2_ASSERT(GetPrivateProfileIntA(&app,cpu,"web","signed",99,"SETTINGS.ini")==UINT(-3));
        NFS2_ASSERT(GetPrivateProfileIntA(&app,cpu,"web","missing",99,"SETTINGS.ini")==99);
        char buffer[128];std::memset(buffer,0x5a,sizeof(buffer));
        NFS2_ASSERT(GetPrivateProfileStringA(&app,cpu,"WEB","name","fallback",buffer,sizeof(buffer),"C:\\SETTINGS.ini")==3);
        NFS2_ASSERT(std::strcmp(buffer,"JMG")==0);
        std::memset(buffer,0x5a,sizeof(buffer));
        NFS2_ASSERT(GetPrivateProfileStringA(&app,cpu,"WEB","name","",buffer,3,"SETTINGS.ini")==2);
        NFS2_ASSERT(std::strcmp(buffer,"JM")==0 && buffer[3]==0x5a);
        NFS2_ASSERT(GetPrivateProfileStringA(&app,cpu,"WEB","absent"," fallback  ",buffer,sizeof(buffer),"SETTINGS.ini")==9);
        NFS2_ASSERT(std::strcmp(buffer," fallback")==0);
        NFS2_ASSERT(GetPrivateProfileSectionA(&app,cpu,"web",buffer,8,"SETTINGS.ini")==6);
        NFS2_ASSERT(buffer[6]==0 && buffer[7]==0);
        NFS2_ASSERT(GetPrivateProfileStringA(&app,cpu,nullptr,nullptr,"",buffer,sizeof(buffer),"SETTINGS.ini")==10);
        NFS2_ASSERT(std::strcmp(buffer,"Web")==0 && std::strcmp(buffer+4,"Other")==0 && buffer[10]==0);
        NFS2_ASSERT(GetPrivateProfileSectionA(&app,cpu,"absent",buffer,1,"SETTINGS.ini")==0 && buffer[0]==0);
    }
#ifdef NFS_TEST_MODERN_PE
    {
        using namespace win32;
        using namespace win32::kernel32;
        auto* file=std::fopen("/test-modern.exe","rb");
        NFS2_ASSERT(file);
        std::fseek(file,0,SEEK_END); auto length=std::ftell(file); std::rewind(file);
        NFS2_ASSERT(length>0);
        std::vector<BYTE> image(static_cast<size_t>(length));
        NFS2_ASSERT(std::fread(image.data(),1,image.size(),file)==image.size()); std::fclose(file);
        auto u32=[&](size_t offset) {DWORD value;NFS2_ASSERT(offset+4<=image.size());std::memcpy(&value,image.data()+offset,4);return value;};
        auto u16=[&](size_t offset) {WORD value;NFS2_ASSERT(offset+2<=image.size());std::memcpy(&value,image.data()+offset,2);return value;};
        auto pe=u32(0x3c), table=pe+24+u16(pe+20);
        DWORD base=0,size=0,offset=0;
        for(unsigned n=0;n<u16(pe+6);++n) {
            auto section=table+40*n;
            NFS2_ASSERT(section+40<=image.size());
            if(std::memcmp(image.data()+section,".rsrc",5)==0) {
                base=0x400000+u32(section+12);size=u32(section+16);offset=u32(section+20);break;
            }
        }
        NFS2_ASSERT(base==0xa37000 && size==112640 && size<=image.size()-offset);
        ApiTest app({{image.data()+offset,base,size}});app.configureResources(base,size,0x400000);
        x86::CPU cpu{};MemMap names(4096);auto name=names.getBlockStart();
        std::strcpy(&app.getMemory<char>(name),"ABOUT.QFS");
        auto resource=FindResourceA(&app,cpu,1,Packed<const char>(name),Packed<const char>(10));
        NFS2_ASSERT(resource && SizeofResource(&app,cpu,1,resource)==47372);
        auto address=LoadResource(&app,cpu,1,resource);
        NFS2_ASSERT(address==0xa45ad0 && LockResource(&app,cpu,address)==address);
        NFS2_ASSERT(std::memcmp(&app.getMemory<void>(address),image.data()+offset+(address-base),47372)==0);
        std::strcpy(&app.getMemory<char>(name),"snap.wav");
        resource=FindResourceA(&app,cpu,1,Packed<const char>(name),Packed<const char>(10));
        NFS2_ASSERT(resource && SizeofResource(&app,cpu,1,resource)==3240);
        NFS2_ASSERT(std::memcmp(&app.getMemory<void>(LoadResource(&app,cpu,1,resource)),"RIFF",4)==0);
        resource=FindResourceA(&app,cpu,1,Packed<const char>(100),Packed<const char>(3));
        NFS2_ASSERT(resource && SizeofResource(&app,cpu,1,resource)==1128);
        std::puts("MODERN-PE-RESOURCE-TEST-PASS");
    }
#endif
    SDL_Quit();
    std::puts("MODERN-API-TEST-PASS");
    return 0;
}
